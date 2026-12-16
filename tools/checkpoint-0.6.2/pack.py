from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED, ZipInfo
from hashlib import sha256
from PIL import Image
import json,re,struct,io
H=lambda b:sha256(b).hexdigest()
prior=Path('../d611-fix/DWL_0.6.1_MO2.zip')
assert H(prior.read_bytes())=='8e7199a06e459681bb02375eaf895561b3c114ed770248b939c9578bd12340d1'
with ZipFile(prior) as z:
 assert z.testzip() is None
 before={n:z.read(n) for n in z.namelist()}
races=('Dunmer','Altmer','Dwemer','Khajiit','Argonian','Nordic')
expected={f'meshes/DWL/{r}/{p}_{s}.nif' for r in races for p in ('BackRight','FrontRight','FrontLeft') for s in ('ON','OFF')}
expected|={f'meshes/DWL/{r}/World_OFF.nif' for r in races if r!='Nordic'}
assert len(expected)==41
baseline_tex={n for n in before if n.startswith('textures/DWL/Racial/')}
base=Path('overlay')
files={p.relative_to(base).as_posix():p.read_bytes() for p in base.rglob('*') if p.is_file()}
normals={n for n in files if n.startswith('textures/DWL/Racial/') and n.endswith('_n.dds')}
assert len(normals)==14 and set(files)==expected|baseline_tex|normals
assert all(files[k]!=before[k] for k in expected)
for k in expected:
 n=files[k]
 assert n.startswith(b'Gamebryo File Format, Version 20.2.0.7')
 assert b'DWL_Racial_HingedEye' in n
 assert ('_ON.nif' in k)==(n.count(b'_EmbeddedFlame056')==1)
 assert (not k.endswith('World_OFF.nif'))==(b'HDT Skinned Mesh Physics Object' in n)
 assert b'NPC L Hand' not in n and b'NPC R Hand' not in n
 paths={t.decode().replace('\\','/') for t in re.findall(rb'textures\\[A-Za-z0-9._\\]+\.dds',n,re.I)}
 assert len(paths)>=4 and any(p in normals for p in paths)
 if '/Nordic/' in k:assert {'textures/DWL/Nordic/Lantern1.dds','textures/DWL/Nordic/Lantern1_n.dds'}<=paths
 for t in paths:
  if t.startswith('textures/effects/') and t.lower().replace('/',chr(92)).encode() in before[k].lower():continue
  assert t in before or t in files,(k,t)
changed_tex={k for k in baseline_tex if before[k]!=files[k]}
assert len(changed_tex)==14 and {n.removesuffix('_n.dds')+'.dds' for n in normals}==changed_tex
for k in changed_tex|normals:
 n=files[k]
 assert n[:4]==b'DDS ' and struct.unpack_from('<7I',n,76)==(32,65,0,32,0xff0000,0xff00,0xff)
 assert struct.unpack_from('<5I',n,12)==(256,256,1024,0,9)
 im=Image.open(io.BytesIO(n)).convert('RGBA')
 amin,amax=im.getchannel('A').getextrema()
 if k in normals: assert 0<amin<amax<=255
 else:assert (amin,amax)==(255,255) and all(v==255 for v in n[131::4])
changes={k:files[k] for k in expected|normals|changed_tex}
changes['README_KO.txt']=Path('README_KO.txt').read_bytes()
prev=json.loads(before['DWL_검증결과.json'])
data={**prev,'version':'0.6.2','runtime_dll_version':'0.6.0','base_zip_sha256':H(prior.read_bytes()),'changed_meshes':41,'changed_dds':14,'added_normal_spec_dds':14,'fix':'six fitted pin/eye assemblies including Nordic; unchanged legacy Iron and Nordic body/atlas; 14 tiled diffuse and tangent-space normal/specular textures for new materials','tested_in_game':False}
changes['DWL_검증결과.json']=(json.dumps(data,ensure_ascii=False,indent=2)+'\n').encode()
qa=Path('mesh-qa.txt').read_bytes();assert len(qa.strip().splitlines())==41
changes['DWL_0.6.2_메시검증.txt']=qa+b'\n'+Path('link-qa.txt').read_bytes()
after=before|changes
p=Path('DWL_0.6.2_MO2.zip')
with ZipFile(p,'w',ZIP_DEFLATED,compresslevel=7) as z:
 for k,b in sorted(after.items()):
  i=ZipInfo(k,(2026,12,16,14,29,0))
  z.writestr(i,b,compress_type=ZIP_DEFLATED,compresslevel=7)
with ZipFile(p) as z:
 assert z.testzip() is None
 assert {k for k in before if z.read(k)!=before[k]}==set(changes)&set(before)
 assert set(z.namelist())==set(after)
 assert z.read('SKSE/Plugins/DWL.dll')==before['SKSE/Plugins/DWL.dll']
 assert z.read('DynamicWearableLantern.esp')==before['DynamicWearableLantern.esp']
assert p.stat().st_size<20*1024**2
print(p.resolve(),p.stat().st_size,H(p.read_bytes()))
