from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from hashlib import sha256
import json
H=lambda b:sha256(b).hexdigest()
base=Path('../d615-square/DWL_0.6.5_MO2.zip')
sha='f7918b4feb01792e1965287960cd96c322d9ab11b8a2470e4443054a9ab8a883'
assert H(base.read_bytes())==sha
with ZipFile(base) as z:
 assert z.testzip() is None
 old={n:z.read(n) for n in z.namelist()}
d=Path('overlay')
ext={p.relative_to(d).as_posix():p.read_bytes() for p in d.rglob('*') if p.is_file()}
families=('Dunmer','Altmer','Dwemer','Khajiit','Argonian','Nordic')
expected={f'meshes/DWL/{r}/{p}_{s}.nif' for r in families for p in ('BackRight','FrontRight','FrontLeft') for s in ('OFF','ON')}
expected|={f'meshes/DWL/DWL_Lantern_{p}_{s}'+('_MaterialTest' if p=='BackRight' and s=='ON' else '')+'.nif' for p in ('BackRight','FrontRight','FrontLeft') for s in ('OFF','ON')}
assert set(ext)==expected and len(ext)==42
for k,b in ext.items():
 assert k in old and b!=old[k] and b.startswith(b'Gamebryo File Format, Version 20.2.0.7')
 assert (b'_EmbeddedFlame056' in b)==('_ON' in k)
 assert b'HDT Skinned Mesh Physics Object' in b
 assert any(x in b for x in (b'DWL_Test_BeltClip',b'DWL_Nordic_BeltClip'))
qa=Path('hook-qa.txt').read_bytes();assert len(qa.strip().splitlines())==43
ext.update({'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_0.6.6_메시검증.txt':qa,
 'DWL_검증결과.json':(json.dumps({'version':'0.6.6','base_zip_sha256':sha,'wearable_meshes':42,'upper_hook_pitch_degrees':20,
 'fitted_reach_model_units':.836,'runtime':'same as 0.6.5','tested_in_game':False},indent=2)+'\n').encode()})
out=Path('DWL_0.6.6_MO2.zip')
with ZipFile(out,'w',ZIP_DEFLATED,compresslevel=9) as z:
 for k,b in sorted((old|ext).items()):
  i=ZipInfo(k,(2026,12,16,15,0,0));z.writestr(i,b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:
 assert z.testzip() is None
 assert {n for n in old if z.read(n)!=old[n]}==set(old)&set(ext)
 assert set(z.namelist())==set(old)|set(ext)
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
