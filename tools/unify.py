"""Combine DWL's belt and hand skins under one SSE root. Input: the 1.1.0 archive."""
import struct as s
import xml.etree.ElementTree as ET
def pack(fmt,*v):return s.pack('<'+fmt,*v)
def get(b,i,f='i'):return s.unpack_from('<'+f,b,i)[0]
def put(b,i,x,f='i'):s.pack_into('<'+f,b,i,x)
def string(x):return pack('I',len(x))+x
class Mesh:
 def __init__(self,b):
  i=b.index(10)+10
  self.prefix=b[:i]
  def number(f='i'):
   nonlocal i
   x=get(b,i,f);i+=s.calcsize('<'+f);return x
  def take(n):
   nonlocal i
   i+=n;return b[i-n:i]
  n=number()
  start=i
  assert number()==100
  for _ in range(3):take(number('B'))
  self.meta=b[start:i]
  types=[take(number()) for _ in range(number('H'))]
  self.types=[types[number('H')].decode() for _ in range(n)]
  sizes=[number() for _ in range(n)]
  count=number();number()
  self.strings=[take(number()) for _ in range(count)]
  assert number()==0
  self.blocks=[bytearray(take(l)) for l in sizes]
  assert b[i:]==pack('II',1,0)
 def name(self,j):return self.strings[get(self.blocks[j],0)]
 def index(self,x):
  if x not in self.strings:self.strings.append(x)
  return self.strings.index(x)
 def encode(self):
  ts=list(dict.fromkeys(self.types))
  return (self.prefix+pack('I',len(self.blocks))+self.meta+pack('H',len(ts))+
    b''.join(string(t.encode()) for t in ts)+b''.join(pack('H',ts.index(t)) for t in self.types)+
    b''.join(pack('I',len(b)) for b in self.blocks)+pack('II',len(self.strings),max(map(len,self.strings)))+
    b''.join(map(string,self.strings))+pack('I',0)+b''.join(self.blocks)+pack('II',1,0))
def children(b):
 offset=72+get(b,4)*4
 assert len(b)==offset+8+get(b,offset)*4 and get(b,len(b)-4)==0
 return [get(b,o) for o in range(offset+4,len(b)-4,4)]
def merge(belt,held,xml):
 a,h=Mesh(belt),Mesh(held)
 assert a.types[0]==h.types[0]=='NiNode'
 if b'DWL_Held_Grip' in a.strings:return belt
 extra=a.blocks[a.types.index('NiStringExtraData')]
 put(extra,4,a.index(xml.encode()))
 idx={0:0,-1:-1}
 for j,t in enumerate(h.types):
  if j and t not in ('NiStringExtraData','BSXFlags'):
   idx[j]=len(a.blocks);a.types.append(t);a.blocks.append(h.blocks[j].copy())
 for j,dest in idx.items():
  if j<=0:continue
  b=a.blocks[dest];t=h.types[j]
  def ref(*offsets):
   for off in offsets:put(b,off,idx[get(b,off)])
  def label(off):
   if get(b,off)>=0:put(b,off,a.index(h.strings[get(b,off)]))
  if t in ('NiNode','BSTriShape'):
   assert get(b,4)==0 and get(b,8)==-1 and get(b,68)==-1
   name=h.name(j)
   if t=='NiNode':
    ref(*(76+4*i for i in range(len(children(b)))))
   else:
    if not name.startswith(b'DWL_Held_'):name=b'DWL_Held_'+name.removeprefix(b'DWL_')
    put(b,12,get(b,12,'I')|1,'I')
    ref(88,92,96)
   put(b,0,a.index(name))
  elif t=='BSDismemberSkinInstance':
   assert get(b,8)==0 and get(b,12)==1 and get(b,20)==1 and len(b)==28
   ref(0,4,16);put(b,26,55,'H')
  elif t=='BSLightingShaderProperty':
   assert get(b,8)==0
   label(4);ref(12,40)
  elif t in ('NiAlphaProperty','BSEffectShaderProperty'):
   assert get(b,4)==0
   label(0);ref(8)
  elif t=='NiFloatInterpolator':ref(4)
  elif t=='BSEffectShaderPropertyFloatController':ref(0,22,26)
  else:assert t in ('NiFloatData','NiSkinData','NiSkinPartition','BSShaderTextureSet'),t
 root=a.blocks[0]
 kids=children(root)+[idx[j] for j in children(h.blocks[0])]
 a.blocks[0]=root[:72+4*get(root,4)]+pack('I',len(kids))+b''.join(pack('i',k) for k in kids)+pack('I',0)
 data=a.encode()
 verify_mesh(data)
 return data
def verify_mesh(data):
 m=Mesh(data)
 refs=set()
 def visit(j):
  assert 0<=j<len(m.blocks) and j not in refs
  refs.add(j);b=m.blocks[j]
  if m.types[j]=='NiNode':
   for c in children(b):visit(c)
  else:assert m.types[j]=='BSTriShape'
 visit(0)
 names={m.name(j) for j in refs}
 assert len(names)==len(refs)
 assert {b'DWL_Held_Grip',b'DWL_Held_EmbeddedFlame',b'NPC L Hand [LHnd]',b'NPC Pelvis [Pelv]'}<=names
 assert len([i for i in names if b'EmbeddedFlame' in i])==2
 def target(b,off,*ts):
  j=get(b,off)
  assert 0<=j<len(m.types) and m.types[j] in ts,(off,j,ts)
  return m.blocks[j]
 for j,t in enumerate(m.types):
  b=m.blocks[j]
  if t=='BSTriShape':
   assert j in refs
   if m.name(j).startswith(b'DWL_Held_'):assert get(b,12)&1
   target(b,88,'BSDismemberSkinInstance');target(b,92,'BSLightingShaderProperty','BSEffectShaderProperty')
   if get(b,96)!=-1:target(b,96,'NiAlphaProperty')
  if t=='BSDismemberSkinInstance':
   target(b,0,'NiSkinData');target(b,4,'NiSkinPartition');target(b,16,'NiNode')
   assert get(b,26,'H')==55 and get(b,8)==0
  if t=='BSLightingShaderProperty':target(b,40,'BSShaderTextureSet')
  if t=='BSEffectShaderProperty' and get(b,8)!=-1:
   ctrl=target(b,8,'BSEffectShaderPropertyFloatController')
   assert get(ctrl,22)==j
   target(target(ctrl,26,'NiFloatInterpolator'),4,'NiFloatData')
 return m
base=[0x801,0x813,*range(0x820,0x825)]
legacy=list(range(0x830,0x837))
def records(blob):
 p=0
 while p<len(blob):
  t=blob[p:p+4];n=get(blob,p+4,'I')
  if t==b'GRUP':
   assert n>=24 and p+n<=len(blob)
   yield blob[p:p+24],list(records(blob[p+24:p+n]))
   p+=n;continue
  assert get(blob,p+8,'I')&0x40000==0
  q=p+24;fields=[]
  while q<p+n+24:
   size=get(blob,q+4,'H')
   fields.append((blob[q:q+4],blob[q+6:q+6+size]));q+=6+size
  assert q==p+n+24
  yield blob[p:p+24],fields
  p=q
 assert p==len(blob)
def esp(blob):
 groups=list(records(blob))
 # Keep all inventory FormIDs stable. These seven unused recipes have no
 # reason to exist even at a disabled crafting station.
 removed=set()
 for gh,ls in groups:
  if gh[:4]!=b'GRUP' or gh[8:12]!=b'COBJ':continue
  kept=[]
  for h,fi in ls:
   if h[:4]==b'COBJ' and get(dict(fi)[b'CNAM'],0,'I') in {0x1000000|i for i in legacy}:
    removed.add(get(h,12,'I')&0xffffff)
   else:kept.append((h,fi))
  ls[:]=kept
 assert removed==set(range(0x840,0x847))
 count=sum(1+len(ls) for gh,ls in groups if gh[:4]==b'GRUP')
 forms={get(h,12)&0xffffff:fields for gh,ls in groups if gh[:4]==b'GRUP' for h,fields in ls if h[:4]==b'ARMO'}
 # Route rolls to exactly C(7,2) and C(7,3) unique sets. Keep unreferenced
 # legacy records for old saves, without ever issuing a hand-only item.
 sets={2:[],3:[]}
 for gh,ls in groups:
  if gh[:4]!=b'GRUP':continue
  for h,fi in ls:
   if h[:4]!=b'LVLI':continue
   ids=[get(v,4)&0xffffff for k,v in fi if k==b'LVLO']
   if len(ids) in sets and all(i in base for i in ids):sets[len(ids)].append(get(h,12,'I'))
 assert (len(sets[2]),len(sets[3]))==(21,35)
 def encode(group):
  result=bytearray()
  for header,items in group:
   h=bytearray(header);ty=h[:4];id=get(h,12)&0xffffff
   if ty==b'GRUP':
    data=encode(items);put(h,4,len(data)+24);result+=h+data;continue
   if ty==b'ARMO' and id in legacy:
    # Keep the old FormID and EDID to preserve inventory and user references.
    items=[(k,dict(items)[k] if k==b'EDID' else v) for k,v in forms[base[legacy.index(id)]]]
    put(h,8,get(h,8,'I')&~64,'I')
   if ty==b'LVLI' and id in (0x8ac,0xa1b):
    pool=sets[2 if id==0x8ac else 3]
    template=dict(items)[b'LVLO']
    items=[(k,bytes([len(pool)]) if k==b'LLCT' else v) for k,v in items if k!=b'LVLO']
    items.extend((b'LVLO',template[:4]+pack('I',key)+template[8:]) for key in pool)
   if ty==b'LVLI' and id==0x850:
    items=[(k,b'\x07' if k==b'LLCT' else v) for k,v in items if k!=b'LVLO' or (get(v,4)&0xffffff) in base]
   data=bytearray()
   seen=set()
   for k,v in items:
    if ty==b'TES4' and k==b'HEDR':v=v[:4]+pack('I',count)+v[8:]
    if ty==b'ARMA' and k in (b'MOD2',b'MOD3') and id in [0x800,0x812,*range(0x825,0x82a)]:
     v=v.replace(b'_OFF.nif',b'_ON_MaterialTest.nif' if id==0x800 else b'_ON.nif')
    if ty==b'LVLI' and k==b'LVLO':
     key=get(v,4)&0xffffff
     if key in legacy:key=base[legacy.index(key)]
     if key in base:
      assert len(seen)<len(base)
      while key in seen:key=base[(base.index(key)+1)%len(base)]
      seen.add(key);v=v[:4]+pack('I',0x01000000|key)+v[8:]
    data+=k+pack('H',len(v))+v
   put(h,4,len(data));result+=h+data
  return result
 return bytes(encode(groups))
def unified(old):
 result=dict(old)
 folder='Core/SKSE/Plugins/hdtSkinnedMeshConfigs/'
 for group in ('Lantern','NordicLantern'):
  tree=ET.fromstring(old[folder+'DWL_'+group+'.xml'])
  tree.extend(ET.fromstring(old[folder+'DWL_Held.xml']))
  # Keep rigid bodies before the constraints that reference them.
  tree[:]=sorted(tree,key=lambda e:e.tag!='bone')
  result[folder+'DWL_Both_'+group+'.xml']=ET.tostring(tree,encoding='utf-8',xml_declaration=True)
 count=0
 for path,b in old.items():
  if path.endswith('.esp'):result[path]=esp(b)
  if '/Held/' in path or not path.endswith(('_ON.nif','_ON_MaterialTest.nif')):continue
  family=path.split('/')[-2]
  family='Imperial' if family=='DWL' else family
  hand=old['Core/meshes/DWL/Held/'+family+'/Held_ON.nif']
  group='NordicLantern' if family=='Nordic' else 'Lantern'
  xml=folder[5:]+'DWL_Both_'+group+'.xml'
  result[path]=merge(b,hand,xml)
  count+=1
 assert count==21
 return result
