from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from hashlib import sha256
import json,struct
H=lambda b:sha256(b).hexdigest()
base=Path('../d620-hud/DWL_0.7.0_MO2.zip')
assert H(base.read_bytes())=='8da2dd3fb7c1000ff0f531715c32aa871d2d683923cdf7798aced27ff05e9548'
with ZipFile(base) as z:
 assert z.testzip() is None
 orig={k:z.read(k) for k in z.namelist()}
ci=json.loads(Path('ci.json').read_text())
native=Path('DWL-native-071.zip')
assert 'sha256:'+H(native.read_bytes())==ci['digest']
path='SKSE/Plugins/DWL.dll'
with ZipFile(native) as z:
 assert z.testzip() is None
 dll=z.read(path);assert H(dll) in z.read('SHA256.txt').decode('utf-8-sig').lower()
 i,=struct.unpack_from('<I',dll,60)
 assert len(dll)>100000 and dll[:2]==b'MZ' and dll[i:i+6]==b'PE\0\0\x64\x86' and b'SKSEPlugin_Load\0' in dll and dll!=orig[path]
overlay=Path('../d621-waist/overlay')
models={p.relative_to(overlay).as_posix():p.read_bytes() for p in overlay.rglob('*.nif')}
assert len(models)==42 and all(k in orig and b!=orig[k] and (b'_EmbeddedFlame056' in b)==('_ON' in k) for k,b in models.items())
assert all(not k.endswith('World_OFF.nif') and b.startswith(b'Gamebryo File Format, Version 20.2.0.7') for k,b in models.items())
ws=Path('../d621-waist/waist-qa.txt').read_bytes(); hud=Path('hud-qa.txt').read_bytes()
assert len(ws.splitlines())==42 and b'independent readouts' in hud
ini=orig['SKSE/Plugins/DWL.ini'];assert b'HudStyle=0' in ini and b'HudScale=' not in ini
ini=ini.replace(b'HudStyle=0',b'HudStyle=0\nHudScale=100\nHudLabel=1\nHudPercent=1')
manual=orig['DWL_HUD_사용법.txt'].decode('utf-8')
manual=manual.replace('Lantern settings에서 Vanilla, Nordic, Custom 중 하나를 고릅니다.', 'Lantern settings에서 Vanilla, Nordic, Custom 중 하나를 고릅니다.\nHUD size, Show HUD text, Show fuel percentage는 별도로 조정·저장합니다.')
held_root=Path('../d621-held-mesh/overlay')
held={p.relative_to(held_root).as_posix():p.read_bytes() for p in held_root.rglob('*') if p.is_file()}
assert len(held)==15 and not set(held)&set(orig) and not set(held)&set(models)
held_nif={k:v for k,v in held.items() if k.endswith('.nif')}
assert len(held_nif)==14 and all(v.startswith(b'Gamebryo File Format, Version 20.2.0.7') and b'DWL_Held_SMP_Anchor' in v and (b'DWL_Held_EmbeddedFlame' in v)==k.endswith('Held_ON.nif') for k,v in held_nif.items())
held_qa=Path('../d621-held-mesh/held-qa.txt').read_bytes()
assert held_qa.count(b'PASS ')==14
runqa=Path('handheld-runtime-qa.txt').read_bytes();assert b'Seven held forms' in runqa
esp=Path('DynamicWearableLantern.esp').read_bytes()
assert esp.startswith(b'TES4') and esp!=orig['DynamicWearableLantern.esp']
rep=json.loads(orig['DWL_검증결과.json']);rep.update(version='0.7.1',base_zip_sha256=H(base.read_bytes()),native_ci=ci,native_dll_sha256=H(dll),waist_rings_removed=True,hud_scale_percent=[25,200],independent_hud_labels=True,held_available='experimental third person',held_meshes=14,esp_sha256=H(esp))
patch=models|held|{'DynamicWearableLantern.esp':esp,path:dll,'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_HUD_사용법.txt':manual.encode(),'SKSE/Plugins/DWL.ini':ini,'DWL_0.7.1_검증.txt':ws+b'\n'+hud+b'\n'+held_qa+b'\n'+runqa,'DWL_검증결과.json':json.dumps(rep,ensure_ascii=False,indent=2).encode()+b'\n'}
out=Path('DWL_0.7.1_MO2.zip')
with ZipFile(out,'w') as z:
 for k,b in sorted((orig|patch).items()):
  z.writestr(ZipInfo(k,(2026,12,16,16,30,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:
 assert z.testzip() is None
 assert {k for k,b in orig.items() if z.read(k)!=b}==set(orig)&set(patch)
 assert all('.swf' not in k.lower() for k in z.namelist())
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
