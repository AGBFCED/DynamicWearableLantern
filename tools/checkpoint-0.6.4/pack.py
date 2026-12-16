from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from hashlib import sha256
import struct,json,re
H=lambda b:sha256(b).hexdigest()
p=Path('../d613-key/DWL_0.6.3_MO2.zip')
assert H(p.read_bytes())=='a70f6e0510e8b42e23730d1969247327d5d184f645e398e583c3f207db964cdd'
with ZipFile(p) as z:
 assert z.testzip() is None
 before={f:z.read(f) for f in z.namelist()}
o=Path('overlay'); allf={f.relative_to(o).as_posix():f.read_bytes() for f in o.rglob('*') if f.is_file()}
meshes={f:b for f,b in allf.items() if f.endswith('.nif')}
texts={f:b for f,b in allf.items() if f.endswith('.dds')}
assert len(meshes)==14 and len(texts)==4 and len(allf)==18
assert {f for f in texts}=={f'textures/DWL/Racial/Imperial{m}{n}.dds' for m in ['TemperedIron','Oxblood'] for n in ['','_n']}
for f,b in meshes.items():
 assert b.startswith(b'Gamebryo File Format, Version 20.2.0.7')
 assert (b'_EmbeddedFlame056' in b)==('_ON' in f)
 assert (b'HDT Skinned Mesh Physics Object' in b)==(not f.endswith('World_OFF.nif'))
 assert b'CandleLantern01:11' not in b and b'DWL_Nordic_Body' not in b and b'DWL_Test_Roof' not in b
 assert (b'DWL_NordKnot_' in b)==('/Nordic/' in f)
 if '/Nordic/' in f:
  assert b'textures\\DWL\\Nordic\\Lantern1.dds' in b and b'textures\\DWL\\Nordic\\Lantern1_n.dds' in b
 for tex in re.findall(rb'textures\\[A-Za-z0-9._\\]+\.dds',b,re.I):
  k=tex.decode().replace('\\','/')
  assert k in before or k in texts or (k.startswith('textures/effects/') and f in before and tex.lower() in before[f].lower()), (f,k)
for f,b in texts.items():
 assert b[:4]==b'DDS ' and struct.unpack_from('<5I',b,12)==(256,256,1024,0,9)
 assert struct.unpack_from('<7I',b,76)==(32,65,0,32,0xff0000,0xff00,0xff)
 if not f.endswith('_n.dds'):assert all(v==255 for v in b[131::4])
e=Path('DynamicWearableLantern.esp').read_bytes()
assert e.startswith(b'TES4') and struct.unpack_from('<I',e,8)[0]&0x200
assert H(e)=='15d1516dae2f2a086c8ea5c96db20a0032dc794c2fde46c14e2b53f4ed2bcc58'
proof=Path('model-qa.txt').read_bytes();assert len(proof.strip().splitlines())==14
changes=allf | {
 'README_KO.txt':Path('README_KO.txt').read_bytes(),'DynamicWearableLantern.esp':e,
 'DWL_0.6.4_메시검증.txt':proof,
 'DWL_검증결과.json':(json.dumps({'version':'0.6.4','base_zip_sha256':H(p.read_bytes()),'esp_sha256':H(e),
  'runtime_dll':'unchanged 0.6.3','new_meshes':14,'new_imperial_dds':4,'tested_in_game':False,
  'Nordic_original_dds_kept':[H(before['textures/DWL/Nordic/'+f]) for f in ('Lantern1.dds','Lantern1_n.dds')]},indent=2)+'\n').encode()
}
after=before|changes
res=Path('DWL_0.6.4_MO2.zip')
with ZipFile(res,'w',ZIP_DEFLATED,compresslevel=9) as z:
 for k,b in sorted(after.items()):
  f=ZipInfo(k,(2026,12,16,14,48,0))
  z.writestr(f,b,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(res) as z:
 assert z.testzip() is None and set(z.namelist())==set(after)
 assert {f for f in before if z.read(f)!=before[f]}==set(changes)&set(before)
 assert z.read('SKSE/Plugins/DWL.dll')==before['SKSE/Plugins/DWL.dll']
 assert all(z.read('textures/DWL/Nordic/'+f)==before['textures/DWL/Nordic/'+f] for f in ('Lantern1.dds','Lantern1_n.dds'))
print(res.resolve(),res.stat().st_size,H(res.read_bytes()))
assert res.stat().st_size <= 20*1024**2
