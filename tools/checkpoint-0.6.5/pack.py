from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
import json,re
H=lambda b:sha256(b).hexdigest()
base=Path('../d614-model/DWL_0.6.4_MO2.zip')
sha='6debea7f325db5e1358c34da98a2dedf1d1d4c4b500736675961c531ea8dab69'
assert H(base.read_bytes())==sha
with ZipFile(base) as z:
 assert z.testzip() is None
 old={n:z.read(n) for n in z.namelist()}
d=Path('overlay')
paths={p.relative_to(d).as_posix():p.read_bytes() for p in d.rglob('*') if p.is_file()}
expected={f'meshes/DWL/Nordic/{p}_{s}.nif' for p in ('BackRight','FrontRight','FrontLeft') for s in ('OFF','ON')}|{'meshes/DWL/Nordic/World_OFF.nif'}
assert set(paths)==expected
for k,b in paths.items():
 assert b!=old[k] and b.startswith(b'Gamebryo File Format, Version 20.2.0.7')
 assert b'DWL_NordSquare_' in b and b'DWL_NordKnot_' not in b and b'DWL_Nordic_Body' not in b
 assert (b'_EmbeddedFlame056' in b)==('_ON' in k)
 assert (b'HDT Skinned Mesh Physics Object' in b)==(not k.endswith('World_OFF.nif'))
 for tex in ('Lantern1.dds','Lantern1_n.dds'):assert rf'textures\DWL\Nordic\{tex}'.encode() in b
qa=Path('model-qa.txt').read_bytes();assert len(qa.strip().splitlines())==7
delta=paths|{
 'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_0.6.5_메시검증.txt':qa,
 'DWL_검증결과.json':(json.dumps({'version':'0.6.5','base_zip_sha256':sha,'mesh_count':7,
 'change':'all Nord Knot lantern models squarish; original authored model with original atlas; no other game assets changed',
 'tested_in_game':False},ensure_ascii=False,indent=2)+'\n').encode()
}
out=Path('DWL_0.6.5_MO2.zip')
with ZipFile(out,'w',ZIP_DEFLATED,compresslevel=9) as z:
 for n,b in sorted((old|delta).items()):
  i=ZipInfo(n,(2026,12,16,14,56,0));z.writestr(i,b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:
 assert z.testzip() is None
 assert {k for k,v in old.items() if z.read(k)!=v}==set(old)&set(delta)
 assert set(z.namelist())==set(old)|set(delta)
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
