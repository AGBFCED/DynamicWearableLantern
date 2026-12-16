from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED,ZipInfo
from hashlib import sha256
import json,struct
H=lambda b: sha256(b).hexdigest()
prior=Path('../d624-release/DWL_0.7.4_MO2.zip')
assert H(prior.read_bytes())=='9d9eebb18d6d86d91a6f36bd76c0ec11fe956733d3af0c53e11331157ee17f93'
ci=json.loads(Path('ci.json').read_text())
source=Path('DWL-native-075.zip')
assert ci['version']=='0.7.5' and ci['run']>49762325217 and len(ci['commit'])==40
assert 'sha256:'+H(source.read_bytes())==ci['digest']
key='SKSE/Plugins/DWL.dll'
with ZipFile(prior) as p:
 assert p.testzip() is None
 orig={k:p.read(k) for k in p.namelist()}
with ZipFile(source) as f:
 assert f.testzip() is None
 dll=f.read(key)
 assert H(dll) in f.read('SHA256.txt').decode('utf-8-sig').lower()
 i,=struct.unpack_from('<I',dll,60)
 assert dll[:2]==b'MZ' and dll[i:i+6]==bytes.fromhex('504500006486') and struct.unpack_from('<H',dll,i+22)[0]&0x2000
 assert b'SKSEPlugin_Load'+bytes(1) in dll and len(dll)>100000 and dll!=orig[key]
qa=Path('QA.txt').read_bytes()
assert all(phrase in qa for phrase in (b'PASS 135',b'17010',b'PASS 10000',b'PASS 56 worn meshes'))
meshes={f.relative_to('overlay').as_posix():f.read_bytes() for f in Path('overlay').rglob('*.nif')}
assert len(meshes)==56 and all(n in orig and b!=orig[n] and 'World_OFF' not in n for n,b in meshes.items())
rec={'version':'0.7.5','base_zip_sha256':H(prior.read_bytes()),'native_ci':ci,'native_dll_sha256':H(dll),'held_rings_rebuilt':14,'wearable_no_fade_meshes':56,'in_game_verified':False}
patch={**meshes,key:dll,'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_0.7.5_검증.txt':qa,'DWL_검증결과.json':(json.dumps(rec,ensure_ascii=False,indent=2)+'\n').encode()}
out=Path('DWL_0.7.5_MO2.zip')
with ZipFile(out,'w') as f:
 for n,b in sorted((orig|patch).items()):
  f.writestr(ZipInfo(n,(2026,12,16,18,56,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as f:
 assert f.testzip() is None
 assert set(f.namelist())==set(orig)|set(patch)
 assert {n for n,b in orig.items() if f.read(n)!=b}==set(orig)&set(patch)
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
