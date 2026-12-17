from geometry import *
import xml.etree.ElementTree as ET
center=np.array([4.,.10,2.])
DOWN=-2.50
def axle():
 # Palm bar at the actual DLL grip point. The hinge below the fingers is the SMP origin.
 half=[(0,.305),(1.92,.305),(2.02,.35),(2.12,.39),(2.22,.39),(2.3,.316),(2.38,.316),(2.41,.4),(2.52,.4),(2.62,.29),(2.62,0)]
 palm=lathe(np.array([4.,3.40,2.]),[1,0,0],[(-h,r) for h,r in half[:0:-1]]+half,24)
 side=[(0,.23),(.615,.23),(.69,.31),(.83,.31),(.91,.28),(1.25,.28),(1.32,.34),(1.43,.34),(1.5,.24),(1.5,0)]
 stud=lathe(center,[1,0,0],[(-h,r) for h,r in side[:0:-1]]+side,24)
 arms=[]
 for sign in [1,-1]:
  path=np.vstack([bez([[1.11,.10,0],[1.11,1.05,0],[1.7,1.72,0],[1.7,3.4,0]],30),[1.7,3.4,0]])*[sign,1,1]+[4,0,2]
  arms.extend([tube(path,.20,[0,0,1],False,14),lathe(np.array([4+sign*1.7,3.4,2]),[1,0,0],[(-.23,0),(-.23,.32),(-.17,.38),(.17,.38),(.23,.32),(.23,0)],18)])
 return join(palm,stud,*arms)
def hinge_eye():
 # One forged eye on the roof surrounds the handle cross-pin. No loose links.
 eye=link(.71,-.51,.61,.19,True)
 foot=lathe(np.array([4.,-1.28,2.]),[0,1,0],[(-.6,0),(-.6,.56),(-.09,.82),(.12,.82),(.22,.72),(.25,.56),(.39,.56),(.50,.39),(.72,.32),(.82,.27),(.82,0)],32)
 return join(eye,foot)
def pendulum(n):
 # Put both reference bones at the same physical pivot. Their local axes
 # match the grip axes, so hand-space Y is vertical in every render path.
 for j,t in enumerate(n.t):
  if t=='NiNode' and n.name(j) in ('DWL_Held_SMP_Anchor','DWL_Held_SMP_Swing'):
   b=n.b[j];o=16+4*get(b,4)
   v(b,o)[:]=center;v(b,o+12,9)[:]=np.eye(3).ravel()
 for m in meshes(n):
  if m.skin:
   v(m.d,57,9)[:]=np.eye(3).ravel();v(m.d,93)[:]=-center
  if m.name.endswith(('ForgedGrip','Keyring','HingedEye')):
   g=axle() if m.name.endswith('ForgedGrip') else hinge_eye()
   assert m.skin
   replace(m,g)
  elif m.skin:
   m.pos[:,1]-=DOWN;m.bound[1]-=DOWN
   m.bs[:3]=m.bound[:3]-center
  else:
   raise ValueError("Unexpected unskinned held geometry")
def clasp():
 # A rounded solid strap, narrow at the crown with a wider return behind the belt.
 path=np.vstack([bez([[0,0,.32],[0,0,1.06],[.39,0,1.42],[1.49,0,1.64]],18),
                 bez([[1.49,0,1.64],[3.1,0,1.962],[5.07,0,2.05],[6.47,0,2.05]],22),
                 bez([[6.47,0,2.05],[7.66,0,2.05],[8.08,0,1.80],[8.08,0,1.28]],17),
                 bez([[8.08,0,1.28],[8.08,0,.89],[7.88,0,.55],[7.35,0,.34]],14),
                 [[7.35,0,.34]]])
 # rounded rectangle cross section
 t=unit(np.gradient(path,axis=0));u=np.array([0,1,0]);w=np.cross(t,u)
 off=[];norm=[]
 for sx,sy,start in [(1,1,0),(-1,1,90),(-1,-1,180),(1,-1,270)]:
  for angle in np.deg2rad(np.linspace(start,start+90,5)):
   xy=np.array([np.cos(angle),np.sin(angle)])
   off.append([sx*.53,sy*.105]+.109*xy);norm.append(xy)
 off=np.array(off);norm=np.array(norm);q=len(off);rows=len(path)
 wide=1+.32*np.clip((path[:,0]-1.)/4,0,1)
 pts=path[:,None,:]+np.outer(wide,off[:,0])[:,:,None]*u+w[:,None,:]*off[None,:,1,None]
 ns=norm[None,:,0,None]*u+w[:,None,:]*norm[None,:,1,None]
 i=np.arange((rows-1)*q);k=i//q*q+(i+1)%q
 f=np.vstack([np.stack((i,k,k+q),1),np.stack((i,k+q,i+q),1)])
 uv=np.stack([np.repeat(np.linspace(.15,.23,rows),q),np.tile(np.linspace(.19,.23,q),rows)],1)
 pieces=[geo(pts.reshape(-1,3),ns.reshape(-1,3),np.repeat(t,q,axis=0),uv,f)]
 for idx,d in [(0,-1),(-1,1)]:
  i=np.arange(q);k=(i+1)%q
  ff=np.stack((np.repeat(q,q),i,k),1)
  if d<0:ff=ff[:,::-1]
  pieces.append(geo(np.vstack([pts[idx],path[idx]]),np.tile(d*t[idx],(q+1,1)),np.tile(u,(q+1,1)),np.vstack([off,[0.,0.]])*.024+.20,ff))
 return join(*pieces)
def belt(n):
 ms=meshes(n);eye,clip=ms[-2:];roof,O,M=roofinfo(ms)
 shoe=lathe(np.zeros(3),[0,0,1],[(-.64,0),(-.64,.78),(.04,1.04),(.19,1.04),(.29,.93),(.31,.82),(.59,.82),(.71,.74),(.71,0)])
 bolt=lathe(np.array([.17,0,1.025]),[0,1,0],[(-.83,0),(-.83,.14),(-.75,.215),(-.65,.215),(-.62,.10),(.62,.10),(.65,.215),(.75,.215),(.83,.14),(.83,0)],20)
 pin=lathe(np.zeros(3),[0,0,1],[(-.27,0),(-.27,.29),(.32,.29),(.32,0)],12)
 replace(roof,join(raw(roof),move(join(shoe,clasp()),M,O)))
 replace(eye,move(bolt,M,O));replace(clip,move(pin,M,O))
def xml(core,packroot):
 path=Path('SKSE/Plugins/hdtSkinnedMeshConfigs/DWL_Held.xml')
 doc=ET.parse(core/path)
 pend=doc.findall('bone')[1];constraint=doc.find('generic-constraint')
 def xyz(node,x,y,z):node.attrib.update(x=str(x),y=str(y),z=str(z))
 xyz(pend.find('inertia'),2.1,.95,2.1)
 xyz(pend.find('centerOfMassTransform/origin'),0,-10.7,0)
 xyz(pend.find('shape/halfExtend'),3.5,6.8,3.5)
 pend.find('angularDamping').text='0.69'
 pend.find('linearDamping').text='0.43'
 for side,sign in [('Lower',-1),('Upper',1)]:xyz(constraint.find('angular'+side+'Limit'),.22*sign,.055*sign,.24*sign)
 dest=packroot/path;dest.parent.mkdir(parents=True,exist_ok=True)
 ET.indent(doc,space='  ');doc.write(dest,encoding='utf-8',xml_declaration=True)
def native(n):
 # Retain all original geometry, skin, material, texture and controller indices.
 # Block 4 becomes the passive skinned pivot. Its identical rest transform
 # is used by the independent solver node referenced by DWL_Held.xml.
 k=len(n.b);g=next(i for i,t in enumerate(n.t) if t=='NiNode' and n.name(i)=='DWL_Held_Grip')
 assert n.t[4]=='NiNode' and n.name(4)=='DWL_Held_SMP_Swing'
 assert n.name(3)=='DWL_Held_SMP_Anchor' and n.b[3][4:]==n.b[4][4:]
 parent=n.b[g]
 assert get(parent,72,'4i')==(2,3,4,0)
 parent[72:]=s.pack('<5i',3,3,k,4,0)
 n.b.append(bytearray(n.b[4]))
 put(n.b[4],0,'i',len(n.strings)-1)
 h=n.header;bp=h.index(10)+10;assert get(h,bp)==k
 put(h,bp,'I',k+1)
 type_id=get(h,n.sizepos-2*k+8,'H')
 assert 'SHIELD' in n.strings and 'Prn' in n.strings
 strings=[b'NPC L Hand [LHnd]' if v=='SHIELD' else v.encode() for v in n.strings[:-1]]+[b'DWL_Held_DisplayPivot']
 n.header=h[:n.sizepos]+s.pack('<H',type_id)
 n.sizepos+=2;n.t.append('NiNode')
 n.header+=bytearray(4*len(n.b))+s.pack('<II',len(strings),max(map(len,strings)))
 n.header+=b''.join(s.pack('<I',len(x))+x for x in strings)+bytes(4)
def build(core,packroot):
 root=core/'meshes/DWL'
 target=packroot/'meshes/DWL' 
 for p in sorted(root.rglob('*.nif')):
  if 'World_' in p.name or p.name.startswith('Display_'):continue
  n=Nif(p)
  if 'Held' in p.parts:pendulum(n)
  else:belt(n)
  bounds(n,center if 'Held' in p.parts else None)
  if 'Held' in p.parts:native(n)
  n.save(target/p.relative_to(root))
 xml(core,packroot)
