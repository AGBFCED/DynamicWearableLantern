"""Retain all old local form IDs, mark ESP light and add Nordic armor."""
from lantern_audio import P,U,Z,records,rec,grp
from pathlib import Path
import sys

PTH=Path(sys.argv[1]);old=PTH.read_bytes()
header,groups=records(old)
def read_records(raw):
    pos=24
    while pos<len(raw):
        t,n,flag,fid,rev,ver,u=U('4sIIIIHH',raw,pos)
        assert flag==0 and ver==44 and pos+n+24<=len(raw)
        end=pos+n+24;at=pos+24;f=[]
        while at<end:
            k,s=U('4sH',raw,at);at+=6;assert at+s<=end;f.append((k,raw[at:at+s]));at+=s
        yield fid,t,f,raw[pos:end]
        pos=end
orig=dict(groups);aa=0x01000812;item=0x01000813;craft=0x01000814;stock=0x01000815;oil=0x0100080C
base_armor=next(f for fid,t,f,raw in read_records(orig[b'ARMO']) if fid==0x01000801)
base_addon=next(f for fid,t,f,raw in read_records(orig[b'ARMA']) if fid==0x01000800)
world=Z(r'DWL\Nordic\World_OFF.nif')
model=Z(r'DWL\Nordic\BackRight_OFF.nif')
repl_armor={b'EDID':Z('DWL_NordicWearableLantern'),b'FULL':Z('DWL Nordic Lantern'),
            b'MOD2':world,b'MOD4':world,b'MODL':P('I',aa),b'DATA':P('If',45,0.55)}
repl_addon={b'EDID':Z('DWL_NordicWearableLanternAA'),b'MOD2':model,b'MOD3':model}
draft=[]
for kind,raw in groups:
    if kind==b'LVLI': continue
    rr=list(read_records(raw));kept=[entry for entry in rr if entry[0] not in (aa,item,craft)]
    if kind==b'ARMO':tail=rec(kind,item,[(k,repl_armor.get(k,v)) for k,v in base_armor])
    elif kind==b'ARMA':tail=rec(kind,aa,[(k,repl_addon.get(k,v)) for k,v in base_addon])
    elif kind==b'COBJ':
        tail=rec(kind,craft,[(b'EDID',Z('DWL_RecipeNordicLantern')),(b'COCT',P('I',2)),
            (b'CNTO',P('II',0x0005ACE4,2)),(b'CNTO',P('II',0x000800E4,1)),(b'CNAM',P('I',item)),
            (b'BNAM',P('I',0x00088105)),(b'NAM1',P('H',1))])
    else:tail=b''
    b=[]
    for ident,_,f,raw_rec in kept:
        if ident==oil:
            b.append(rec(kind,oil,[(k,P('I',10)+v[4:] if k==b'DATA' else v) for k,v in f]))
        else:b.append(raw_rec)
    draft.append((kind,grp(kind,b''.join(b)+tail)))
draft.append((b'LVLI',grp(b'LVLI',rec(b'LVLI',stock,[(b'EDID',Z('DWL_GeneralMerchantOilStock')),(b'OBND',bytes(12)),(b'LVLD',bytes(1)),(b'LVLF',bytes(1)),(b'LLCT',bytes([1])),(b'LVLO',P('H2xIH2x',1,oil,5))]))))
total=len(draft)+sum(len(list(read_records(g))) for _,g in draft)
head=rec(b'TES4',0,[(k,P('fII',1.70,total,0x816) if k==b'HEDR' else Z('DWL wearable lanterns; oil supply') if k==b'SNAM' else v) for k,v in header])
head=head[:8]+P('I',U('I',old,8)[0]|0x200)+head[12:]
new=head+b''.join(g for _,g in draft)
before={i:b for _,g in groups for i,t,f,b in read_records(g)}
after={i:b for _,g in draft for i,t,f,b in read_records(g)}
assert all(after[i]==before[i] for i in before if i not in (oil,aa,item,craft,stock))
assert set(after)-set(before)<= {aa,item,craft,stock}
assert all(0x800<=(i&0xffffff)<=0xFFF for i in after)
assert U('I',new,8)[0]&0x200
PTH.write_bytes(new)
print(f'ESPFE: {len(before)} prior records, {len(after)} current records, oil base value 10; all prior FormIDs preserved.')
