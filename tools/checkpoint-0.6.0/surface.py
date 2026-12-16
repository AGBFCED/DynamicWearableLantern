from PIL import Image,ImageFilter
import numpy as np, json, pathlib, subprocess
profiles=json.loads(pathlib.Path('art/materials.json').read_text())
out=pathlib.Path('overlay/textures/DWL/Racial');out.mkdir(parents=True,exist_ok=True)
tmp=pathlib.Path('art/color.png')
for i,(name,p) in enumerate(sorted(profiles.items())):
 n=128;rng=np.random.default_rng(6018+i)
 def noise(S):
  im=Image.fromarray(np.uint8(rng.uniform(0,255,(S,S))))
  return np.asarray(im.resize((n,n),Image.Resampling.BICUBIC),dtype=float)/255
 x,y=np.meshgrid(np.arange(n),np.arange(n))
 u=np.clip(.18+.57*noise(8)+.19*noise(35)+.10*noise(n),0,1)
 if 'Root' in name or 'Blackwood' in name:u=np.clip(u+.10*np.sin(x*.48+noise(12)*3+y*.074),0,1)
 a,b=np.array(p['color']); rgb=a+u[...,None]*(b-a)
 rgb=np.where(rgb<.0031308,12.92*rgb,1.055*rgb**(1/2.4)-.055)
 Image.fromarray(np.uint8(255*np.clip(rgb,0,1))).save(tmp)
 subprocess.run(['convert',str(tmp),'-define','dds:compression=dxt1','-define','dds:mipmaps=7',str(out/(name+'.dds'))],check=True)
for name,value in [('CoreTeal',(120,245,218)),('CoreBlue',(181,218,255))]:
 Image.new('RGB',(16,16),value).save(tmp);subprocess.run(['convert',str(tmp),'-define','dds:compression=dxt1','-define','dds:mipmaps=4',str(out/(name+'.dds'))],check=True)
tmp.unlink()
