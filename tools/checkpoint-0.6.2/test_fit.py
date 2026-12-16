from pathlib import Path
from math import sin,cos,pi
import numpy as np
from itertools import product
import re
src=Path('../d610-model/base/SKSE/Plugins/hdtSkinnedMeshConfigs/DWL_Lantern.xml').read_text()
from xml.etree import ElementTree as E
lim=E.fromstring(src).find('generic-constraint/angularUpperLimit').attrib
ax={k:float(v) for k,v in lim.items()}
h=Path('hardware.hpp').read_text()
rad={k:float(re.search(rf'\b{k}=([0-9.]+)f',h).group(1)) for k in ['AxleR','BoreR','EyeR','EyeHalf','EarInner']}
v=rad
pivots=np.linspace(0,2*pi,73)
angles=list(product(*[np.linspace(-ax[k],ax[k],5) for k in 'xyz']))
def rz(t):return np.array([[cos(t),-sin(t),0],[sin(t),cos(t),0],[0,0,1]])
def rx(t):return np.array([[1,0,0],[0,cos(t),-sin(t)],[0,sin(t),cos(t)]])
def ry(t):return np.array([[cos(t),0,sin(t)],[0,1,0],[-sin(t),0,cos(t)]])
bore=0; side=0
for yaw in pivots:
 z=rz(yaw); pin=z[:,0]
 for x,y,r in angles:
  o=rz(r)@ry(y)@rx(x)@pin
  c=np.clip(pin@o,-1,1)
  si=np.sqrt(max(0,1-c*c))
  # Conservative circular-section bounds at either end of the moving eye.
  bore=max(bore,v['AxleR']/c+v['EyeHalf']*si/c)
  side=max(side,v['EyeHalf']*c+v['EyeR']*si)
print('Finite sweep',len(angles)*len(pivots),'articulation poses')
print('Worst required pin clearance radius',round(bore,4),'of',v['BoreR'])
print('Worst outer sleeve reach along axle',round(side,4),'of ear clearance',v['EarInner'])
assert bore<v['BoreR'] and side<v['EarInner']
scale=7.65
for fn,anchor_z in zip(('Dunmer','Altmer','Dwemer','Khajiit','Argonian'),(2.22,2.30,2.11,2.18,2.33)):
 f=iter((Path('art')/(fn+'.dwlgeo')).open())
 top=-1; seat_min=100
 for _ in range(int(next(f))):
  m,n,t,*_=next(f).split()
  pp=np.array([[float(x) for x in next(f).split()[:3]] for j in range(int(n))])
  for j in range(int(t)):next(f)
  if m=='CORE':continue
  top=max(top, pp[:,2].max())
  stamped=pp[(pp[:,2]>(anchor_z-.32/scale))&(pp[:,2]<(anchor_z+.20/scale))]
  if len(stamped):seat_min=min(seat_min,np.min(np.linalg.norm(stamped[:,:2],axis=1))*scale)
 assert abs(top-anchor_z)*scale<.20,(fn,top,anchor_z)
 print(fn,'roof apex delta',round((top-anchor_z)*scale,4),'contact begins',round((anchor_z-top)*scale-.30,4),'units below roof')
