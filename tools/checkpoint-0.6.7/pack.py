from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from hashlib import sha256
import json,re,struct
H=lambda a:sha256(a).hexdigest()
B=Path('../d616-hook/DWL_0.6.6_MO2.zip')
oldsha='9e7bba3b3e2d2bc98ba068cc7425599f03ae2e29f06ff291136da9a4aa1a37f8'
assert H(B.read_bytes())==oldsha
with ZipFile(B) as z:
 assert z.testzip() is None
 orig={n:z.read(n) for n in z.namelist()}
path='SKSE/Plugins/DWL.dll'
ci=json.loads(Path('ci.json').read_text())
a=Path('DWL-native-067.zip')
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
qa={n:Path(n).read_bytes() for n in ('mesh-qa.txt','tip-qa.txt','link-qa.txt','light-qa.txt')}
assert len(qa['mesh-qa.txt'].splitlines())==42 and len(qa['link-qa.txt'].splitlines())==9 and len(qa['tip-qa.txt'].splitlines())==43
result={
 'version':'0.6.7','base_zip_sha256':oldsha,'wearable_meshes':42,'body_tilt_degrees':10,'hook_tip_direction':'inward toward the pelvis on all three baked slots','brightness_modulation':[.81,1.19],
 'native_ci':ci,'native_dll_sha256':H(dll),'tested_in_game':False}
new=files|{path:dll,'README_KO.txt':Path('README_KO.txt').read_bytes(),
 'DWL_0.6.7_검증.txt':b'\n'.join(qa.values()),'DWL_검증결과.json':(json.dumps(result,indent=2)+'\n').encode()}
dst=Path('DWL_0.6.7_MO2.zip')
with ZipFile(dst,'w') as z:
 for n,b in sorted((orig|new).items()):
  z.writestr(ZipInfo(n,(2026,12,16,15,15,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(dst) as z:
 assert z.testzip() is None
 assert {n for n in orig if z.read(n)!=orig[n]}==set(orig)&set(new)
assert dst.stat().st_size<20*1024**2
print(dst.stat().st_size,H(dst.read_bytes()),json.dumps(result))
