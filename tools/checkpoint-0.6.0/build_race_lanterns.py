from pathlib import Path
from hashlib import sha256
import struct,sys
P=lambda f,*a:struct.pack('<'+f,*a)
U=lambda f,b,i=0:struct.unpack_from('<'+f,b,i)
Z=lambda s:s.encode('utf-8')+b'\0'
S=lambda i:0x01000000|i
src=Path(sys.argv[1]); dst=Path(sys.argv[2]); assert src.resolve()!=dst.resolve()
b=src.read_bytes(); assert sha256(b).hexdigest()=='1346c03cd73acb147bd99587baed492ce7589e23db8250e04b182b7a6202e52f'
def fields(r):
 i=24
 while i<len(r):
  k,n=U('4sH',r,i); i+=6
  assert i+n<=len(r) and k!=b'XXXX'
  yield k,r[i:i+n]; i+=n
def rec(r,i,f):
 x=b''.join(P('4sH',k,len(v))+v for k,v in f)
 return r[:4]+P('I',len(x))+r[8:12]+P('I',i)+r[16:24]+x
def clone(r,i,f): return rec(r,i,((k,f.get(k,v)) for k,v in fields(r)))
i=24+U('I',b,4)[0]; h=b[:i]; gs=[]; old={}
while i<len(b):
 g=b[i:i+24]; n=U('I',g,4)[0]; end=i+n; i+=24; rows=[]
 while i<end:
  l,fid=U('I4xI',b,i+4); r=b[i:i+24+l]; rows.append((fid,r)); old[fid]=r; i+=24+l
 assert i==end; gs.append((g,rows))
races=['Dunmer','Altmer','Dwemer','Khajiit','Argonian']
names=['던머 잿불 랜턴','알트머 태양잎 랜턴','드웨머 에테르 화로','카짓 쌍월 랜턴','아르고니안 히스트 수액등']
prices=[50,65,70,60,45]; weights=[.55,.40,.85,.50,.45]; metal=[2,2,3,2,1]; leather=[1,2,1,2,2]; changes={}
for i,race in enumerate(races):
 a,d,c=S(0x820+i),S(0x825+i),S(0x82a+i); path='DWL\\'+race+'\\'; world=Z(path+'World_OFF.nif'); wear=Z(path+'BackRight_OFF.nif'); ed='DWL_'+race+'WearableLantern'
 changes[a]=clone(old[S(0x813)],a,{b'EDID':Z(ed),b'FULL':Z(names[i]),b'MOD2':world,b'MOD4':world,b'MODL':P('I',d),b'DATA':P('If',prices[i],weights[i])})
 changes[d]=clone(old[S(0x812)],d,{b'EDID':Z(ed+'AA'),b'MOD2':wear,b'MOD3':wear})
 x=iter([P('II',0x05ace4,metal[i]),P('II',0x0800e4,leather[i])]); re={b'EDID':Z('DWL_Recipe'+race+'Lantern'),b'CNAM':P('I',a)}; r=old[S(0x814)]
 changes[c]=rec(r,c,((k,next(x) if k==b'CNTO' else re.get(k,v)) for k,v in fields(r)))
s=S(0x815); r=old[s]; e=[v for k,v in fields(r) if k==b'LVLO']+[P('H2xIH2x',1,S(0x820+i),1) for i in range(5)]
changes[s]=rec(r,s,[(k,P('B',len(e)) if k==b'LLCT' else v) for k,v in fields(r) if k!=b'LVLO']+[(b'LVLO',v) for v in e])
ver,count,_=U('fII',dict(fields(h))[b'HEDR']); o=[clone(h,0,{b'HEDR':P('fII',ver,count+15,0x82f)})]
for g,rows in gs:
 raw=b''.join([changes.get(fid,r) for fid,r in rows]+[r for fid,r in changes.items() if fid not in old and r[:4]==g[8:12]])
 o += [g[:4]+P('I',len(raw)+24)+g[8:],raw]
result=b''.join(o); assert len(result)==6559 and sha256(result).hexdigest()=='82c3dc0e14ad71c9c482c40bd7246d11ee0351a9a80fe20a974f390746455769'
dst.parent.mkdir(parents=True,exist_ok=True); dst.write_bytes(result)
