"""Translate named ESP forms without changing flags, form IDs or gameplay fields."""
from pathlib import Path
import struct
from hashlib import sha256
P=lambda fmt,*a:struct.pack('<'+fmt,*a)
U=lambda fmt,b,o=0:struct.unpack_from('<'+fmt,b,o)
NAMES=[
(0x801,'제국군 순찰등','Imperial Patrol Lantern'),
(0x813,'노드 매듭등','Nordic Knotwork Lantern'),
(0x820,'던머 잿불 랜턴','Dunmer Ember Lantern'),
(0x821,'알트머 태양잎 랜턴','Altmer Sunleaf Lantern'),
(0x822,'드웨머 에테르 화로','Dwemer Aether Brazier'),
(0x823,'카짓 쌍월 랜턴','Khajiiti Twin-Moon Lantern'),
(0x824,'아르고니안 히스트 수액등','Argonian Hist-Sap Lantern'),
]
Z=lambda s:s.encode('utf-8')+bytes(1)
fields_by_locale={code:{i:Z(names[lang]) for i,*names in NAMES} for lang,code in enumerate(('ko','en'))}
for i,(_,ko,en) in enumerate(NAMES):
 fields_by_locale['ko'][0x830+i]=Z(ko+' (왼손)')
 fields_by_locale['en'][0x830+i]=Z(en+' (Left Hand)')
fields_by_locale['ko'][0x80c]=Z('랜턴 기름')
fields_by_locale['en'][0x80c]=Z('Lantern Oil')
def fields(rec):
 i=24
 while i<len(rec):
  name,sz=U('4sH',rec,i);i+=6
  assert i+sz<=len(rec) and name!=b'XXXX'
  yield name,rec[i:i+sz]
  i+=sz
 assert i==len(rec)
def walk(b):
 start=24+U('I',b,4)[0];assert b[:4]==b'TES4'
 i=start
 while i<len(b):
  grp=b[i:i+24];assert grp[:4]==b'GRUP' and U('I',grp,12)[0]==0
  end=i+U('I',grp,4)[0];i+=24;records=[]
  while i<end:
   sz,idx=U('I4xI',b,i+4)
   rec=b[i:i+24+sz];assert rec[:4]==grp[8:12] and len(rec)==24+sz
   records.append((idx,rec));i+=24+sz
  assert i==end
  yield grp,records
 assert i==len(b)
def make(source,locale):
 changed=set()
 out=[source[:24+U('I',source,4)[0]]]
 for gh,recs in walk(source):
  block=[]
  for idx,r in recs:
   local=idx&0xfff
   if local not in fields_by_locale[locale]:block.append(r);continue
   assert (idx>>24)==1 and r[:4] in (b'MISC',b'ARMO') and local not in changed
   mapped=[(k,fields_by_locale[locale][local] if k==b'FULL' else v) for k,v in fields(r)]
   assert sum(k==b'FULL' for k,v in mapped)==1
   raw=b''.join(P('4sH',k,len(v))+v for k,v in mapped)
   block.append(r[:4]+P('I',len(raw))+r[8:24]+raw);changed.add(local)
  payload=b''.join(block);out.extend([gh[:4]+P('I',24+len(payload))+gh[8:24],payload])
 assert set(fields_by_locale[locale])==changed
 return b''.join(out)
def verify(before,after,locale):
 assert before[:24+U('I',before,4)[0]]==after[:24+U('I',after,4)[0]]
 a=list(walk(before));b=list(walk(after));assert len(a)==len(b)
 n=0
 for (ga,xa),(gb,xb) in zip(a,b):
  assert ga[:4]==gb[:4] and ga[8:]==gb[8:] and len(xa)==len(xb)
  for (ia,ra),(ib,rb) in zip(xa,xb):
   assert ia==ib and ra[:4]==rb[:4] and ra[8:24]==rb[8:24]
   local=ia&0xfff
   if local not in fields_by_locale[locale]:assert ra==rb;continue
   x=list(fields(ra));y=list(fields(rb));assert len(x)==len(y)
   for (ka,da),(kb,db) in zip(x,y):
    assert ka==kb
    if ka==b'FULL':assert db==fields_by_locale[locale][local];n+=1
    else:assert da==db
 assert n==15
 return n
if __name__=='__main__':
 import sys
 source=Path(sys.argv[1]).read_bytes()
 for locale in ('en','ko'):
  value=make(source,locale);n=verify(source,value,locale)
  path=Path(f'language/{locale}/DynamicWearableLantern.esp');path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(value)
  ini=path.parent/'SKSE/Plugins/DWL_Language.ini';ini.parent.mkdir(parents=True,exist_ok=True);ini.write_bytes(f'[DWL]\r\nKorean={int(locale=="ko")}\r\n'.encode())
  print(f'PASS {locale}: {n} translated item names; same FormIDs and gameplay fields; {sha256(value).hexdigest()}')
