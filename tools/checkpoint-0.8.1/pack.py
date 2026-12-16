from pathlib import Path
from zipfile import ZipFile
from hashlib import sha256
import re,struct,json,xml.etree.ElementTree as ET
from archive7 import pack
from localize_esp import verify
H=lambda b:sha256(b).hexdigest()
path=Path('../d630-release/DWL_0.8.0_MO2.zip')
assert H(path.read_bytes())=='ec9554528a804995840fed0df279765ddc1a6a6085177ac541bde87583787869'
key='SKSE/Plugins/DWL.dll'
with ZipFile(path) as z:
 assert z.testzip() is None
 previous={n:z.read(n) for n in z.namelist()}
ci=json.loads(Path('ci.json').read_text())
source=Path('DWL-native-081.zip')
assert ci['version']=='0.8.1' and ci['run']>49787898560 and len(ci['commit'])==40
assert 'sha256:'+H(source.read_bytes())==ci['digest']
with ZipFile(source) as z:
 assert z.testzip() is None
 dll=z.read(key);assert H(dll) in z.read('SHA256.txt').decode('utf-8-sig').lower()
 off=struct.unpack_from('<I',dll,60)[0]
 assert dll[:2]==b'MZ' and dll[off:off+6]==bytes.fromhex('504500006486') and struct.unpack_from('<H',dll,off+22)[0]&0x2000
 assert b'SKSEPlugin_Load'+bytes(1) in dll and len(dll)>100000 and dll!=previous[key]
qa=Path('QA.txt').read_bytes()
assert all(x in qa for x in [b'PASS independent skin binds original live HDT',b'PASS all 42 waist',b'PASS localized'])
assert qa.count(b'PASS original HDT swing bind')==7
patch={p.relative_to('overlay').as_posix():p.read_bytes() for p in Path('overlay').rglob('*.nif')}
waist={n for n in patch if '/Held/' not in n};physics=set(patch)-waist
assert len(waist)==42 and len(physics)==7 and all(n in previous and previous[n]!=patch[n] for n in waist)
assert all(n.endswith('/Display_Physics.nif') and n not in previous and b'DWL_RenderEmbeddedFlame' in patch[n] for n in physics)
assert all(n.endswith('.nif') for n in patch)
core={k:v for k,v in previous.items() if k.startswith(('meshes/','textures/','sound/','SKSE/','interface/'))}
assert len(core)>100 and key in core and 'DynamicWearableLantern.esp' not in core
assert all(k in core for k in ('SKSE/Plugins/DWL.ini','SKSE/Plugins/hdtSkinnedMeshConfigs/DWL_Held.xml'))
assert len([n for n in core if '/Held/' in n and n.endswith('/Display_Swing.nif')])==7
core|=patch|{key:dll}
vendor_path=Path('../d631-vendor/DynamicWearableLantern.esp')
vendor=vendor_path.read_bytes()
vendorqa=json.loads(Path('../d631-vendor/vendor-qa.json').read_text())
assert H(vendor)==vendorqa['esp_sha256'] and vendorqa['oil_range_inclusive']==[3,10] and vendorqa['resolved_outcomes']==3752
cfg=Path('fomod/ModuleConfig.xml').read_bytes();info=Path('fomod/info.xml').read_bytes()
xml=ET.fromstring(cfg);assert ET.fromstring(info).tag=='fomod'
assert xml.find('./requiredInstallFiles/folder').attrib=={'source':'Core','destination':'','priority':'0'}
group=xml.find('./installSteps/installStep/optionalFileGroups/group');opts=group.findall('./plugins/plugin')
assert group.get('type')=='SelectExactlyOne' and len(opts)==2
assert {o.find('./files/folder').get('source') for o in opts}=={'Language/en','Language/ko'}
files={'Core/'+n:v for n,v in core.items()}
files.update({'fomod/ModuleConfig.xml':cfg,'fomod/info.xml':info,'README_INSTALL.txt':Path('README_INSTALL.txt').read_bytes()})
for locale in ('ko','en'):
 root=Path('language')/locale
 esp=(root/'DynamicWearableLantern.esp').read_bytes()
 assert verify(vendor,esp,locale)==15 and esp.count(b'Held_ON.nif')==14
 ini=(root/'SKSE/Plugins/DWL_Language.ini').read_bytes()
 assert ini.count(b'Korean='+str(int(locale=='ko')).encode())==1
 files['Language/'+locale+'/DynamicWearableLantern.esp']=esp
 files['Language/'+locale+'/SKSE/Plugins/DWL_Language.ini']=ini
 files['Language/'+locale+'/DWL_Readme.txt']=Path('README_'+locale.upper()+'.txt').read_bytes()
 # The installations differ only in translated assets, never master or FormID.
 dest={**core,**{k.removeprefix('Language/'+locale+'/'):v for k,v in files.items() if k.startswith('Language/'+locale+'/')}}
 assert dest['SKSE/Plugins/DWL.dll']==dll and dest['SKSE/Plugins/DWL.ini']==previous['SKSE/Plugins/DWL.ini']
 assert len([n for n in dest if n.lower().endswith('.esp')])==1
record={'version':'0.8.1','base_zip_sha256':H(path.read_bytes()),'native_ci':ci,'native_dll_sha256':H(dll),'vendor':vendorqa,'translations':['en','ko'],'held_physics_count':7,'waist_hook_count':42,'in_game_verified':False}
files['DWL_QA.txt']=qa;files['DWL_QA.json']=(json.dumps(record,ensure_ascii=False,indent=2)+'\n').encode()
out=Path('DWL_0.8.1_MO2_EN-KO.7z')
pack(out,files)
assert out.stat().st_size<20*1024**2
print(out.stat().st_size,H(out.read_bytes()))
