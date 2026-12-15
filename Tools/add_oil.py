"""Extend the existing DWL ESP without changing the original ARMO or ARMA."""
from pathlib import Path
import struct

ROOT=Path(__file__).resolve().parents[1]
FILE=ROOT/'ModFiles'/'DynamicWearableLantern.esp'
P=lambda fmt,*val:struct.pack('<'+fmt,*val)
U=lambda fmt,buf,p=0:struct.unpack_from('<'+fmt,buf,p)
Z=lambda s:s.encode('ascii')+b'\0'

def rec(typ,fid,fields):
    data=b''.join(key+P('H',len(val))+val for key,val in fields)
    return typ+P('IIIIHH',len(data),0,fid,0,44,0)+data

def grp(typ,data):
    return b'GRUP'+P('I4siHHI',24+len(data),typ,0,0,0,0)+data

def fields(buf,p,end):
    while p<end:
        key,n=U('4sH',buf,p);p+=6
        assert p+n<=end
        yield key,buf[p:p+n]
        p+=n
    assert p==end

def extend(old):
    t,n=U('4sI',old)
    assert t==b'TES4'
    top=list(fields(old,24,24+n))
    assert [v for k,v in top if k==b'MAST']==[Z('Skyrim.esm')]
    retained=[];p=24+n
    while p<len(old):
        sig,size,tag=U('4sI4s',old,p)
        assert sig==b'GRUP' and size>=24 and p+size<=len(old)
        if tag in (b'ARMO',b'ARMA'):
            retained.append((tag,old[p:p+size]))
        else:
            assert tag in (b'COBJ',b'MISC')
        p+=size
    assert {t for t,_ in retained}=={b'ARMO',b'ARMA'} and len(retained)==2
    oil=0x0100080C; recipe=0x0100080D
    ingredient=0x000F11C0; forge=0x00088105
    out=rec(b'TES4',0,[(k,P('fII',1.7,8,0x80E) if k==b'HEDR' else Z('DWL single-item runtime; lantern oil recipe') if k==b'SNAM' else v) for k,v in top])
    out+=b''.join(b for _,b in retained)
    out+=grp(b'MISC',rec(b'MISC',oil,[(b'EDID',Z('DWL_LanternOil')),(b'OBND',P('hhhhhh',-4,-4,0,4,4,15)),(b'FULL',Z('Lantern Oil')),(b'MODL',Z(r'Clutter\Potions\Potion01.nif')),(b'DATA',P('If',5,0.1))]))
    out+=grp(b'COBJ',rec(b'COBJ',recipe,[(b'EDID',Z('DWL_RecipeLanternOil')),(b'COCT',P('I',1)),(b'CNTO',P('II',ingredient,1)),(b'CNAM',P('I',oil)),(b'BNAM',P('I',forge)),(b'NAM1',P('H',2))]))
    return out

if __name__=='__main__':
    new=extend(FILE.read_bytes())
    assert extend(new)==new
    FILE.write_bytes(new)
    print('PASS: DWL oil + forge recipe; single original armor and addon preserved; generator is idempotent.')
