from pathlib import Path
from math import sin,cos,pi
import numpy as np
from itertools import product
import re
from xml.etree import ElementTree as ET
h=Path('keyring.hpp').read_text()
v={k:float(re.search(rf'\b{k}=(-?[0-9.]+)f',h).group(1)) for k in ('RingR','EyeR','RingZ','EyeZ','RingWire','EyeWire')}
def rz(t):return np.array([[cos(t),-sin(t),0],[sin(t),cos(t),0],[0,0,1]])
def rx(t):return np.array([[1,0,0],[0,cos(t),-sin(t)],[0,sin(t),cos(t)]])
def ry(t):return np.array([[cos(t),0,sin(t)],[0,1,0],[-sin(t),0,cos(t)]])
t=np.linspace(.007,2*pi+.007,181)
fixed=np.column_stack((v['RingR']*np.cos(t),t*0,v['RingZ']+v['RingR']*np.sin(t)))
eye=np.column_stack((t*0,v['EyeR']*np.cos(t),v['EyeZ']+v['EyeR']*np.sin(t)))
for file in ('DWL_Lantern.xml','DWL_NordicLantern.xml'):
 root=ET.parse(Path('base/SKSE/Plugins/hdtSkinnedMeshConfigs')/file).getroot()
 lim=root.find('generic-constraint/angularUpperLimit').attrib
 gap=10
 for yaw in np.linspace(0,2*pi,13):
  z=rz(yaw)
  for x,y,r in product(*[(-float(lim[k]),0,float(lim[k])) for k in 'xyz']):
   pts=((eye-[0,0,v['EyeZ']])@rx(-pi/18).T+[0,0,v['EyeZ']])@(z.T@rz(r)@ry(y)@rx(x)@z).T
   passes=[(a+(b-a)*(-a[1]/(b[1]-a[1]))) for a,b in zip(pts[:-1],pts[1:]) if a[1]*b[1]<0]
   assert len(passes)==2 and sum(p[0]**2+(p[2]-v['RingZ'])**2<v['RingR']**2 for p in passes)==1
   d=np.sqrt(((fixed[::2,None,:]-pts[None,::2,:])**2).sum(2)).min()-v['RingWire']-v['EyeWire']
   gap=min(gap,d)
 assert gap>.065,(file,gap)
 print(file,'351 poses: closed rings remain linked; minimum sampled wire gap',round(gap,4))
for roof,foot in [(-3.76,1.35),(-3.147,.85),(-4.601,1.93),(-4.065,.94),(-2.918,1.04),(-5.194,1.52),(-4.025,1.42)]:
 top,bottom=-.87,roof+.19
 d=np.column_stack((.895*np.cos(t)*np.clip(foot*.64,.57,.85),.446*np.cos(t)*np.clip(foot*.64,.57,.85),(top+bottom)*.5+(top-bottom)*.5*np.sin(t)))
 assert np.all(d[:,2]<0) and top>v['EyeZ']-v['EyeR']>bottom
 # The second link passes through exactly one half of the moving link's
 # spanning disk. Check wire clearance as well as the topological link.
 inter=[a+(b-a)*(-a[0]/(b[0]-a[0])) for a,b in zip(d[:-1],d[1:]) if a[0]*b[0]<0]
 assert len(inter)==2 and sum(p[1]**2+(p[2]-v['EyeZ'])**2<v['EyeR']**2 for p in inter)==1
 clearance=np.sqrt(((eye[:,None,:]-d[None,:,:])**2).sum(2)).min()-v['EyeWire']-.145
 assert clearance>.06,(roof,clearance)
 print('Lid',roof,'lower link and upper eye interlock; sampled wire gap',round(clearance,4))
