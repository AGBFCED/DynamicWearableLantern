from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from hashlib import sha256
import json
H=lambda b:sha256(b).hexdigest()
p=Path('../d617-tilt/DWL_0.6.7_MO2.zip')
h='9c1b162a58d308452d21fe7a549abcd63b00ef81fc686693731242d9af8e69f6'
assert H(p.read_bytes())==h
with ZipFile(p) as z:
 assert z.testzip() is None
 old={k:z.read(k) for k in z.namelist()}
root=Path('overlay')
patch={q.relative_to(root).as_posix():q.read_bytes() for q in root.rglob('*.nif')}
assert len(patch)==42 and all(k in old and old[k]!=v and not k.endswith('World_OFF.nif') for k,v in patch.items())
assert all(v.startswith(b'Gamebryo File Format, Version 20.2.0.7') and (b'_EmbeddedFlame056' in v)==('_ON' in k) for k,v in patch.items())
qa=Path('mesh-qa.txt').read_bytes(); link=Path('link-qa.txt').read_bytes()
assert len(qa.splitlines())==42 and len(link.splitlines())==9
assert all(b'-> -10 deg' in line for line in qa.splitlines())
r=json.loads(old['DWL_검증결과.json'])
assert r['version']=='0.6.7'
assert H(old['SKSE/Plugins/DWL.dll'])==r['native_dll_sha256']
r.update(version='0.6.8',base_zip_sha256=h,body_tilt_degrees=10,body_bottom_tilt_direction='away from pelvis',tested_in_game=False)
extra={'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_0.6.8_검증.txt':qa+b'\n'+link,'DWL_검증결과.json':(json.dumps(r,indent=2)+'\n').encode()}
out=Path('DWL_0.6.8_MO2.zip')
with ZipFile(out,'w') as z:
 for k,v in sorted((old|patch|extra).items()):
  z.writestr(ZipInfo(k,(2026,12,16,15,53,0)),v,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:
 assert z.testzip() is None
 assert {k for k,b in old.items() if z.read(k)!=b}==set(patch)|(set(extra)&set(old))
assert out.stat().st_size<20*1024*1024
print(out.stat().st_size,H(out.read_bytes()))
