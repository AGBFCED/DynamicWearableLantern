from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED,ZipInfo
from hashlib import sha256
import json,struct
H=lambda b:sha256(b).hexdigest()
prior=Path('../d626-release/DWL_0.7.6_MO2.zip')
assert H(prior.read_bytes())=='837771c9b3c675c68b0dfa7abd289602e45654e8f38134bce17b6fb399f1a85f'
ci=json.loads(Path('ci.json').read_text())
native=Path('DWL-native-077.zip')
assert ci['version']=='0.7.7' and ci['run']>49773438254 and len(ci['commit'])==40
assert 'sha256:'+H(native.read_bytes())==ci['digest']
key='SKSE/Plugins/DWL.dll'
with ZipFile(prior) as p:
 assert p.testzip() is None
 original={k:p.read(k) for k in p.namelist()}
with ZipFile(native) as f:
 assert f.testzip() is None
 dll=f.read(key);assert H(dll) in f.read('SHA256.txt').decode('utf-8-sig').lower()
 i,=struct.unpack_from('<I',dll,60)
 assert dll[:2]==b'MZ' and dll[i:i+6]==bytes.fromhex('504500006486') and struct.unpack_from('<H',dll,i+22)[0]&0x2000
 assert b'SKSEPlugin_Load'+bytes(1) in dll and len(dll)>100000 and dll!=original[key]
qa=Path('QA.txt').read_bytes()
assert all(x in qa for x in [b'PASS 1700',b'17010',b'PASS all 42 waist',b'PASS same grip crown',b'PASS profile settings'])
record={'version':'0.7.7','base_zip_sha256':H(prior.read_bytes()),'native_ci':ci,'native_dll_sha256':H(dll),'held_meshes_lowered':14,'waist_hooks_extended':42,'manual_hud_fade_ms':1700,'in_game_verified':False,'near_visibility_fix_confirmed':False}
orig=dict(original)
assert 'SKSE/Plugins/DWL_HUD.ini' not in orig
meshes={f.relative_to('overlay').as_posix():f.read_bytes() for f in Path('overlay').rglob('*.nif')}
assert len(meshes)==56 and all(n in orig and b!=orig[n] and 'World_OFF' not in n for n,b in meshes.items())
patch={**meshes,key:dll,'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_0.7.7_검증.txt':qa,'DWL_HUD_사용법.txt':Path('HUD_KO.txt').read_bytes(),'DWL_검증결과.json':(json.dumps(record,ensure_ascii=False,indent=2)+'\n').encode()}
out=Path('DWL_0.7.7_MO2.zip')
with ZipFile(out,'w') as f:
 for n,b in sorted((orig|patch).items()):
  f.writestr(ZipInfo(n,(2026,12,16,19,33,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as f:
 assert f.testzip() is None
 assert set(f.namelist())==set(orig)|set(patch)
 assert {n for n,b in orig.items() if f.read(n)!=b}==set(orig)&set(patch)
 assert all('.swf' not in n.lower() for n in f.namelist())
 assert f.read('SKSE/Plugins/DWL.ini')==original['SKSE/Plugins/DWL.ini']
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
