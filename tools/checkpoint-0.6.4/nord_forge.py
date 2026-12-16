#!/usr/bin/env python3
"""New 8-facet Nord lantern, authored without any donor vertex/index data.

Texture coordinates are hand-laid against the existing Lantern1 atlas:
weathered iron patch at upper left and woven strip near the right edge.
The atlas and tangent-space normal are not resampled or changed.
"""
from collections import defaultdict
from math import sin,cos,pi,atan2,hypot,sqrt
from pathlib import Path
import numpy as np
M=defaultdict(lambda:[[],[]])
N=8; tau=2*pi
angles=[(j+.5)*tau/N for j in range(N)]
def xyz(a,r,z):return np.array((cos(a)*r,sin(a)*r,z))
def face(a,r,t,z):return xyz(a,r,z)+np.array((-sin(a)*t,cos(a)*t,0))
def norm(v):
 return v/np.linalg.norm(v)
def uvrect(u0,v0,u1,v1):return [(u0,v0),(u1,v0),(u1,v1),(u0,v1)]
BLANK=uvrect(.068,.053,.232,.202)
DARK=uvrect(.295,.432,.348,.537)
HIGHLIGHT=uvrect(.31,.507,.365,.604)
BRAID=uvrect(.913,.12,.982,.61)
def poly(key,v,uv=BLANK,nn=None):
 assert len(v)==len(uv)==4
 n=np.cross(v[1]-v[0],v[2]-v[0])
 if np.linalg.norm(n)<1e-10:return
 n=norm(n)
 if nn is None:nn=[n]*4
 a,b=M[key];o=len(a)
 for p,q,(u,w) in zip(v,nn,uv):a.append((*p,*q,u,w))
 b.extend([(o,o+1,o+2),(o,o+2,o+3)])
def triangle(key,p,q,r,uv=((.10,.12),(.23,.12),(.16,.22))):
 n=norm(np.cross(q-p,r-p))
 a,b=M[key];o=len(a)
 for x,(u,v) in zip([p,q,r],uv):a.append((*x,*n,u,v))
 b.append((o,o+1,o+2))
def band(profile,key,decor=()):
 for j,a in enumerate(angles):
  b=angles[(j+1)%N]
  for k in range(len(profile)-1):
   z,r=profile[k];h,q=profile[k+1]
   p=[xyz(a,r,z),xyz(b,r,z),xyz(b,q,h),xyz(a,q,h)]
   if k in decor:
    uv=[(.91,.14),(.91,.66),(.983,.66),(.983,.14)]
   else:
    # Alternate the weathered metal patches per facet, never sample the
    # old mesh's square border or emblem as incidental grime.
    uv=BLANK if (k+j)%2 else uvrect(.07,.155,.244,.315)
   poly(key,p,uv)
 for k,d in [(0,-1),(-1,1)]:
  z,r=profile[k]
  for j,a in enumerate(angles):
   b=angles[(j+1)%N]
   p=np.array([0.,0.,z]);q,w=xyz(a,r,z),xyz(b,r,z)
   triangle(key,p,q if d>0 else w,w if d>0 else q)
def sweep(key,path,r,width,pattern=False):
 ring=[]; normals=[]; S=8
 for i,p in enumerate(path):
  tangent=norm(path[min(i+1,len(path)-1)]-path[max(i-1,0)])
  ref=np.array((0.,0.,1.))
  if abs(tangent@ref)>.94:ref=np.array((1.,0.,0.))
  t=norm(np.cross(tangent,ref)); bx=norm(np.cross(tangent,t))
  seg=[];ns=[]
  for j in range(S):
   a=j*tau/S; n=t*cos(a)+bx*sin(a)
   seg.append(p+t*r*cos(a)+bx*width*sin(a));ns.append(n)
  ring.append(seg);normals.append(ns)
 for i in range(len(path)-1):
  t=i/(len(path)-1);u=(i+1)/(len(path)-1)
  for j in range(S):
   k=(j+1)%S
   if pattern:
    d=.912+(j/S)*.064;e=.912+(k/S)*.064
    uv=[(d,.17+.64*t),(e,.17+.64*t),(e,.17+.64*u),(d,.17+.64*u)]
   else:uv=BLANK
   poly(key,[ring[i][j],ring[i][k],ring[i+1][k],ring[i+1][j]],uv,
        [normals[i][j],normals[i][k],normals[i+1][k],normals[i+1][j]])
 for i in (0,len(path)-1):
  for j in range(S):
   k=(j+1)%S
   triangle(key,path[i],ring[i][k] if i==0 else ring[i][j],ring[i][j] if i==0 else ring[i][k])
# Eight-sided bog-iron body, splayed foot and stout stave roof.
band([(0,.35),(.05,.52),(.14,.63),(.235,.63),(.28,.57),(.40,.54),(.48,.64),(.53,.63)],'NordIron',(2,))
band([(1.47,.61),(1.52,.666),(1.615,.666),(1.67,.60),(1.74,.49),(1.94,.335),(2.035,.215),(2.12,.20),(2.22,.152)],'NordRoof',(1,))
# Lower and upper lip levels retain a cut edge around the eight-sided cage.
band([(.463,.59),(.50,.66),(.539,.66),(.565,.606)],'NordIron')
band([(1.445,.58),(1.484,.64),(1.508,.647),(1.523,.62)],'NordRoof')
# Tapered support ribs and a subtle curved engraved accent on each roof stave.
for j,a in enumerate(angles):
 p=[xyz(a,.587,.49),xyz(a,.63,.71),xyz(a,.624,1.12),xyz(a,.566,1.51)]
 sweep('NordIron',p,.048,.057)
 if j%2==0:
  p=[xyz(a,.61,1.639),xyz(a,.513,1.723),xyz(a,.383,1.875),xyz(a,.294,1.972),xyz(a,.191,2.098)]
  sweep('NordBraid',p,.023,.032,True)
# Distinct broad faces: a diamond fastener low on the skirt, and a pair
# of curved horns high in four windows, leaving their central view open.
for k,a in enumerate((0,pi/2,pi,3*pi/2)):
 z=.323;r=.579
 p,q,t,w=[face(a,r,u,h) for u,h in [(-.154,z),(0,z-.096),(.154,z),(0,z+.096)]]
 cap=face(a,r+.034,0,z)
 for j,(u,u2) in enumerate(zip([p,q,t,w],[q,t,w,p])):
  triangle('NordBraid',cap,u,u2,((.951,.61),(.918,.42),(.98,.44)))
 for side in (-1,1):
  path=[face(a,r,u*side,h) for r,u,h in [(.59,.268,1.51),(.592,.222,1.31),(.606,.184,1.16),(.618,.268,.995)]]
  sweep('NordBraid',path,.028,.035,True)
# Small visible forged oil tap and wick cup inside, not a decorative fire mesh.
band([(.49,.13),(.52,.22),(.56,.226),(.60,.179)],'NordIron')
cols={'NordIron':(.79,.47),'NordRoof':(.69,.43),'NordBraid':(.84,.38)}
out=Path('art/Nord.dwlgeo');out.parent.mkdir(exist_ok=True)
with out.open('w') as f:
 print(len(M),file=f)
 for key,(vs,ts) in sorted(M.items()):
  mr=cols[key]
  print(key,len(vs),len(ts),*mr,file=f)
  for v in vs:print(*(round(float(x),7) for x in v),file=f)
  for t in ts:print(*t,file=f)
p=np.array([a[:3] for v,_ in M.values() for a in v])
assert np.all(np.isfinite(p)) and 2.21<p[:,2].max()<2.23 and np.max(np.linalg.norm(p[:,:2],axis=1))<.76
print('Nord original mesh:',sum(len(t) for _,t in M.values()),'triangles; bounds',p.min(0),p.max(0))
