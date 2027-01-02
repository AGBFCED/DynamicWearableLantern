"""Check the shipped assets independently of the in-game SKSE plugin."""
from pathlib import Path
from zipfile import ZipFile
import sys
import xml.etree.ElementTree as ET
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from unify import base,legacy,records,get,verify_mesh
assert __debug__
path=Path(sys.argv[1])
with ZipFile(path/'Dynamic_Wearable_Lantern_1.1.3.1_SE-AE_MO2_KO-EN.zip') as z, ZipFile(path/'DWL_1.1.3.1_Update_SE-AE_MO2_KO-EN.zip') as u:
 assert not z.testzip() and not u.testzip()
 assert not any(p.endswith('/DWL.ini') for p in u.namelist())
 for p in u.namelist():
  if not p.startswith('fomod/'):assert z.read(p)==u.read(p)
 meshes=[k for k in z.namelist() if '/Held/' not in k and k.endswith(('_ON.nif','_ON_MaterialTest.nif'))]
 assert len(meshes)==21
 for k in meshes:
  m=verify_mesh(u.read(k))
  extra=m.blocks[m.types.index('NiStringExtraData')]
  xml='Core/'+m.strings[get(extra,4)].decode()
  system=ET.fromstring(u.read(xml))
  names={x.get('name') for x in system.findall('bone')}
  assert len(names)==4 and all(n.encode() in m.strings for n in names)
  assert len(system.findall('generic-constraint'))==2
  shapes=[m.name(i) for i,t in enumerate(m.types) if t=='BSTriShape']
  for hand in [True,False]:
   branch=[n for n in shapes if n.startswith(b'DWL_Held_')==hand]
   assert len(branch)>2 and sum(b'EmbeddedFlame' in n for n in branch)==1
  assert b'NPC L Hand [LHnd]' in m.strings
 print('PASS 21 dual rig meshes, skin references, hidden hand branch, 42 physics constraints')
 for lang in ('en','ko'):
  entries={get(h,12)&0xffffff:(h[:4],get(h,8),fields)
           for gh,ls in records(z.read(f'Language/{lang}/DynamicWearableLantern.esp')) if gh[:4]==b'GRUP'
           for h,fields in ls}
  groups=list(records(z.read(f'Language/{lang}/DynamicWearableLantern.esp')))
  assert get(dict(groups[0][1])[b'HEDR'],4)==len(entries)+len(groups)-1
  assert len(entries)==512 and not set(entries).intersection(range(0x840,0x847))
  crafts=[]
  for id,(t,flags,f) in entries.items():
   d=dict(f)
   if t==b'ARMO':
    assert get(d[b'BOD2'],0)==1<<25 and b'ETYP' not in d and flags&64==0
    addon=get(d[b'MODL'],0)&0xffffff
    model=dict(entries[addon][2])[b'MOD2'].decode().rstrip('\0').replace('\\','/')
    assert 'Core/meshes/'+model in meshes
    if id in legacy:
     canon=dict(entries[base[legacy.index(id)]][2])
     assert d[b'FULL']==canon[b'FULL'] and d[b'MODL']==canon[b'MODL']
   if t==b'COBJ':
    assert get(d[b'BNAM'],0)==0x88105
    crafts.append(get(d[b'CNAM'],0))
   if t==b'LVLI':
    ids=[get(v,4)&0xffffff for k,v in f if k==b'LVLO']
    assert len(ids)==d[b'LLCT'][0] and not set(ids).intersection(legacy)
  assert sorted(crafts)==sorted(0x1000000|i for i in base+[0x80c])
  def stock(i,visited):
   assert i not in visited
   if entries[i][0]!=b'LVLI':return {i}
   children=[get(v,4,'I') for k,v in entries[i][2] if k==b'LVLO']
   assert children and all(v>>24==1 for v in children)
   return set.union(*(stock(v&0xffffff,visited|{i}) for v in children))
  assert stock(0x815,set())==set(base+[0x80c])
  def roll(i):return [get(v,4)&0xffffff for k,v in entries[i][2] if k==b'LVLO']
  assert set(roll(0x850))==set(base)
  for id,number,size in ((0x8ac,21,2),(0xa1b,35,3)):
   pool={tuple(sorted(set(roll(i)))) for i in roll(id)}
   assert len(pool)==number and all(len(x)==size and set(x)<=set(base) for x in pool)
  print('PASS',lang,'7 designs and 7 compatible legacy IDs, crafting and 63 vendor combinations')
