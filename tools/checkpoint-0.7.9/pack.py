from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED,ZipInfo
from hashlib import sha256
import json,struct
H=lambda b:sha256(b).hexdigest()
prior=Path('../d627-release/DWL_0.7.7_MO2.zip')
assert H(prior.read_bytes())=='3fe8c0734ef7b73ff2b8fad07d8b834a7f69b146847fe483e5b3b4ab9f445812'
ci=json.loads(Path('ci.json').read_text())
native=Path('DWL-native-079.zip')
assert ci['version']=='0.7.9' and ci['run']>49779435510 and len(ci['commit'])==40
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
assert all(x in qa for x in [b'PASS 120 HUD fade',b'PASS all 42 waist',b'PASS same grip crown',b'exactly 1.35 lower',b'PASS exact coverage'])
orig=dict(original)
assert "SKSE/Plugins/DWL_HUD.ini" not in orig
meshes={f.relative_to("../d628-release/overlay").as_posix():f.read_bytes() for f in Path("../d628-release/overlay").rglob("*.nif")}
assert len(meshes)==56 and all(n in orig and b!=orig[n] and "World_OFF" not in n for n,b in meshes.items())
assert qa.count(b'PASS skinless ')==14
proxy={f.relative_to('proxy').as_posix():f.read_bytes() for f in Path('proxy').rglob('*.nif')}
assert len(proxy)==14 and not (set(orig)&set(proxy))
esp=orig['DynamicWearableLantern.esp']
assert b'Held_OFF.nif' not in esp and esp.count(b'Held_ON.nif')==14
removed={n for n in list(orig) if n.startswith('meshes/DWL/Held/') and n.endswith('/Held_OFF.nif')}
assert len(removed)==7 and removed.issubset(meshes)
for n in removed: del orig[n];del meshes[n]
record={'version':'0.7.9','base_zip_sha256':H(prior.read_bytes()),'native_ci':ci,'native_dll_sha256':H(dll),'held_meshes_lowered':7,'waist_hooks_extended':42,'rigid_displays':14,'manual_hud_fade_seconds':[1,30],'waist_hook_inward_reach_multiplier':2,'held_drop_from_prior':1.35,'in_game_verified':False,'draw_visibility_fix_confirmed':False}
patch={**meshes,**proxy,key:dll,'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_0.7.9_검증.txt':qa,'DWL_HUD_사용법.txt':Path('HUD_KO.txt').read_bytes(),'DWL_검증결과.json':(json.dumps(record,ensure_ascii=False,indent=2)+'\n').encode()}
out=Path('DWL_0.7.9_MO2.zip')
with ZipFile(out,'w') as f:
 for n,b in sorted((orig|patch).items()):
  f.writestr(ZipInfo(n,(2026,12,16,20,14,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as f:
 assert f.testzip() is None
 assert set(f.namelist())==set(orig)|set(patch)
 assert {n for n,b in orig.items() if f.read(n)!=b}==set(orig)&set(patch)
 assert all('.swf' not in n.lower() for n in f.namelist())
 assert f.read('SKSE/Plugins/DWL.ini')==original['SKSE/Plugins/DWL.ini']
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
