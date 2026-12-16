from zipfile import ZipFile
from struct import unpack_from as u
roles=['Imperial','Nordic','Dunmer','Altmer','Dwemer','Khajiit','Argonian']
with ZipFile('../d625-release/DWL_0.7.5_MO2.zip') as z:
    b=z.read('DynamicWearableLantern.esp');assert b[:4]==b'TES4'
    def fields(r):
        i=24
        while i<len(r):
            k,n=u('<4sH',r,i);i+=6;assert i+n<=len(r) and k!=b'XXXX'
            yield k,r[i:i+n]
            i+=n
    p=24+u('<I',b,4)[0];forms={}
    while p<len(b):
        assert b[p:p+4]==b'GRUP'
        end=p+u('<I',b,p+4)[0];p+=24
        while p<end:
            size,idx=u('<I4xI',b,p+4)
            forms[idx&0xFFF]=b[p:p+24+size];p+=24+size
        assert p==end
    for i,r in enumerate(roles):
        armor, addon=forms[0x830+i],forms[0x838+i]
        assert armor[:4]==b'ARMO' and addon[:4]==b'ARMA'
        a,aa=dict(fields(armor)),dict(fields(addon))
        assert u('<I',a[b'ETYP'])[0]==0x141e8
        assert u('<I',a[b'MODL'])[0]&0xFFF==0x838+i
        assert u('<I',a[b'BOD2'])[0]==u('<I',aa[b'BOD2'])[0]==1<<9
        path=f'DWL\\Held\\{r}\\Held_ON.nif'.encode()+b'\0'
        assert aa[b'MOD2']==aa[b'MOD3']==path
        assert b'MOD4' not in aa and b'MOD5' not in aa
        for state in ['ON','OFF']:
            nif=z.read(f'meshes/DWL/Held/{r}/Held_{state}.nif')
            assert b'DWL_Held_Grip' in nif and b'SHIELD' in nif
            assert (b'DWL_Held_EmbeddedFlame' in nif)==(state=='ON')
print('PASS all 7 held armors / add-ons and 14 held meshes agree; matching slot and distinct third-person-only representation')
