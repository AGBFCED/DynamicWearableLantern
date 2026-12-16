import bpy, os, re, math, collections, json
from mathutils import Vector
from pathlib import Path
p=Path(os.getcwd()); (p/'art').mkdir(exist_ok=True)
b=bpy
b.ops.wm.open_mainfile(filepath=str((p/'../../dwl-lantern-foundry/exports/DWL_Lantern_Foundry.blend').resolve()))
profiles={}
names=('Dunmer','Altmer','Dwemer','Khajiit','Argonian')
core={'Dwemer':{'Teal aether lens'},'Khajiit':{'Pale moon globe','Warmer second pearl'}}
coords={}
for idx,key in enumerate(names,1):
 c=next(c for c in b.data.collections if c.name.startswith(f'{idx:02d} '))
 objects=[o for o in c.objects if o.type=='MESH']
 groups={}
 for o in objects:
  nm=o.name.partition('.')[0]
  if nm in {'Suspension loop','Squared hinged hanger','Blue leather belt link','Bound hanger thread'}:continue
  orig=o.data.materials[0]
  em=nm in core.get(key,set())
  if nm.startswith('Preview flame tongue'):continue
  code='CORE' if em else re.sub('[^A-Za-z0-9]','',orig.name)
  if not em:
   n=orig.node_tree.nodes; pbr=n.get('Principled BSDF'); ramp=next((x.color_ramp for x in n if x.type=='VALTORGB'),None)
   span=[list(e.color[:3]) for e in ramp.elements] if ramp else [list(pbr.inputs['Base Color'].default_value[:3])]*2
   profiles[code]={'color':span,'metal':pbr.inputs['Metallic'].default_value,'rough':pbr.inputs['Roughness'].default_value}
  # Collapse pre-tessellated sculptural curves at wearable scale, not the gem facets.
  # Weighted by draw importance: keep decorative paths and remove longitudinal oversampling.
  tris=sum(max(1,len(polygon.vertices)-2) for polygon in o.data.polygons)
  if tris>96:
   mod=o.modifiers.new('In-game detail reduction','DECIMATE')
   ratio=.19 if tris>1200 else .28 if tris>360 else .56
   if em or any(k in nm.lower() for k in ('loop','hanger','globe','crescent','spindle','reservoir','cradle')): ratio=max(ratio,.30)
   mod.ratio=max(ratio,72/tris)
  dep=b.context.evaluated_depsgraph_get();ev=o.evaluated_get(dep); msh=ev.to_mesh()
  msh.calc_loop_triangles()
  out=groups.setdefault(code,[[],[],{}]); verts,tris,lut=out
  mat=o.matrix_basis; norm=mat.to_3x3().inverted().transposed()
  for tri in msh.loop_triangles:
   pos=[mat@msh.vertices[v].co for v in tri.vertices]
   n=(pos[1]-pos[0]).cross(pos[2]-pos[0])
   if n.length_squared<1e-15:continue
   ax=max(range(3),key=lambda i:abs(n[i])); uvaxes=((1,2),(0,2),(0,1))[ax]
   now=[]
   for loop,point in zip(tri.loops,pos):
    v=(norm@msh.corner_normals[loop].vector).normalized()
    xy=(point[uvaxes[0]]*.66+.52, point[uvaxes[1]]*.66+.36)
    f=tuple(round(a,6) for a in (*point,*v,*xy))
    if f not in lut: lut[f]=len(verts);verts.append(f)
    now.append(lut[f])
   if len(set(now))==3: tris.append(now)
  ev.to_mesh_clear()
 with (p/'art'/f'{key}.dwlgeo').open('w') as f:
  print(len(groups),file=f)
  for code,(v,t,_) in sorted(groups.items()):
   assert len(v)<60000 and t and v,(key,code,len(v),len(t))
   profile=profiles.get(code,{'metal':0,'rough':.28})
   print(code,len(v),len(t),profile['metal'],profile['rough'],file=f)
   for a in v: print(*a,file=f)
   for a in t: print(*a,file=f)
 coords[key]={k:(len(v),len(t)) for k,(v,t,_) in sorted(groups.items())}
(p/'art/materials.json').write_text(json.dumps(profiles,indent=2))
print(json.dumps(coords,indent=2))
