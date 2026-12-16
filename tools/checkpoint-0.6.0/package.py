from collections import Counter
from hashlib import sha256
from pathlib import Path
import re,subprocess,json,struct,sys
from zipfile import ZipFile,ZIP_DEFLATED,ZipInfo
H=lambda b:sha256(b).hexdigest()
c=Path('../d610-model'); esp=Path('../d610-esp/DynamicWearableLantern.esp').read_bytes()
base=Path('../d69-release/DWL_0.5.9_MO2.zip')
assert H(base.read_bytes())=='1dc649efc34020dc6cbb988e1d89c3ebf166f45bdb777afeb7bb4be4843d3604'
assert H(esp)=='82c3dc0e14ad71c9c482c40bd7246d11ee0351a9a80fe20a974f390746455769'
with ZipFile(base) as z:
 assert z.testzip() is None
 entries={n:z.read(n) for n in z.namelist()}
with ZipFile('DWL-native-060.zip') as z:
 dll=z.read('SKSE/Plugins/DWL.dll')
 assert H(dll)=='c523a6808b48e1b90fc966445fef8f28ad30ea8057566045fb7302f98e05808e'
for race in (b'Dunmer',b'Altmer',b'Dwemer',b'Khajiit',b'Argonian'):assert race in dll
delta={'SKSE/Plugins/DWL.dll':dll,'DynamicWearableLantern.esp':esp,'README_KO.txt':Path('README_KO.txt').read_bytes()}
races=('Dunmer','Altmer','Dwemer','Khajiit','Argonian')
expected={f'meshes/DWL/{r}/{p}_{s}.nif' for r in races for p in ('BackRight','FrontRight','FrontLeft') for s in ('ON','OFF')}
expected|={f'meshes/DWL/{r}/World_OFF.nif' for r in races}
overlay=c/'overlay'; files={p.relative_to(overlay).as_posix():p for p in overlay.rglob('*') if p.is_file()}
assert set(k for k in files if k.startswith('meshes/'))==expected
deps=set()
for k in expected:
 n=files[k].read_bytes()
 assert n.startswith(b'Gamebryo File Format, Version 20.2.0.7')
 tex={t.decode().replace('\\','/') for t in re.findall(rb'textures\\[A-Za-z0-9._\\]+\.dds',n,re.I)}
 assert 'textures/DWL/flat_n.dds' in tex and len(tex)>=4,k
 for t in tex:
  if any(t.lower().replace('/',chr(92)).encode() in v.lower() for n,v in entries.items() if 'DWL_Lantern_BackRight_ON_MaterialTest.nif' in n) and t.startswith('textures/effects/'): continue
  assert t in entries or t in files,(k,t)
  if t in files:deps.add(t)
 assert ('_ON.nif' in k)==(b'DWL_Iron_EmbeddedFlame056' in n)
 assert (not k.endswith('World_OFF.nif'))==(b'HDT Skinned Mesh Physics Object' in n)
for k in deps:
 t=files[k].read_bytes()
 assert t.startswith(b'DDS ') and t[84:88]==b'DXT1' and struct.unpack_from('<I',t,28)[0]>=4
for k in expected|deps:delta[k]=files[k].read_bytes()
native=Path('../d610-native/qa/races_060.txt').read_text()
assert all(l.startswith('PASS:') for l in native.strip().splitlines())
mesh=(c/'meshes.txt').read_text()
assert len(mesh.strip().splitlines())==35
summary={'version':'0.6.0','native_source':'a79d2e6cc45fe69af011dd7d39b0f9e8bfa6fb28','ci_run':49721774696,
  'dll_sha256':H(dll),'esp_sha256':H(esp),'new_nif_count':len(expected),'new_dds_count':len(deps),
  'mesh_checks':'SSE NIF round-trip, SMP anchors/bind, slot 55, one toggle visual on each ON model, fitted world convex collisions, DDS references/mipmaps',
  'native_checks':native.strip().splitlines(),'new_form_ids':['820–824 ARMO','825–829 ARMA','82A–82E COBJ'],
  'tested_in_game':False}
delta['DWL_검증결과.json']=(json.dumps(summary,ensure_ascii=False,indent=2)+'\n').encode()
delta['DWL_0.6.0_메시검증.txt']=mesh.encode()
all_entries=entries|delta
assert {k for k in delta if k in entries}=={'SKSE/Plugins/DWL.dll','DynamicWearableLantern.esp','README_KO.txt','DWL_검증결과.json'}
out=Path('DWL_0.6.0_MO2.zip')
with ZipFile(out,'w',ZIP_DEFLATED,compresslevel=7) as z:
 for n,b in sorted(all_entries.items()):
  i=ZipInfo(n,(2026,12,16,14,0,0))
  z.writestr(i,b,compress_type=ZIP_DEFLATED,compresslevel=7)
with ZipFile(out) as z:
 assert z.testzip() is None and set(all_entries)==set(z.namelist())
 assert all(H(z.read(n))==H(b) for n,b in all_entries.items())
print(json.dumps(summary,ensure_ascii=False,indent=2))
print(out.resolve(),out.stat().st_size,H(out.read_bytes()))
