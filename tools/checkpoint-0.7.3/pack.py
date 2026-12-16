from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED,ZipInfo
from hashlib import sha256
import json, struct
H=lambda a:sha256(a).hexdigest()
base=Path('../d622-hud/DWL_0.7.2_MO2.zip')
assert H(base.read_bytes())=='5cc8879f4fbea65a02a434d762b2c4230528e10d9bda509f1aa0f77999d5ef92'
ci=json.loads(Path('ci.json').read_text(encoding='utf-8'))
assert ci['version']=='0.7.3' and len(ci['commit'])==40 and ci['run']>49753554728
native=Path('DWL-native-073.zip')
assert 'sha256:'+H(native.read_bytes())==ci['digest']
key='SKSE/Plugins/DWL.dll'
with ZipFile(base) as z:
 assert z.testzip() is None
 original={p:z.read(p) for p in z.namelist()}
with ZipFile(native) as z:
 assert z.testzip() is None
 dll=z.read(key)
 assert H(dll) in z.read('SHA256.txt').decode('utf-8-sig').lower()
 i,=struct.unpack_from('<I',dll,60)
 assert len(dll)>100000 and dll[:2]==b'MZ' and dll[i:i+6]==bytes.fromhex('504500006486')
 assert struct.unpack_from('<H',dll,i+22)[0]&0x2000 and b'SKSEPlugin_Load'+bytes(1) in dll and dll!=original[key]
overlay=Path('held-overlay')
hand={p.relative_to(overlay).as_posix():p.read_bytes() for p in overlay.rglob('*.nif')}
expected={p for p in original if p.endswith(('Held_ON.nif','Held_OFF.nif'))}
assert len(expected)==14 and set(hand)==expected
assert all(b!=original[k] and b.startswith(b'Gamebryo File Format, Version 20.2.0.7') and b'DWL_Held_Grip' in b and b'SHIELD' in b and (b'DWL_Held_EmbeddedFlame' in b)==k.endswith('Held_ON.nif') for k,b in hand.items())
readme=Path('README_KO.txt').read_bytes()
assert '0.7.3'.encode() in readme and '인게임'.encode() in readme
test_report=Path('QA.txt').read_bytes()
assert b'PASS' in test_report
p={**hand,key:dll,'README_KO.txt':readme,'DWL_0.7.3_검증.txt':test_report}
report={'version':'0.7.3','base_zip_sha256':H(base.read_bytes()),'native_ci':ci,'native_dll_sha256':H(dll),'modified_handheld_models':len(hand),'in_game_verified':False}
p['DWL_검증결과.json']=(json.dumps(report,ensure_ascii=False,indent=2)+'\n').encode()
out=Path('DWL_0.7.3_MO2.zip')
with ZipFile(out,'w') as z:
 for n,b in sorted((original|p).items()):
  z.writestr(ZipInfo(n,(2026,12,16,18,0,0)),b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:
 assert z.testzip() is None
 assert set(z.namelist()) == set(original)|set(p)
 assert {k for k,b in original.items() if z.read(k)!=b} == set(original)&set(p)
 assert all('.swf' not in k.lower() for k in z.namelist())
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
