import bpy, math, os, random
from mathutils import Vector
from math import cos,sin,pi,tau
b=bpy
base=os.getcwd()
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
random.seed(116)
current=None
def coll(name):
 c=b.data.collections.new(name);s.collection.children.link(c);return c
def setcoll(o):
 for c in list(o.users_collection): c.objects.unlink(o)
 current.objects.link(o);return o
def srgb(a):return a/12.92 if a<.04045 else ((a+.055)/1.055)**2.4
def color(h):return tuple(srgb(int(h[i:i+2],16)/255) for i in (0,2,4))
def mat(name,lo,hi=None,m=0,r=.45,emit=0, bump=.065):
 a=b.data.materials.new(name);a.use_nodes=True; a.diffuse_color=(*color(lo),1)
 n=a.node_tree.nodes; k=a.node_tree.links; p=n.get('Principled BSDF')
 p.inputs['Base Color'].default_value=(*color(lo),1);p.inputs['Metallic'].default_value=m;p.inputs['Roughness'].default_value=r
 if emit:
  p.inputs['Emission Color'].default_value=(*color(lo),1);p.inputs['Emission Strength'].default_value=emit
 if hi:
  t=n.new('ShaderNodeTexNoise');t.inputs['Scale'].default_value=5;t.inputs['Detail'].default_value=4
  q=n.new('ShaderNodeValToRGB');q.color_ramp.elements[0].position=.20;q.color_ramp.elements[0].color=(*color(lo),1)
  q.color_ramp.elements[1].position=.80;q.color_ramp.elements[1].color=(*color(hi),1)
  k.new(t.outputs['Fac'],q.inputs[0]);k.new(q.outputs[0],p.inputs['Base Color'])
  d=n.new('ShaderNodeTexNoise');d.inputs['Scale'].default_value=55;d.inputs['Detail'].default_value=2
  g=n.new('ShaderNodeBump');g.inputs['Strength'].default_value=bump;g.inputs['Distance'].default_value=.022
  k.new(d.outputs['Fac'],g.inputs['Height']);k.new(g.outputs['Normal'],p.inputs['Normal'])
 return a
iron=mat('Obsidian-finished iron','252535','535061',.78)
ash=mat('Ox blood lacquer','43151d','8d3433',.43,.35)
copper=mat('Worn red copper','754534','ba7751',.73)
bronze=mat('Tarnished Dwemer brass','665036','b3935e',.8,.35)
polish=mat('Brass cut edges','af824a','e3bb76',.74,.28)
patina=mat('Deep bronze patina','193a38','3c7771',.5)
gold=mat('Elven electrum','a1864c','f7df9d',.72,.28)
ivory=mat('Ivory enamel','aaa693','e2e1c8',.2,.26)
ink=mat('Lapis enamel','142943','334f81',.35,.27)
jade=mat('Carved greenstone','23564a','56a184',.25,.32)
leaf=mat('Vein gold','627345','c1b577',.53)
wood=mat('Blackwood and resin','2d2319','60462d',.17,.54)
wrap=mat('Reed fiber','786843','b8a269',0,.65)
nickel=mat('Silver filigree','6e8689','c8d8d7',.72,.26)
fire=mat('Ember – orange','ff6b25',emit=2.8)
hot=mat('Flame – warm core','fff1b1',emit=4.3)
cool=mat('Aether – pale teal','5edccd',emit=2.2)
moon=mat('Moonlight – blue white','aacbff',emit=2.4)
amber=mat('Resin – yellow green','cce080',emit=1.5)
red=mat('Coal – red','da362a',emit=1.6)
def finish(o,name,material,bevel=0,smooth=True):
 setcoll(o);o.name=name;o.data.materials.append(material)
 if o.type=='MESH' and smooth:
  for p in o.data.polygons:p.use_smooth=True
 if bevel:
  a=o.modifiers.new('Forged edge','BEVEL');a.width=bevel;a.segments=2
  a=o.modifiers.new('Face normals','WEIGHTED_NORMAL');a.keep_sharp=True
 return o
def mesh(name,verts,faces,ma,bevel=0,smooth=True):
 d=b.data.meshes.new(name);d.from_pydata(verts,[],faces);d.update();o=b.data.objects.new(name,d);current.objects.link(o);o.data.materials.append(ma)
 if smooth:
  for p in d.polygons:p.use_smooth=True
 if bevel:
  a=o.modifiers.new('Rolled edge','BEVEL');a.width=bevel;a.segments=2
  a=o.modifiers.new('Face normals','WEIGHTED_NORMAL');a.keep_sharp=True
 return o
def lathe(name,rings,ma,n=48,angle=0,bevel=.014,smooth=True,cap=True):
 vs=[(r*cos(angle+j*tau/n),r*sin(angle+j*tau/n),z) for z,r in rings for j in range(n)]
 fs=[(i*n+j,i*n+(j+1)%n,(i+1)*n+(j+1)%n,(i+1)*n+j) for i in range(len(rings)-1) for j in range(n)]
 if cap:fs += [tuple(reversed(range(n))),tuple(range((len(rings)-1)*n,len(rings)*n))]
 return mesh(name,vs,fs,ma,bevel,smooth)
def box(name,p,dim,ma,ang=0, bevel=.035):
 b.ops.mesh.primitive_cube_add(size=1,location=p);o=b.context.object;o.dimensions=dim;b.ops.object.transform_apply(location=False,rotation=False,scale=True);o.rotation_euler.z=ang
 return finish(o,name,ma,bevel,False)
def orb(name,p,scale,ma,n=24):
 b.ops.mesh.primitive_uv_sphere_add(segments=n,ring_count=12,location=p);o=b.context.object;o.scale=scale
 return finish(o,name,ma)
def gem(name,p,w,h,d,ma,angle=0):
 vs=[(-w,0,0),(0,0,-h),(w,0,0),(0,0,h),(0,-d,0),(0,d,0)]
 o=mesh(name,vs,[(i,(i+1)%4,4) for i in range(4)]+[( (i+1)%4,i,5) for i in range(4)],ma,0,False)
 o.location=p;o.rotation_euler.z=angle;return o
def tube(name,pts,w,ma,closed=False):
 c=b.data.curves.new(name,'CURVE');c.dimensions='3D';c.resolution_u=10;c.bevel_depth=w;c.bevel_resolution=2;c.use_fill_caps=True
 if len(pts)<32 and len(pts)>2 and not closed:
  sp=c.splines.new('BEZIER');sp.bezier_points.add(len(pts)-1)
  for bp,q in zip(sp.bezier_points,pts):
   bp.co=q[:3];bp.radius=q[3] if len(q)>3 else 1;bp.handle_left_type=bp.handle_right_type='AUTO'
 else:
  sp=c.splines.new('POLY');sp.points.add(len(pts)-1)
  for bp,q in zip(sp.points,pts):bp.co=(*q[:3],1);bp.radius=q[3] if len(q)>3 else 1
 sp.use_cyclic_u=closed;o=b.data.objects.new(name,c);current.objects.link(o);c.materials.append(ma);return o
def ring(name,r,z,w,ma,vertical=False,sy=1,y=0,x=0,n=64):
 return tube(name,[(x+r*cos(t), y if vertical else y+r*sin(t)*sy,z+r*sin(t)*sy if vertical else z) for t in [i*tau/n for i in range(n)]],w,ma,True)
def rp(a,r,z):return (r*cos(a),r*sin(a),z)
def face(a,r,t,z):
 return (r*cos(a)-t*sin(a),r*sin(a)+t*cos(a),z)
def shackle(z,r,ma,w=.06):
 ring('Suspension loop',r,z,w,ma,True,1.21)
def wick(z,ma,shape='warm',w=1):
 lathe('Oil cup',[(z-.10,.16),(z-.04,.25),(z+.04,.26),(z+.06,.18)],ma,32)
 for i,(dx,dy,sc,mm,tw) in enumerate([(-.06,0,1.12,fire,.16),(.055,-.064,.77,hot,-.05),(.12,.055,.76,fire,-.11)]):
  if shape=='green':mm=amber if i!=1 else hot
  if shape=='red':mm=red if i!=1 else fire
  V=[]; F=[]; N=20; rr=[(.035,.085,0),(.09,.14,-.02),(.20,.16,0),(.35,.127,.04),(.48,.094,.04),(.62,.064,-.015),(.77,.035,-.06),(.91,.003,.04)]
  for j,(h,r,k) in enumerate(rr):
   for u in range(N):
    a=u*tau/N; rad=r*(1+.13*sin(3*a+j*.53))
    V.append((dx+(rad*cos(a)+k+tw*h*h)*w,dy+rad*sin(a)*.62*w,z+h*sc))
  for j in range(len(rr)-1):
   for u in range(N):F.append((j*N+u,j*N+(u+1)%N,(j+1)*N+(u+1)%N,(j+1)*N+u))
  F.extend([tuple(reversed(range(N))),tuple(range((len(rr)-1)*N,len(rr)*N))])
  mesh('Preview flame tongue %02d'%i,V,F,mm)
def setup(name):
 global current
 current=coll(name); groups.append(current); return current
groups=[]
# 01: deep red and black censer with sculpted swept fins.
setup('01 Dunmer | Ash Ember')
lathe('Ash foot',[(0,.33),(.07,.42),(.14,.43),(.20,.57),(.35,.66),(.53,.53),(.61,.37)],iron,8,pi/8,.028,False)
lathe('Ox-blood enamel reservoir',[(.16,.49),(.24,.61),(.38,.652),(.42,.62)],ash,8,pi/8,.02,False)
lathe('Cast iron crown',[(1.46,.56),(1.53,.67),(1.62,.67),(1.72,.55),(1.93,.31),(2.03,.33),(2.11,.22),(2.22,.18)],iron,8,pi/8,.023,False)
lathe('Crown red inlay',[(1.53,.674),(1.57,.682),(1.61,.674)],ash,8,pi/8,.008,False)
for j in range(6):
 a=j*tau/6
 tube('Swept ash cage rib',[rp(a,.53,.39),rp(a+.135,.665,.70),rp(a+.115,.53,1.21),rp(a,.52,1.57)],.065,iron)
 tube('Hammered rib trim',[rp(a,.59,.44),rp(a+.135,.722,.72),rp(a+.115,.59,1.19),rp(a,.58,1.55)],.019,copper)
 tube('Crown seam',[rp(a,.619,1.67),rp(a,.49,1.79),rp(a,.315,1.94),rp(a,.33,2.025)],.016,ash)
 for z in (.30,1.58):
  orb('Copper pin',rp(a,.621 if z<1 else .645,z),(.044,.044,.044),copper,12)
for j in range(3):
 a=-pi/2+j*tau/3
 gem('Coal-red forehead',rp(a,.53,1.76),.11,.11,.07,ash,a+pi/2)
shackle(2.43,.20,iron,.058)
wick(.57,ash,'red',1.25)
# 02: thin electrum ribs and knife-leaf crown.
setup('02 Altmer | Sunleaf')
lathe('Ivory enamel stem',[(0,.19),(.055,.345),(.13,.37),(.18,.301),(.30,.245),(.36,.311),(.40,.39),(.46,.28)],ivory,48,0,.017)
for z,r,w in [(.06,.343,.025),(.14,.35,.024),(.31,.258,.026),(.415,.335,.028),(1.78,.48,.038),(1.87,.405,.021),(2.14,.20,.023)]:
 ring('Electrum girdle',r,z,w,gold)
lathe('Crown spindle',[(1.77,.48),(1.82,.43),(1.99,.26),(2.13,.16),(2.21,.20),(2.30,.11)],ivory,48,0,.013)
def blade(name,a,seq,ma):
 vs=[]
 for r,z,w in seq:
  vs.extend([face(a,r,-w,z),face(a,r+.022,0,z),face(a,r,w,z),face(a,r-.025,0,z)])
 fs=[]
 for j in range(len(seq)-1):
  for i in range(4):fs.append((4*j+i,4*j+(i+1)%4,4*(j+1)+(i+1)%4,4*(j+1)+i))
 fs.extend([(3,2,1,0),tuple(range(4*(len(seq)-1),4*len(seq)))])
 return mesh(name,vs,fs,ma,.006,False)
for j in range(5):
 a=-pi/2+j*tau/5
 blade('Gold leaf structural rib',a,[(.32,.39,.044),(.50,.68,.055),(.60,1.12,.042),(.51,1.60,.062),(.43,1.85,.05),(.24,2.16,.038),(.19,2.30,.006)],gold)
 blade('Floating ivory leaf',a+.14,[(.30,.49,.006),(.43,.74,.115),(.49,1.00,.13),(.51,1.25,.073),(.46,1.46,.004)],ivory)
 tube('Engraved leaf spine',[rp(a+.14,.322,.50),rp(a+.14,.455,.79),rp(a+.14,.519,1.06),rp(a+.14,.532,1.25),rp(a+.14,.472,1.43)],.010,gold)
 gem('Small sunstone',rp(a,.405,1.96),.061,.10,.047,hot,a+pi/2)
shackle(2.48,.17,gold,.044)
wick(.49,gold,'warm',.87)
# 03: a closed mechanical base, square brass four-corner prism, slit vents.
setup('03 Dwemer | Aether Furnace')
lathe('Octagonal flywheel',[(0,.49),(.07,.65),(.16,.70),(.24,.70),(.31,.64),(.43,.53),(.49,.52)],bronze,8,pi/8,.028,False)
lathe('Ribbed cast collar',[(.29,.66),(.34,.67),(.39,.598)],polish,8,pi/8,.013,False)
lathe('Machined octagonal lid',[(1.49,.56),(1.57,.67),(1.66,.68),(1.77,.60),(1.83,.52),(1.91,.52),(1.96,.41),(2.02,.31),(2.11,.31)],bronze,8,pi/8,.022,False)
lathe('Gear rim cap',[(1.61,.683),(1.65,.686),(1.68,.652)],polish,8,pi/8,.012,False)
for j in range(4):
 a=j*tau/4+pi/4
 box('Load-bearing chamfer strut',rp(a,.59,1.02),(.175,.22,1.12),bronze,a,.028)
 box('Teal patinated insert',rp(a,.688,1.04),(.055,.115,.64),patina,a,.019)
 for z in (.51,.65,1.43,1.54):
  box('Reinforcement shoe',rp(a,.60,z),(.24,.27,.095),polish,a,.015)
 a-=pi/4
 for z in (.66,1.40):
  box('Inner horizontal louvers',rp(a,.505,z),(.078,.63,.084),iron,a,.017)
  box('Louver gilt face',rp(a,.557,z+.012),(.05,.59,.035),bronze,a,.009)
 for t in (-.22,-.11,0,.11,.22):
  q=face(a,.643,t,.225);box('Base rim vent',q,(.05,.055,.085),iron,a,.009)
 tube('Geometric cut line',[face(a,.59,t,z) for t,z in [(-.20,1.75),(-.13,1.79),(-.07,1.77),(0,1.82),(.07,1.77),(.13,1.79),(.20,1.75)]],.014,polish)
for j in range(12):
 a=j*tau/12;box('Top crown pin',rp(a,.367,1.99),(.12,.085,.07),polish,a,.012)
gem('Teal aether lens',(0,0,1.08),.285,.50,.26,cool)
lathe('Lens cradle',[(.48,.33),(.57,.32),(.65,.24)],polish,8,pi/8,.017,False)
tube('Squared hinged hanger',[(-.20,0,2.09),(-.21,0,2.38),(-.14,0,2.46),(.14,0,2.46),(.21,0,2.38),(.20,0,2.09)],.073,bronze)
# 04: a lapis celestial globe with silver lunar crescents.
setup('04 Khajiit | Twin-Moon Globe')
lathe('Lapis-blue foot',[(0,.27),(.06,.37),(.14,.40),(.22,.35),(.33,.40),(.40,.48),(.48,.54)],ink,56,0,.014)
lathe('Celestial dome',[(1.60,.54),(1.69,.58),(1.78,.56),(1.87,.49),(1.98,.35),(2.06,.23),(2.15,.17),(2.18,.13)],ink,56,0,.014)
for z,r,w in [(.07,.375,.029),(.32,.397,.035),(.47,.528,.039),(.56,.597,.037),(1.10,.76,.037),(1.60,.54,.04),(1.72,.576,.032),(2.07,.23,.021)]:
 ring('Lunar band',r,z,w,nickel)
for j in range(8):
 a=-pi/2+j*tau/8
 tube('Silver meridian arc',[rp(a,.52,.43),rp(a,.66,.67),rp(a,.759,.97),rp(a,.75,1.19),rp(a,.67,1.43),rp(a,.545,1.64)],.028,nickel)
 tube('Dome engraved line',[rp(a,.572,1.75),rp(a,.516,1.87),rp(a,.377,1.98),rp(a,.204,2.10)],.012,gold)
 a+=tau/16
 for z,r in [(1.82,.553),(.315,.39)]:
  gem('Star medallion',rp(a,r,z),.045,.066,.023,gold,a+pi/2)
 for z,r in [(.67,.657),(1.49,.611)]:
  orb('Lapis bead',rp(a,r,z),(.041,.041,.041),ink,12)
def crescent(a,r,t,z,rr,ma,spin):
 # A close strip of quads, front/back/edge; offset arcs meet at tapered horns.
 vv=[]
 for side in (-1,1):
  for j in range(29):
   u=j/28; v=-1.24+u*2.48
   x0=-rr*cos(v); y0=rr*sin(v)
   x1=x0+.64*rr*(sin(pi*u)**.76)
   for x,y in [(x0,y0),(x1,y0)]:
    vv.append(face(a,r+side*.021,t+x*cos(spin)-y*sin(spin),z+x*sin(spin)+y*cos(spin)))
 f=[]
 for i in range(28):
  k=2*i
  f.extend([(k,k+1,k+3,k+2),(k+58,k+60,k+61,k+59),(k,k+2,k+60,k+58),(k+1,k+59,k+61,k+3)])
 return mesh('Incised crescent',vv,f,ma,.006,False)
for j in range(4):
 a=-pi/2+j*tau/4+tau/16
 crescent(a,.715,.02,1.25,.255,nickel,-.38)
 crescent(a,.714,.03,.93,.185,gold,.5)
orb('Pale moon globe',(0,0,1.21),(.30,.30,.32),moon)
orb('Warmer second pearl',(0,-.11,.81),(.188,.17,.176),hot)
shackle(2.43,.196,nickel,.052)
tube('Blue leather belt link',[(-.06,.066,2.08),(-.075,.19,2.25),(.076,.205,2.25),(.065,.075,2.08)],.043,ink)
# 05: sinewy ribs, carved greenstone, and reed cord.
setup('05 Argonian | Hist Sap Pod')
lathe('Spalted root foot',[(0,.23),(.05,.32),(.16,.40),(.29,.47),(.39,.53),(.48,.53),(.55,.46)],wood,9,0,.026,False)
lathe('Greenstone nodal disc',[(.30,.46),(.34,.51),(.43,.56),(.47,.51)],jade,10,0,.025,False)
lathe('Greenstone crest',[(1.72,.43),(1.83,.53),(1.89,.51),(2.04,.36),(2.15,.25),(2.25,.19),(2.33,.15)],jade,9,0,.022,False)
for j in range(6):
 a=j*tau/6-.08
 seq=[(.43,.38,.028),(.56,.58,.10),(.61,.78,.10),(.63,1.08,.076),(.59,1.34,.07),(.51,1.57,.096),(.47,1.82,.088),(.32,2.06,.06),(.19,2.26,.016)]
 for k in range(2):
  tube('Steam-bent Hist twig',[(*rp(a+.18*sin(i*.55)+k*.095,r,z),.96+1.3*w) for i,(r,z,w) in enumerate(seq)],.051 if k==0 else .024,wood if k==0 else wrap)
 blade('Greenstone flanking scale',a+.16,[(.54,.59,.003),(.64,.73,.085),(.682,.90,.112),(.672,1.07,.11),(.651,1.22,.072),(.605,1.40,.006)],jade)
 tube('Leaf scale vein',[rp(a+.16,.643,.72),rp(a+.16,.708,.91),rp(a+.16,.70,1.09),rp(a+.16,.676,1.21),rp(a+.16,.61,1.39)],.011,leaf)
 gem('Amber sap inset',rp(a,.463,1.995),.077,.12,.049,amber,a+pi/2)
for z,r in [(.49,.515),(.52,.501),(1.72,.473),(1.75,.469),(1.78,.478),(2.19,.235),(2.23,.225)]:
 ring('Braided reed binding',r,z,.023,wrap,n=42)
for j in range(36):
 a=j*tau/36
 tube('Reed twist',[rp(a-.025,.527,.485),rp(a,.530,.505),rp(a+.026,.517,.522)],.009,wood)
shackle(2.47,.163,wood,.071)
for j in range(7):
 a=j*.08-.28
 tube('Bound hanger thread',[(.188*cos(t),a*.30,2.47+.212*sin(t)) for t in [1.08+i*.048 for i in range(20)]],.013,wrap)
wick(.54,jade,'green',1.10)

# Convert curves and bake bevels for transport; preserve separate named pieces in .blend.
for c in groups:
 for o in list(c.objects):
  b.context.view_layer.objects.active=o;o.select_set(True)
  if o.type=='CURVE':b.ops.object.convert(target='MESH')
  for mod in list(o.modifiers):
   b.ops.object.modifier_apply(modifier=mod.name)
  o.select_set(False)
# Export origin-centred, mantaining separate pieces/materials. Bottom initially z=0; ring/pivot z~2.5.
for i,c in enumerate(groups):
 b.ops.object.select_all(action='DESELECT')
 for o in c.objects:o.select_set(True)
 path=f'{base}/exports/{i+1:02d}_{["Dunmer_Ash_Ember","Altmer_Sunleaf","Dwemer_Aether_Furnace","Khajiit_Twin_Moon_Globe","Argonian_Hist_Sap_Pod"][i]}.glb'
 b.ops.export_scene.gltf(filepath=path,export_format='GLB',use_selection=True,export_apply=True,export_cameras=False,export_lights=False)
 print('MODEL',c.name,len(c.objects),sum(len(o.data.polygons) for o in c.objects),flush=True)
b.ops.object.select_all(action='DESELECT')
current=coll('STUDIO | non-exporting')
def point(x,y,z,power,col,radius):
 d=b.data.lights.new('Internal illumination','POINT');d.energy=power;d.color=col;d.shadow_soft_size=radius
 o=b.data.objects.new(d.name,d);current.objects.link(o);o.location=(x,y,z);return o
def area(name,loc,to,power,col,sz):
 d=b.data.lights.new(name,'AREA');d.energy=power;d.color=col;d.shape='DISK';d.size=sz
 o=b.data.objects.new(name,d);current.objects.link(o);o.location=loc;o.rotation_euler=(Vector(to)-o.location).to_track_quat('-Z','Y').to_euler()
def camera(name,loc,to,scale):
 d=b.data.cameras.new(name);d.type='ORTHO';d.ortho_scale=scale;d.lens=50
 o=b.data.objects.new(name,d);current.objects.link(o);o.location=loc;o.rotation_euler=(Vector(to)-o.location).to_track_quat('-Z','Y').to_euler();return o
slate=mat('Studio charcoal slate','111920','27313d',0,.69)
ped=mat('Plinth charcoal','212833','343b42',.24,.51)
line=mat('Plinth rim brass','5d5038','937b51',.77,.38)
box('Stage', (0,0,-.38),(200,200,.22),slate,bevel=0)
for i,c in enumerate(groups):
 x=(i-2)*2.42;turn=[-.33,-.36,-.35,-.19,-.31][i]
 root=b.data.objects.new(c.name+' | root',None);c.objects.link(root)
 root.empty_display_size=.28;root['Design stage']='Static concept; no Skyrim NIF / HDT rig'
 for o in list(c.objects):
  if o!=root:o.parent=root
 root.location.x=x;root.rotation_euler.z=turn
 y=point(x,-.04,1.05, [20,18,16,16,14][i],[(1,.2,.08),(1,.43,.13),(.13,.81,1),(.45,.61,1),(.53,1,.22)][i],.23)
 # Plinth as movable single group after modelling measurements.
 o=lathe('Studio plinth', [(-.275,.879),(-.24,.91),(-.06,.91),(-.015,.868),(0,.84)],ped,64,0,.013);o.location.x=x
 o=ring('Plinth metal trim',.907,-.187,.009,line);o.location.x=x
area('Large warm key',(-3,-5,7),(0,0,1),800,(1,.84,.66),7)
area('Clear fill',(5,-3,4.5),(1,0,1),520,(.72,.82,1),6)
area('Copper rim',(1,4,6),(0,0,1),950,(1,.71,.48),7)
area('Cool edge',(-6,2,4),(-3,0,1),500,(.53,.73,1),4)
s.world=b.data.worlds.new('Slate ambient');s.world.use_nodes=True;s.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.14,.20,.28,1);s.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.32
s.camera=camera('Lineup | three quarter',(0,-14,5.35),(0,0,1.16),12.30)
s.render.engine='CYCLES';s.cycles.samples=24;s.cycles.use_denoising=True
s.render.resolution_x=2400;s.render.resolution_y=900;s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG'
s.view_settings.view_transform='AgX'
s.use_nodes=True
nodes=s.node_tree.nodes;links=s.node_tree.links;nodes.clear()
rl=nodes.new('CompositorNodeRLayers'); gl=nodes.new('CompositorNodeGlare');gl.glare_type='FOG_GLOW';gl.quality='HIGH';gl.threshold=1.85;gl.size=7
cp=nodes.new('CompositorNodeComposite');links.new(rl.outputs['Image'],gl.inputs[0]);links.new(gl.outputs[0],cp.inputs[0])
for ar in b.context.screen.areas:
 if ar.type=='VIEW_3D':ar.spaces.active.region_3d.view_perspective='CAMERA'
b.ops.wm.save_as_mainfile(filepath=f'{base}/exports/DWL_Lantern_Foundry.blend',compress=True)
s.render.filepath=f'{base}/lineup.png';b.ops.render.render(write_still=True)
