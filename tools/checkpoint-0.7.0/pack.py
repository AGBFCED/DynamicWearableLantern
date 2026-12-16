from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from hashlib import sha256
import json,re,struct
H=lambda a:sha256(a).hexdigest()
B=Path('../d618-reverse/DWL_0.6.8_MO2.zip')
oldsha='1cae68750b2182690629b2f9b3f1cf2991652ee876798d6a6add69e148475b09'
assert H(B.read_bytes())==oldsha
with ZipFile(B) as z:
 assert z.testzip() is None
 orig={n:z.read(n) for n in z.namelist()}
path='SKSE/Plugins/DWL.dll'
ci=json.loads(Path('ci.json').read_text())
a=Path('DWL-native-070.zip')
assert 'sha256:'+H(a.read_bytes())==ci['digest']
with ZipFile(a) as z:
 assert z.testzip() is None
 dll=z.read(path)
 checks=z.read('SHA256.txt').decode('utf-8-sig')
 assert H(dll) in checks.lower()
p,=struct.unpack_from('<I',dll,60)
assert len(dll)>100000 and dll[:2]==b'MZ' and dll[p:p+6]==b'PE\0\0\x64\x86' and b'SKSEPlugin_Load\0' in dll and dll!=orig[path]
directory=Path('overlay')
files={p.relative_to(directory).as_posix():p.read_bytes() for p in directory.rglob('*.nif')}
assert len(files)==42
assert all(k in orig and b!=orig[k] and not k.endswith('World_OFF.nif') and (b'_EmbeddedFlame056' in b)==('_ON' in k) for k,b in files.items())
qa={n:Path(n).read_bytes() for n in ('hook-qa.txt','mount-qa.txt','hud-qa.txt')}
assert len(qa['hook-qa.txt'].splitlines())==43 and b'3360 mounted' in qa['mount-qa.txt'] and b'Vanilla/Nordic' in qa['hud-qa.txt']
result={
 'version':'0.7.0','base_zip_sha256':oldsha,'wearable_meshes':42,'body_tilt_degrees':10,'live_mount_heading_relative_to_slot':True,'hook_tip_extra_reach_model_units':1.505,'hud_styles':['Vanilla','Nordic','Custom'],'brightness_modulation':[.81,1.19],
 'native_ci':ci,'native_dll_sha256':H(dll),'tested_in_game':False}
ini=orig['SKSE/Plugins/DWL.ini'];assert b'HudStyle=' not in ini
ini=ini.replace(b'HudSeconds=5',b'HudSeconds=5\n; 0=Vanilla, 1=Nordic, 2=Custom.\nHudStyle=0');assert b'HudStyle=0' in ini
assert b"HudStyle=0" in ini
new=files|{'SKSE/Plugins/DWL.ini':ini,path:dll,'README_KO.txt':Path('README_KO.txt').read_bytes(), 'DWL_HUD_사용법.txt':Path('DWL_HUD_사용법.txt').read_bytes(),
 'DWL_0.7.0_검증.txt':b'\n'.join(qa.values()),'DWL_검증결과.json':(json.dumps(result,indent=2)+'\n').encode()}
dst=Path('DWL_0.7.0_MO2.zip')
with ZipFile(dst,'w') as z:
 for n,b in sorted((orig|new).items()):
  z.writestr(ZipInfo(n,(2026,12,16,16,10,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(dst) as z:
 assert z.testzip() is None
 assert {n for n in orig if z.read(n)!=orig[n]}==set(orig)&set(new)
assert dst.stat().st_size<20*1024**2
print(dst.stat().st_size,H(dst.read_bytes()),json.dumps(result))
