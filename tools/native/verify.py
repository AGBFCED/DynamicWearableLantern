from lantern import *
from collections import Counter
from pathlib import Path

def same(a,b,tol=2.e-4):
 assert np.allclose(a,b,atol=tol,rtol=0),(a,b)
def check(core,packroot):
 counts=Counter()
 root=core/'meshes/DWL'
 out=packroot/'meshes/DWL' 
 for p in sorted(out.rglob('*.nif')):
  rel=p.relative_to(out);n=Nif(p);src=Nif(root/rel);ms=meshes(n);old=meshes(src);handheld='Held' in rel.parts
  if handheld:
   assert p.name=='Held_ON.nif' and src.t+['NiNode']==n.t and n.strings[:-2]==['NPC L Hand [LHnd]' if x=='SHIELD' else x for x in src.strings[:-1]]
   assert len(ms)==len(old) and n.tail==src.tail
   assert n.name(4)=='DWL_Held_DisplayPivot' and n.name(len(n.b)-1)=='DWL_Held_SMP_Swing'
   assert n.b[-1][4:]==n.b[4][4:]==n.b[3][4:]
   g=next(i for i,t in enumerate(n.t) if t=='NiNode' and n.name(i)=='DWL_Held_Grip')
   hand=next(i for i,t in enumerate(n.t) if t=='NiNode' and n.name(i)=='NPC L Hand [LHnd]')
   assert get(n.b[hand],72,'ii')==(1,g)
   prn=next(i for i,t in enumerate(n.t) if t=='NiStringExtraData' and n.name(i)=='Prn')
   assert n.strings[get(n.b[prn],4)]=='NPC L Hand [LHnd]'
   assert get(n.b[g],72,'5i')==(3,3,len(n.b)-1,4,0)
   assert all(x==y for t,x,y in zip(n.t,n.b,src.b) if t not in ['NiNode','NiSkinData','NiSkinPartition','BSTriShape','BSLightingShaderProperty'])
  else:
   assert src.t==n.t and src.strings==n.strings and src.tail==n.tail and len(ms)==len(old)
   assert all(x==y for t,x,y in zip(n.t,n.b,src.b) if t not in ['NiSkinData','NiSkinPartition','BSTriShape','BSLightingShaderProperty'])
  counts['files']+=1
  if not handheld:
   roof,O,M=roofinfo(old)
   assert abs(hit(roof,O[:2])-O[2])<.002
   joined=next(m for m in ms if m.name==roof.name)
   assert len(joined.pos)>len(roof.pos) and joined.bname.endswith('Swing')
   new=(joined.pos[len(roof.pos):]-O)@M
   assert new[:,2].min()<-.62 and abs(new[:,2].max()-2.264)<.003 and abs(new[:,0].max()-8.294)<.005
   assert ms[-1].bname.endswith('Anchor') and ms[-1].name.endswith('BeltClip')
   same(joined.pos[:len(roof.pos)],roof.pos)
   same(new[-1],[7.35,0,.34])
   section=new[-(72*20+42):-42].reshape(72,20,3).mean(axis=1)
   same(section[0],[0,0,.32])
   same(section[-1],[7.35,0,.34])
   assert np.linalg.norm(np.diff(section,axis=0),axis=1).sum()<11
   counts['joined']+=1
  if p.name=='Held_ON.nif':
   assert all(m.skin for m in ms)
   assert all(m.bone==(3 if m.name.endswith('ForgedGrip') else 4) for m in ms)
   assert abs(ms[-1].pos[:,1].max()-3.8)<.01
   ceiling=-1000
   for body in ms[:-2]:
    if flame(body):continue
    pos=body.pos.copy();body.pos[:]=pos@A.T
    ceiling=max(ceiling,hit(body,[4,-2]));body.pos[:]=pos
   assert -1.75<ceiling<-1.20
   # A free rigid rotation cannot raise any eye vertex above its
   # radial envelope. Verify clearance at the maximum allowed tilt.
   xyz=ms[-2].pos-center
   high=xyz[:,1]+np.linalg.norm(xyz[:,[0,2]],axis=1)*np.sin(.35)+np.maximum(0,-xyz[:,1])*(1-np.cos(.35))
   clearance=3.40-center[1]-high.max()
   assert clearance>2.05,clearance
   assert len(xyz)==len(hinge_eye()[0])
   same(ms[-2].pos,hinge_eye()[0][:,:12].copy().view('<f4').reshape(-1,3))
   assert ms[-2].pos[:,1].min()<ceiling<ms[-2].pos[:,1].max()
   assert b'HDT Skinned Mesh Physics Object' in p.read_bytes() and b'DWL_Held.xml' in p.read_bytes()
   counts['hand match']+=1
  for m,a in zip(ms,old):
   assert m.name==a.name and m.bone==a.bone and m.alpha==a.alpha
   assert m.tr.max()<len(m.pos) and np.isfinite(m.pos).all()
   if handheld and m.skin:
    same(v(m.d,93),-center)
    same(v(n.b[m.bone],16),center)
    same(m.bs[:3],m.bound[:3]-center)
    assert m.bname.endswith('Anchor' if m.name.endswith('ForgedGrip') else 'DisplayPivot')
   if flame(m):
    delta=[0,-DOWN,0] if handheld else [0,0,0]
    same(m.pos,a.pos+delta);same(m.bound[:3],a.bound[:3]+delta)
    same(m.tr,a.tr);assert m.sh==a.sh and m.bound[3]==a.bound[3]
    counts['flame']+=1
    continue
   assert m.alpha==-1 and get(m.sh,64,'f')==1.0
   assert get(m.sh,20,'I')&0x19==0x19 and not get(m.sh,20,'I')&0x8000
   same(m.bound,ms[-1].bound)
   assert (np.linalg.norm(m.pos-m.bound[:3],axis=1)<m.bound[3]).all()
   if m.skin:
    if handheld:
     same(m.bound[:3],center)
     same(m.bs[:3],np.zeros(3))
     assert np.linalg.norm(m.pos-center,axis=1).max()+1.14<m.bs[3]
     same(v(m.d,57,9),np.eye(3).ravel())
     same(v(m.d,93),-center)
     same(v(n.b[m.bone],16),center)
     same(v(n.b[m.bone],28,9),np.eye(3).ravel())
    else:assert m.d[:109]==a.d[:109]
    same(m.bs[:3],v(m.d,57,9).reshape(3,3)@m.bound[:3]+v(m.d,93))
    assert m.bs[3]==m.bound[3]
    nv,nt,nb,_,nw=m.info;assert nv==len(m.pos)==get(m.d,125,'H') and nt==len(m.tr) and nb==1 and nw==4
    # GPU and CPU weights, palette indices, partitions and both triangle tables.
    vertex=np.ndarray((nv,12),'u1',m.buf,m.start+28,(m.stride,1))
    assert (vertex==np.frombuffer(s.pack('<4eI',1,0,0,0,0),'u1')).all()
    d=np.frombuffer(m.d,dtype=[('v','<u2'),('w','<f4')],offset=127)
    assert np.array_equal(d['v'],np.arange(nv)) and (d['w']==1).all()
    i=m.io+13
    assert np.array_equal(np.frombuffer(m.part,'<u2',nv,i),np.arange(nv))
    j=i+2*nv+1
    assert (np.frombuffer(m.part,'<f4',nv*4,j).reshape(-1,4)==[1,0,0,0]).all()
    j+=nv*16+1
    assert np.array_equal(np.frombuffer(m.part,'<u2',nt*3,j),m.tr.ravel())
    assert not any(m.part[j+6*nt+1:j+6*nt+1+4*nv])
    assert len(m.part)==m.io+26+22*nv+12*nt
    counts['skinned']+=1
   else:
    assert get(m.b,m.o+100)==len(m.pos)*m.stride+6*len(m.tr)
    assert len(m.b)==m.start+get(m.b,m.o+100)+4
    counts['static']+=1
 print(counts)
 xml=ET.parse(packroot/'SKSE/Plugins/hdtSkinnedMeshConfigs/DWL_Held.xml')
 assert {node.get('name') for node in xml.findall('bone')}=={'DWL_Held_SMP_Anchor','DWL_Held_SMP_Swing'}
 assert counts['files']==49 and counts['joined']==42 and counts['hand match']==7
