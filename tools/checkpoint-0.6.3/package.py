from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
from hashlib import sha256
import json,sys,re,struct
H=lambda b:sha256(b).hexdigest()
base=Path('../d612-fit/DWL_0.6.2_MO2.zip')
assert H(base.read_bytes())=='5a67529bdb8a3253fe96bbcdc3d5e7c28a1e3b9d65ce2edaaa5eb8daa0b104c6'
with ZipFile(base) as z:
 assert z.testzip() is None
 old={n:z.read(n) for n in z.namelist()}
ci=json.loads(Path('ci.json').read_text())
ci_file=Path('DWL-native-063.zip')
assert 'sha256:'+H(ci_file.read_bytes())==ci['digest']
with ZipFile(ci_file) as z:
 assert z.testzip() is None and set(z.namelist())=={'SKSE/Plugins/DWL.dll','SHA256.txt'}
 dll=z.read('SKSE/Plugins/DWL.dll')
 ck=z.read('SHA256.txt');ck=ck.decode('utf-16' if ck.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')
 assert H(dll) in ck.lower()
assert dll.startswith(b'MZ') and dll!=old['SKSE/Plugins/DWL.dll']
pe=struct.unpack_from('<I',dll,60)[0];assert dll[pe:pe+4]==b'PE\0\0' and struct.unpack_from('<H',dll,pe+4)==(0x8664,)
assert all(token in dll for token in (b'SKSEPlugin_Load',b'Reload HUD style',b'Mount update: worn model reached the selected position.'))
rqa=json.loads(Path('../d613-esp/recipe-qa.json').read_text())
esp=Path('../d613-esp/DynamicWearableLantern.esp').read_bytes()
assert H(esp)==rqa['output_sha256']=='9ebd0a74782f78f9d9da983bdae2f45dd16139ec1c135e4f5dc6638d62e0c740'
assert esp.startswith(b'TES4') and struct.unpack_from('<I',esp,8)[0]&0x200
root=Path('overlay')
models={p.relative_to(root).as_posix():p.read_bytes() for p in root.rglob('*.nif')}
assert len(models)==47 and all(k in old and b!=old[k] for k,b in models.items())
for k,n in models.items():
 assert n.startswith(b'Gamebryo File Format, Version 20.2.0.7') and b'DWL_Racial_HingedEye' in n
 assert ('_ON' in k)==(n.count(b'_EmbeddedFlame056')==1)
 assert (not k.endswith('World_OFF.nif'))==(b'HDT Skinned Mesh Physics Object' in n)
 for path in re.findall(rb'textures\\[A-Za-z0-9._\\]+\.dds',n,re.I):
  ass=path.decode().replace('\\','/')
  assert ass in old or (ass.lower().startswith('textures/effects/') and path.lower() in old[k].lower()),(k,ass)
body=Path('mesh-qa.txt').read_bytes(); link=Path('keyring-qa.txt').read_bytes()
assert len(body.strip().splitlines())==47 and len(link.strip().splitlines())==9
hud=Path('../d613-native/DWL_HUD.ini').read_bytes()
changes=dict(models)
changes.update({'SKSE/Plugins/DWL.dll':dll,'DynamicWearableLantern.esp':esp,'SKSE/Plugins/DWL_HUD.ini':hud,'README_KO.txt':Path('README_KO.txt').read_bytes(),'DWL_HUD_사용법.txt':Path('DWL_HUD_사용법.txt').read_bytes(),'DWL_0.6.3_메시검증.txt':body+link})
proof=Path('../d613-native/qa/host-qa.txt').read_text().strip()
merch=Path('../d613-esp/merchant-qa.txt').read_text().strip()
assert 'strict crossing' in proof and 'PASS' in merch
meta={**ci,'version':'0.6.3','base_zip_sha256':H(base.read_bytes()),'dll_sha256':H(dll),'esp_sha256':H(esp),
 'changed_meshes':47,'hud':'DWL_HUD.ini with menu reload; 30% downward crossing in Event-only mode',
 'host_qa':proof,'merchant_qa':merch,'tested_in_game':False}
changes['DWL_검증결과.json']=(json.dumps(meta,ensure_ascii=False,indent=2)+'\n').encode()
new=old|changes
out=Path('DWL_0.6.3_MO2.zip')
with ZipFile(out,'w',ZIP_DEFLATED,compresslevel=7) as z:
 for k,v in sorted(new.items()):
  i=ZipInfo(k,(2026,12,16,14,39,0))
  z.writestr(i,v,compress_type=ZIP_DEFLATED,compresslevel=7)
with ZipFile(out) as z:
 assert z.testzip() is None and set(z.namelist())==set(new)
 assert {k for k in old if z.read(k)!=old[k]}==set(changes)&set(old)
assert out.stat().st_size<20*1024**2
print(out.resolve(),out.stat().st_size,H(out.read_bytes()))
