"""Patch the exact DWL 0.5.8 ESP without reassigning existing records."""
from hashlib import sha256
from pathlib import Path
from struct import pack, unpack_from
from sys import argv
from zipfile import ZipFile
P=lambda f,*a:pack('<'+f,*a)
U=lambda f,b,p=0:unpack_from('<'+f,b,p)
Z=lambda s:s.encode('utf-8')+b'\0'
IRON,NORDIC,OIL,STOCK,RECIPE=(0x01000801,0x01000813,0x0100080C,0x01000815,0x01000816)
names={IRON:'철제 랜턴',NORDIC:'노르딕 랜턴'}
items=[(OIL,5),(IRON,1),(NORDIC,1)]
def subs(raw):
 p=24; out=[]
 while p<len(raw):
  k,n=U('4sH',raw,p); p+=6
  assert k!=b'XXXX' and p+n<=len(raw)
  out.append((k,raw[p:p+n]));p+=n
 return out
def rec(raw,fields):
 b=b''.join(P('4sH',k,len(v))+v for k,v in fields)
 return raw[:4]+P('I',len(b))+raw[8:24]+b
def unpack(raw):
 assert raw[:4]==b'TES4'
 p=24+U('I',raw,4)[0]; h=raw[:p]; gs=[]
 while p<len(raw):
  sig,n,kind,gt=U('4sI4sI',raw,p); assert sig==b'GRUP' and gt==0 and 24<=n<=len(raw)-p
  g=raw[p:p+24]; a=p+24; rows=[]
  while a<p+n:
   k,z,flags,fid,rev,ver,unk=U('4sIIIIHH',raw,a); assert k==kind and a+24+z<=p+n and ver==44 and not flags&0x40000 and 0x01000800<=fid<=0x01000fff
   rows.append((fid,raw[a:a+24+z])); a+=24+z
  assert a==p+n
  gs.append((kind,g,rows));p+=n
 return h,gs
with ZipFile(argv[1]) as z: old=z.read('DynamicWearableLantern.esp')
h,gs=unpack(old); hd=dict(subs(h)); ver,n,nxt=U('fII',hd[b'HEDR'])
assert U('I',h,8)==(0x200,) and hd[b'MAST']==b'Skyrim.esm\0' and nxt==0x816 and n==sum(1+len(g) for _,_,g in gs)
flat={i:r for _,_,g in gs for i,r in g};assert len(flat)==12 and RECIPE not in flat
out=[rec(h,[(k,P('fII',ver,n+1,nxt+1) if k==b'HEDR' else v[:-1]+b' <cp:utf8>\0' if k==b'SNAM' else v) for k,v in subs(h)])]
new_recipe=rec(P('4sIIIIHH',b'COBJ',0,0,RECIPE,0,44,0),[(b'EDID',Z('DWL_RecipeIronLantern')),(b'COCT',P('I',2)),(b'CNTO',P('II',0x0005ACE4,1)),(b'CNTO',P('II',0x000800E4,1)),(b'CNAM',P('I',IRON)),(b'BNAM',P('I',0x00088105)),(b'NAM1',P('H',1))])
for kind,gr,rows in gs:
 blobs=[]
 for fid,r in rows:
  if fid in names:
   f=subs(r); assert sum(k==b'FULL' for k,_ in f)==sum(k==b'DESC' for k,_ in f)==1 and not any(k in (b'KSIZ',b'KWDA') for k,_ in f)
   z=[]
   for k,v in f:
    if k==b'DESC': z += [(b'KSIZ',P('I',1)),(b'KWDA',P('I',0x0008F95B))]
    z.append((k,Z(names[fid]) if k==b'FULL' else v))
   r=rec(r,z)
  elif fid==STOCK:
   f=subs(r);assert [U('H2xIH2x',v) for k,v in f if k==b'LVLO']==[(1,OIL,5)]
   r=rec(r,[(k,b'\x04' if k==b'LVLF' else b'\3' if k==b'LLCT' else v) for k,v in f if k!=b'LVLO']+[(b'LVLO',P('H2xIH2x',1,i,c)) for i,c in items])
  blobs.append(r)
 if kind==b'COBJ':blobs.append(new_recipe)
 body=b''.join(blobs);out.append(gr[:4]+P('I',len(body)+24)+gr[8:]+body)
data=b''.join(out); h2,g2=unpack(data); f2={i:r for _,_,g in g2 for i,r in g}
assert set(f2)==set(flat)|{RECIPE} and all(f2[i]==r for i,r in flat.items() if i not in {IRON,NORDIC,STOCK})
assert sha256(data).hexdigest()=='1346c03cd73acb147bd99587baed492ce7589e23db8250e04b182b7a6202e52f'
assert U('I',h2,8)==(0x200,)
p=Path(argv[2]);p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data);assert p.read_bytes()==data
print('Verified ESPFE: 12 prior IDs, one forge recipe, shared merchant stock, UTF-8 display names.')
