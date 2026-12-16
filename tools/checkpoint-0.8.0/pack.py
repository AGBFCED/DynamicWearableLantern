from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED,ZipInfo
from hashlib import sha256
import json,struct
H=lambda b:sha256(b).hexdigest()
prior=Path('../d629-release/DWL_0.7.9_MO2.zip')
assert H(prior.read_bytes())=='73cf63020bb0dbf8fe05293ae0d565f5ca6d250c899dac7c163672fb61241415'
ci=json.loads(Path('ci.json').read_text())
native=Path('DWL-native-080.zip')
assert ci['version']=='0.8.0' and ci['run']>49784968216 and len(ci['commit'])==40
assert 'sha256:'+H(native.read_bytes())==ci['digest']
key='SKSE/Plugins/DWL.dll'
with ZipFile(prior) as p:
 assert p.testzip() is None
 orig={k:p.read(k) for k in p.namelist()}
with ZipFile(native) as f:
 assert f.testzip() is None
 dll=f.read(key);assert H(dll) in f.read('SHA256.txt').decode('utf-8-sig').lower()
 i,=struct.unpack_from('<I',dll,60)
 assert dll[:2]==b'MZ' and dll[i:i+6]==bytes.fromhex('504500006486') and struct.unpack_from('<H',dll,i+22)[0]&0x2000
 assert b'SKSEPlugin_Load'+bytes(1) in dll and len(dll)>100000 and dll!=orig[key]
qa=Path('QA.txt').read_bytes()
assert b'PASS 600 constant-speed' in qa and b'PASS body/flame/light socket alignment' in qa and qa.count(b'PASS shared-body flame 1')==7
proxy={f.relative_to('overlay').as_posix():f.read_bytes() for f in Path('overlay').rglob('*.nif')}
assert len(proxy)==7 and all(n in orig and n.endswith('/Display_Swing.nif') and b'DWL_RenderEmbeddedFlame' in b for n,b in proxy.items())
record={'version':'0.8.0','base_zip_sha256':H(prior.read_bytes()),'native_ci':ci,'native_dll_sha256':H(dll),'shared_flame_housing_families':7,'linear_fade':True,'manual_hud_fade_seconds':[1,30],'in_game_verified':False}
patch={**proxy,key:dll,'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_0.8.0_검증.txt':qa,'DWL_HUD_사용법.txt':Path('HUD_KO.txt').read_bytes(),'DWL_검증결과.json':(json.dumps(record,ensure_ascii=False,indent=2)+'\n').encode()}
out=Path('DWL_0.8.0_MO2.zip')
with ZipFile(out,'w') as f:
 for n,b in sorted((orig|patch).items()):
  f.writestr(ZipInfo(n,(2026,12,16,20,35,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as f:
 assert f.testzip() is None
 assert set(f.namelist())==set(orig)|set(patch)
 assert {n for n,b in orig.items() if f.read(n)!=b}==set(orig)&set(patch)
 assert f.read('SKSE/Plugins/DWL.ini')==orig['SKSE/Plugins/DWL.ini']
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
