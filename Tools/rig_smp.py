"""SSE 20.2.0.7 / user 12 / stream 100, exactly the six original DWL meshes.
Rig the already rigidly skinned parts to two new custom bones, preserving geometry,
shader, partition and original bind pose bytes. Does not support arbitrary NIFs.
"""
import argparse
from pathlib import Path
import struct as S
from math import isclose

PACK=lambda f,*x:S.pack('<'+f,*x)
UN=lambda f,b,p=0:S.unpack_from('<'+f,b,p)
SET=lambda f,b,p,*x:S.pack_into('<'+f,b,p,*x)
I=(1,0,0,0,1,0,0,0,1)
FIXED={'DWL_Test_BeltClip','DWL_Test_RingBracket','DWL_Test_FixedRing'}
MARK='HDT Skinned Mesh Physics Object'
PHYS='SKSE/Plugins/hdtSkinnedMeshConfigs/DWL_Lantern.xml'
BONES=('DWL_SMP_Anchor','DWL_SMP_Swing')
RULES='''<?xml version="1.0" encoding="UTF-8"?>
<system>
  <!-- Kinematic ring; everything below this pivot is a single rigid pendulum. -->
  <bone name="DWL_SMP_Anchor"><mass>0</mass></bone>
  <bone name="DWL_SMP_Swing">
    <mass>0.45</mass>
    <inertia x="1" y="1" z="1"/>
    <centerOfMassTransform><origin x="0" y="0" z="-13"/></centerOfMassTransform>
    <linearDamping>0.25</linearDamping>
    <angularDamping>0.38</angularDamping>
    <wind-factor>0</wind-factor>
    <shape type="box"><halfExtend x="3.5" y="3.5" z="7.5"/><margin>0.05</margin></shape>
  </bone>
  <generic-constraint bodyA="DWL_SMP_Anchor" bodyB="DWL_SMP_Swing">
    <frameInA><origin x="0" y="0" z="0"/></frameInA>
    <linearLowerLimit x="0" y="0" z="0"/>
    <linearUpperLimit x="0" y="0" z="0"/>
    <angularLowerLimit x="-0.42" y="-0.42" z="-0.12"/>
    <angularUpperLimit x="0.42" y="0.42" z="0.12"/>
    <enableLinearSprings>false</enableLinearSprings>
    <enableAngularSprings>false</enableAngularSprings>
  </generic-constraint>
</system>
'''

class Model:
    def __init__(self, data):
        offset = data.index(b'\n') + 1
        assert UN('IBI',data,offset) == (0x14020007,1,12)
        offset += 9
        count, stream = UN('II',data,offset)
        assert stream == 100
        self.header, q = data[:offset], offset + 8
        assert count in (123,129, 126,132)
        for _ in range(3):
            q += 1 + data[q]
        self.bshead = data[offset+4:q]
        typn,=UN('H',data,q);q+=2
        def string():
            nonlocal q
            n,=UN('I',data,q);q+=4
            val=data[q:q+n];q+=n
            assert len(val)==n
            return val.decode('ascii')
        self.types=[string() for _ in range(typn)]
        self.ids=list(UN('H'*count,data,q));q+=2*count
        sizes=UN('I'*count,data,q);q+=4*count
        nstr,maxlen=UN('II',data,q);q+=8
        self.strings=[string() for _ in range(nstr)]
        assert maxlen==max(map(len,self.strings))
        assert UN('I',data,q)==(0,);q+=4
        self.b=[]
        for n in sizes:
            self.b.append(bytearray(data[q:q+n]));q+=n
        self.footer=data[q:]
        assert self.footer==PACK('II',1,0)
    def type(self, i):
        return self.types[self.ids[i]]
    def name(self, i):
        return self.strings[UN('I',self.b[i])[0]]
    def write(self):
        def string(s):
            val=s.encode('ascii')
            return PACK('I',len(val))+val
        return (self.header+PACK('I',len(self.b))+self.bshead
            +PACK('H',len(self.types))+b''.join(map(string,self.types))
            +PACK('H'*len(self.ids),*self.ids)
            +PACK('I'*len(self.b),*map(len,self.b))
            +PACK('II',len(self.strings),max(map(len,self.strings)))
            +b''.join(map(string,self.strings))+PACK('I',0)
            +b''.join(self.b)+self.footer)
    def add(self, typ, raw):
        if typ not in self.types:self.types.append(typ)
        self.ids.append(self.types.index(typ))
        self.b.append(bytearray(raw))
        return len(self.b)-1

def mul(r, v):
    return tuple(sum(r[i*3+k]*v[k] for k in range(3)) for i in range(3))
def close(a,b):
    return all(isclose(x,y,abs_tol=0.00005) for x,y in zip(a,b))

def rig(raw):
    m=Model(raw)
    assert m.write()==raw and m.types.count('NiNode')==1
    assert m.type(0)==m.type(1)=='NiNode'
    assert m.name(0)=='Scene Root' and m.name(1)=='NPC Pelvis [Pelv]'
    assert UN('I',m.b[0],4)==(0,) and UN('II',m.b[1],72)==(0,0)
    shapes={m.name(i):i for i in range(len(m.b)) if m.type(i)=='BSTriShape'}
    assert len(shapes) in (20,21) and FIXED<=shapes.keys()
    ring=UN('3f',m.b[shapes['DWL_Test_FixedRing']],72)
    pelvis_t=UN('3f',m.b[1],16)
    pelvis_r=UN('9f',m.b[1],28)
    assert close(pelvis_r,I) and UN('f',m.b[1],64)==(1,)
    # Local offset of the fixed ring center, in the original pelvis coordinate system.
    pin=mul(tuple(pelvis_r[3*j+i] for i in range(3) for j in range(3)),tuple(a-b for a,b in zip(ring,pelvis_t)))
    assert -16.0 < ring[1] < 12.0 and 74.0 < ring[2] < 76.0
    first=len(m.strings)
    m.strings.extend((MARK,PHYS,*BONES))
    extra=m.add('NiStringExtraData',PACK('II',first,first+1))
    node=[]
    for i,name in enumerate(BONES):
        # Cloned by FSMP as children of the existing actor's pelvis at load.
        node.append(m.add('NiNode',PACK('IIiI3f9ffiII',first+2+i,0,-1,14,*pin,*I,1.0,-1,0,0)))
    m.b[0][4:8]=PACK('II',1,extra)
    m.b[1][72:76]=PACK('III',2,*node)
    for name, ix in shapes.items():
        shp=m.b[ix]
        assert len(shp)==120
        ixsk,=UN('I',shp,88)
        assert m.type(ixsk)=='BSDismemberSkinInstance'
        sk=m.b[ixsk]
        skd,skp,root,nb,bone,np,flags,slot=UN('IIIIIIHH',sk)
        assert (root,nb,bone,np,flags,slot)==(0,1,1,1,257,55)
        assert m.type(skd)=='NiSkinData' and m.type(skp)=='NiSkinPartition'
        SET('I',sk,16,node[name not in FIXED])
        data=m.b[skd]
        assert UN('IB',data,52)==(1,1)
        translation=UN('3f',data,93)
        assert close(translation,tuple(-x for x in pelvis_t))
        center=UN('3f',data,109)
        SET('3f',data,93,*(a-b for a,b in zip(translation,pin)))
        SET('3f',data,109,*(a-b for a,b in zip(center,pin)))
        nverts,=UN('H',data,125)
        assert len(data)==127+6*nverts
        weights=[UN('Hf',data,127+6*j) for j in range(nverts)]
        assert nverts and weights==[(j,1.0) for j in range(nverts)]
        assert close(tuple(a+b+c for a,b,c in zip(UN('3f',data,93),pelvis_t,pin)),(0,0,0))
    new=m.write()
    check(raw,new)
    return new

def check(raw,new):
    a,b=Model(raw),Model(new)
    assert b.write()==new and a.strings==b.strings[:-4]
    assert len(b.b)==len(a.b)+3
    root=b.b[0];pelvis=b.b[1]
    assert UN('II',root,4)==(1,len(a.b))
    assert UN('III',pelvis,72)==(2,len(a.b)+1,len(a.b)+2)
    assert b.type(len(a.b))=='NiStringExtraData'
    mark,path=UN('II',b.b[len(a.b)])
    assert (b.strings[mark],b.strings[path])==(MARK,PHYS)
    assert tuple(b.name(i) for i in range(len(a.b)+1,len(b.b)))==BONES
    rigged={}
    for i in range(2,len(a.b)):
        typename=a.type(i)
        assert typename==b.type(i)
        x,y=a.b[i],b.b[i]
        if typename=='NiSkinData':
            assert x[:93]==y[:93] and x[105:109]==y[105:109] and x[121:]==y[121:]
        elif typename=='BSDismemberSkinInstance':
            assert x[:16]==y[:16] and x[20:]==y[20:]
        else:
            assert x==y  # Every source vertex, triangle, shader and texture block stays identical.
        if typename=='BSTriShape':
            sid,=UN('I',y,88)
            bid,=UN('I',b.b[sid],16)
            rigged[b.name(i)]=b.name(bid)
    assert {k for k,v in rigged.items() if v==BONES[0]}==FIXED
    assert set(rigged.values())==set(BONES)
    if 'DWL_Test_DWL_FlameVisual' in rigged:assert rigged['DWL_Test_DWL_FlameVisual']==BONES[1]

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path,help='original mod root containing meshes/DWL')
    parser.add_argument('output',type=Path,help='MO2 overlay root containing only modified assets')
    args=parser.parse_args()
    assert args.source.resolve()!=args.output.resolve()
    allnifs=sorted((args.source/'meshes/DWL').glob('DWL_Lantern_*.nif'))
    assert len(allnifs)==6
    for f in allnifs:
        out=args.output/f.relative_to(args.source);out.parent.mkdir(parents=True,exist_ok=True)
        out.write_bytes(rig(f.read_bytes()))
        print(f"PASS {f.name}: fixed mounts + new swing bone on original skin; geometry/materials and slots unchanged")
    cfg=args.output/PHYS;cfg.parent.mkdir(parents=True,exist_ok=True);cfg.write_text(RULES)
