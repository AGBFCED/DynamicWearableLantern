from pathlib import Path
from PIL import Image,ImageChops
from struct import pack_into,unpack_from
b=Path('../d610-model/base/textures/DWL/iron.dds').read_bytes()
header=bytearray(b[:128])
assert b[:4]==b'DDS ' and unpack_from('<7I',b,76)==(32,65,0,32,0xff0000,0xff00,0xff)
out=Path('overlay/textures/DWL/Racial');out.mkdir(parents=True,exist_ok=True)
orig=Path('../d610-model/overlay/textures/DWL/Racial')
for p in sorted(orig.glob('*.dds')):
 im=Image.open(p).convert('RGBA')
 assert im.getchannel('A').getextrema()==(255,255)
 width,height=im.size; n=max(width,height).bit_length()
 # Same 32-bit BGRA, pitch and masks as the user's currently working iron model.
 # Lift the dark-material midtones slightly; the original colors and pattern remain.
 if p.stem in {'Obsidianfinishediron','Oxbloodlacquer','Lapisenamel','Blackwoodandresin','Deepbronzepatina'}:
  rgb=im.convert('RGB').point(lambda x:min(255,round(x*1.08+4)))
  im=rgb.convert('RGBA')
 h=header.copy();pack_into('<5I',h,12,height,width,width*4,0,n)
 layers=[]
 for i in range(n):
  mip=im.resize((max(1,width>>i),max(1,height>>i)),Image.Resampling.LANCZOS)
  layers.append(mip.tobytes('raw','BGRA'))
 content=bytes(h)+b''.join(layers)
 assert all(x==255 for x in content[131::4])
 dst=out/p.name;dst.write_bytes(content)
 assert Image.open(dst).convert('RGBA').getchannel('A').getextrema()==(255,255)
 assert len(content)==128+4*sum(max(1,width>>i)*max(1,height>>i) for i in range(n))
 print(dst.name, im.size, n, 'opaque BGRA')
