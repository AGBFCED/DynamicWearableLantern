#!/usr/bin/env python3
"""New four-panel square Nord lantern, authored without any donor vertex/index data.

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
def contour(w,z):
 # Four broad planar faces, with only a small forged bevel at each corner.
 b=w*.88
 return [np.array((x,y,z),dtype=float) for x,y in [(w,b),(b,w),(-b,w),(-w,b),(-w,-b),(-b,-w),(b,-w),(w,-b)]]
def band(profile,key,decor=()):
 for k in range(len(profile)-1):
  z,w=profile[k];h,q=profile[k+1]
  A=contour(w,z);B=contour(q,h)
  for j in range(8):
   b=(j+1)%8
   if k in decor:
    end=.21 if j%2==0 else .83
    uv=[(.913,.12),(.913,end),(.982,end),(.982,.12)]
   else:
    uv=BLANK if (k+j)%2 else uvrect(.088,.156,.262,.318)
   poly(key,[A[j],A[b],B[b],B[j]],uv)
 for k,up in ((0,False),(-1,True)):
  z,w=profile[k];A=contour(w,z);mid=np.array((0.,0.,z))
  for i in range(8):
   j=(i+1)%8;triangle(key,mid,A[i if up else j],A[j if up else i])
def bar(a,p0,p1,width,depth,key,braid=False):
 # Rectangular instead of cylindrical bars keep the forged window angular.
 up=norm(p1-p0);out=np.array((cos(a),sin(a),0.));across=norm(np.cross(up,out))
 if float(np.linalg.norm(across))<.001:return
 out=norm(np.cross(across,up))
 wd=across*width*.5;dd=out*depth*.5
 A=[p0+dd-wd,p0+dd+wd,p0-dd+wd,p0-dd-wd]
 B=[p1+dd-wd,p1+dd+wd,p1-dd+wd,p1-dd-wd]
 uv=uvrect(.913,.12,.981,.82)
 for j in range(4):poly(key,[A[j],A[(j+1)%4],B[(j+1)%4],B[j]],uv if braid and j==0 else BLANK)
 poly(key,[A[3],A[2],A[1],A[0]]);poly(key,B)
# Square foot and window sill; narrow chamfers emphasize four straight corners.
band([(0,.472),(.04,.538),(.119,.581),(.19,.581),(.23,.557),(.33,.524),(.405,.575),(.481,.575)],'NordIron',(2,))
# Flat broad eaves, an understated four-pitch roof and a square hinge boss.
band([(1.585,.552),(1.637,.601),(1.727,.601),(1.767,.579),(1.82,.493),(1.927,.375),
      (2.054,.239),(2.139,.223),(2.187,.17),(2.22,.17)],'NordRoof',(1,))
# Straight main uprights near the corners.
for j in range(4):
 a=(j+.5)*pi/2
 p0=xyz(a,.716,.405);p1=xyz(a,.704,1.69)
 bar(a,p0,p1,.124,.117,'NordIron')
 for z in (.505,1.56):
  bar(a,xyz(a,.711,z),xyz(a,.704,z+.093),.171,.141,'NordRoof')
# Four open windows. One diamond grille per face restores the strong
# geometric read, flanked by small open chevrons (not the legacy mesh).
for j in range(4):
 a=j*pi/2
 def at(t,z,r=.551):return face(a,r,t,z)
 jewel=[(0,1.475),(.34,1.034),(0,.605),(-.34,1.034)]
 for i,A in enumerate(jewel):
  B=jewel[(i+1)%len(jewel)]
  bar(a,at(*A),at(*B),.067,.064,'NordBraid',True)
 bar(a,at(0,1.445),at(0,1.633),.062,.061,'NordIron')
 bar(a,at(0,.458),at(0,.635),.066,.064,'NordIron')
 for side in (-1,1):
  bar(a,at(side*.352,1.034),at(side*.493,1.034),.067,.062,'NordIron')
  bar(a,at(side*.44,.53),at(side*.37,.63),.051,.051,'NordRoof')
# Forged wick holder in the base, split from the optical flame.
band([(.481,.128),(.515,.207),(.563,.207),(.595,.157)],'NordIron')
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
assert np.all(np.isfinite(p)) and 2.21<p[:,2].max()<2.23 and np.max(np.linalg.norm(p[:,:2],axis=1))<.83
print('Nord original mesh:',sum(len(t) for _,t in M.values()),'triangles; bounds',p.min(0),p.max(0))
