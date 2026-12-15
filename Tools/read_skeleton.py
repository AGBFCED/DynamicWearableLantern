"""Read 64-bit Havok Skyrim skeleton skeleton arrays (first valid humanoid rig)."""
from pathlib import Path
from struct import unpack_from
from anim_skyrim import _parse_hkx_sections,_parse_virtual_fixups,_parse_local_fixups,Skeleton,BonePose

def read_rig(path):
    d=Path(path).read_bytes()
    assert d[:8]==bytes.fromhex('57e0e05710c0c010') and d[16]==8 and b'hk_2010.2.0-r1' in d[:64]
    ss=_parse_hkx_sections(d); ds=ss['__data__']; base=ds['offset'];limit=ds['data1']; fix=_parse_local_fixups(d,ds)
    objs=_parse_virtual_fixups(d,ds,ss['__classnames__']['offset'])
    def text(rel):
        off=base+rel
        if not base<=off<limit: raise ValueError('string offset')
        return d[off:d.index(b'\0',off,limit)].decode('utf8')
    def array(o,stride):
        n,=unpack_from('<I',d,base+o+8)
        off=fix[o]
        if not 1<=n<=1024 or not 0<=off<=limit-base-n*stride: raise ValueError('skeleton array')
        return n,off
    for obj,cls in objs:
        if cls!='hkaSkeleton': continue
        for name_at in (16,24):
            try:
                name=text(fix[obj+name_at])
                if '[Root]' not in name:continue
                num, par=array(obj+name_at+8,2)
                nb,bone=array(obj+name_at+24,16)
                np,pose=array(obj+name_at+40,48)
                if num!=nb or nb!=np: continue
                parent=list(unpack_from('<'+'h'*num,d,base+par))
                if any(p>=i or p < -1 for i,p in enumerate(parent)):continue
                names=[text(fix[bone+16*i]) for i in range(num)]
                if not {'NPC L Hand [LHnd]','NPC R Hand [RHnd]','NPC Pelvis [Pelv]'}.issubset(names):continue
                lock=[bool(d[base+bone+16*i+8]) for i in range(num)]
                values=[]
                for i in range(num):
                    fr=unpack_from('<12f',d,base+pose+48*i)
                    values.append(BonePose(list(fr[:3]),list(fr[4:8]),list(fr[8:11])))
                return Skeleton(name,names,parent,values,lock)
            except (KeyError,ValueError,UnicodeDecodeError):
                continue
    raise ValueError('no supported humanoid hkaSkeleton arrays')
if __name__=='__main__':
    import sys
    sk=read_rig(sys.argv[1]); print(sk)
    for i,b in enumerate(sk.bones):
        print(i,sk.parents[i],b,sk.reference_pose[i])
