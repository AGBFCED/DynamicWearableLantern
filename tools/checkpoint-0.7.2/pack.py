from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from hashlib import sha256
import json,struct
H=lambda b:sha256(b).hexdigest()
base=Path('../d621-integrated/DWL_0.7.1_MO2.zip')
assert H(base.read_bytes())=='f83181439565a3defeaa79c9df9bbe4d378f5840583e730175c3be89d991c800'
with ZipFile(base) as z:
 assert z.testzip() is None
 orig={k:z.read(k) for k in z.namelist()}
ci=json.loads(Path('ci.json').read_text())
native=Path('DWL-native-072.zip')
assert 'sha256:'+H(native.read_bytes())==ci['digest']
path='SKSE/Plugins/DWL.dll'
with ZipFile(native) as z:
 assert z.testzip() is None
 dll=z.read(path);assert H(dll) in z.read('SHA256.txt').decode('utf-8-sig').lower()
 i,=struct.unpack_from('<I',dll,60)
 assert len(dll)>100000 and dll[:2]==b'MZ' and dll[i:i+6]==b'PE\0\0\x64\x86' and b'SKSEPlugin_Load\0' in dll and dll!=orig[path]
overlay=Path('../d622-waist/overlay')
models={p.relative_to(overlay).as_posix():p.read_bytes() for p in overlay.rglob('*.nif')}
assert len(models)==42 and all(k in orig and b!=orig[k] and (b'_EmbeddedFlame056' in b)==('_ON' in k) for k,b in models.items())
assert all(not k.endswith('World_OFF.nif') and b.startswith(b'Gamebryo File Format, Version 20.2.0.7') for k,b in models.items())
handroot=Path('../d622-held-mesh/overlay')
hands={p.relative_to(handroot).as_posix():p.read_bytes() for p in handroot.rglob('*.nif')}
assert len(hands)==14 and all(k in orig and b!=orig[k] and b'DWL_Held_Grip' in b and b'SHIELD' in b and (b'DWL_Held_EmbeddedFlame' in b)==k.endswith('Held_ON.nif') for k,b in hands.items())
heldqa=Path('../d622-held-mesh/held-qa.txt').read_bytes()
waistqa=Path('../d622-waist/waist-qa.txt').read_bytes()
animqa=Path('../d622-integrated/motion-qa.txt').read_bytes()
assert len(waistqa.splitlines())==42 and heldqa.count(b'PASS')==14 and b'3600' in animqa
hud=Path('hud-qa.txt').read_bytes()
assert b'108 preset' in hud
ini=orig['SKSE/Plugins/DWL.ini'];assert b'HudScale=100' in ini and b'HudLength=' not in ini
ini=ini.replace(b'HudScale=100',b'HudScale=100\nHudLength=100\nHudHeight=100')
manual=orig['DWL_HUD_사용법.txt'].decode('utf-8')
manual=manual.replace('HUD size, Show HUD text, Show fuel percentage는 별도로 조정·저장합니다.', 'HUD size와 별개로 HUD gauge length / HUD gauge height를 조절합니다. Show HUD text, Show fuel percentage는 따로 켜고 끌 수 있습니다. 빈 게이지 배경은 투명합니다.')
rep=json.loads(orig['DWL_검증결과.json']);rep.update(version='0.7.2',base_zip_sha256=H(base.read_bytes()),native_ci=ci,native_dll_sha256=H(dll), waist_stem_removed=True,hud_length_percent=[30,250],hud_height_percent=[25,300],empty_gauge_transparent=True,held_grip_y_shift=12.7,held_light_action='right',camera_trace=True)
patch=models|hands|{path:dll,'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_HUD_사용법.txt':manual.encode(),'SKSE/Plugins/DWL.ini':ini,'DWL_0.7.2_검증.txt':hud+b'\n'+waistqa+b'\n'+heldqa+b'\n'+animqa,'DWL_검증결과.json':json.dumps(rep,ensure_ascii=False,indent=2).encode()+b'\n'}
out=Path('DWL_0.7.2_MO2.zip')
with ZipFile(out,'w') as z:
 for k,b in sorted((orig|patch).items()):
  z.writestr(ZipInfo(k,(2026,12,16,17,0,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:
 assert z.testzip() is None
 assert {k for k,b in orig.items() if z.read(k)!=b}==set(orig)&set(patch)
 assert all('.swf' not in k.lower() for k in z.namelist())
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
