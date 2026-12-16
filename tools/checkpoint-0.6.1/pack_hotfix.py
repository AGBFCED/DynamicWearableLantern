from collections import Counter
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZipInfo
from hashlib import sha256
from PIL import Image
import json,re,struct,io
H=lambda b:sha256(b).hexdigest()
prior=Path('../d610-release/DWL_0.6.0_MO2.zip')
assert H(prior.read_bytes())=='ba642872a9b736b65511afe483657a954faff7a39ed5db1a0ceb63db0a799d42'
with ZipFile(prior) as z:
 assert z.testzip() is None
 before={n:z.read(n) for n in z.namelist()}
races=('Dunmer','Altmer','Dwemer','Khajiit','Argonian')
expected={f'meshes/DWL/{r}/{p}_{s}.nif' for r in races for p in ('BackRight','FrontRight','FrontLeft') for s in ('ON','OFF')}
expected|={f'meshes/DWL/{r}/World_OFF.nif' for r in races}
dds={n for n in before if n.startswith('textures/DWL/Racial/')}
base=Path('overlay')
assert len(expected)==35 and len(dds)==18
assert expected|dds=={p.relative_to(base).as_posix() for p in base.rglob('*') if p.is_file()}
changes={k:(base/k).read_bytes() for k in expected|dds}
assert all(before[k]!=b for k,b in changes.items())
for k in expected:
 n=changes[k]
 assert n.startswith(b'Gamebryo File Format, Version 20.2.0.7')
 assert ('_ON.nif' in k)==(b'DWL_Iron_EmbeddedFlame056' in n)
 assert (not k.endswith('World_OFF.nif'))==(b'HDT Skinned Mesh Physics Object' in n)
 assert b'NPC L Hand' not in n and b'NPC R Hand' not in n and b'SHIELD' not in n
 paths={t.decode().replace('\\','/') for t in re.findall(rb'textures\\[A-Za-z0-9._\\]+\.dds',n,re.I)}
 for t in paths:
  if t.startswith('textures/effects/') and t.lower().replace('/',chr(92)).encode() in before[k].lower():continue
  assert t in before,(k,t)
for k in dds:
 n=changes[k]
 assert n[:4]==b'DDS ' and struct.unpack_from('<7I',n,76)==(32,65,0,32,0xff0000,0xff00,0xff)
 assert struct.unpack_from('<I',n,28)[0]>=5 and all(v==255 for v in n[131::4])
 assert Image.open(io.BytesIO(n)).convert('RGBA').getchannel('A').getextrema()==(255,255)
changes['README_KO.txt']=Path('README_KO.txt').read_bytes()
prev=json.loads(before['DWL_검증결과.json'])
data={**prev,'version':'0.6.1','runtime_dll_version':'0.6.0','base_zip_sha256':H(prior.read_bytes()),'changed_meshes':35,'changed_dds':18,'fix':'SSE NiSkinData + NiSkinPartition palette and weights + GPU vertex weights validated against stock iron/Nordic; opaque donor shader and BGRA textures; reduced dark-material crush. Nothing can bind to hand. Existing ESP/DLL, original models and SMP configs unchanged.','tested_in_game':False}
changes['DWL_검증결과.json']=(json.dumps(data,ensure_ascii=False,indent=2)+'\n').encode()
qa=Path('mesh-qa.txt').read_bytes();assert len(qa.strip().splitlines())==35
changes['DWL_0.6.1_메시검증.txt']=qa
after=before|changes
p=Path('DWL_0.6.1_MO2.zip')
with ZipFile(p,'w',ZIP_DEFLATED,compresslevel=7) as z:
 for k,b in sorted(after.items()):
  i=ZipInfo(k,(2026,12,16,14,15,0))
  z.writestr(i,b,compress_type=ZIP_DEFLATED,compresslevel=7)
with ZipFile(p) as z:
 assert z.testzip() is None
 assert {k for k in before if z.read(k)!=before[k]}==set(changes)&set(before)
 assert set(z.namelist())==set(after)
 assert z.read('SKSE/Plugins/DWL.dll')==before['SKSE/Plugins/DWL.dll']
 assert z.read('DynamicWearableLantern.esp')==before['DynamicWearableLantern.esp']
print(p.resolve(),p.stat().st_size,H(p.read_bytes()))
