"""Build a two-runtime DWL installer from the 3.7.0, 1.0.0 or 1.0.1 complete MO2 archive."""
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
from hashlib import sha256
import xml.etree.ElementTree as ET
import re,struct,sys
ROOT=Path(__file__).resolve().parents[1]
RUNTIMES={'se':('Skyrim SE 1.5.97','2.0.20',0x01050610),'ae':('Skyrim AE 1.6.1170','2.2.6',0x01064920)}
DLL='SKSE/Plugins/DWL.dll'
XML='fomod/ModuleConfig.xml'
INFO='fomod/info.xml'
def checked_dll(rt):
 b=(ROOT/rt/'DWL.dll').read_bytes()
 assert b[:2]==b'MZ' and b'c:\\users\\' not in b.lower()
 def u32(offset):return struct.unpack_from('<I',b,offset)[0]
 def u16(offset):return struct.unpack_from('<H',b,offset)[0]
 pe=u32(60)
 assert b[pe:pe+4]==b'PE\0\0' and u16(pe+4)==0x8664 and u16(pe+22)&0x2000
 table=pe+24+u16(pe+20)
 def pos(rva):
  for i in range(u16(pe+6)):
   size,start,n,off=struct.unpack_from('<IIII',b,table+40*i+8)
   if start<=rva<start+min(size,n):return off+rva-start
  raise ValueError('Invalid RVA')
 ex=pos(u32(pe+24+112))
 funcs,names,ordinals=[pos(u32(ex+k)) for k in [28,32,36]]
 exports={}
 for i in range(u32(ex+24)):
  name=pos(u32(names+i*4))
  exports[b[name:b.index(b'\0',name)]]=pos(u32(funcs+4*u16(ordinals+2*i)))
 assert all(('SKSEPlugin_'+k).encode() in exports for k in ('Query','Load','Version'))
 v=exports[b'SKSEPlugin_Version']
 assert u32(v)==1 and u32(v+4)==0x01000010 and b[v+8:v+12]==b'DWL\0'
 assert u32(v+0x304)==0 and u32(v+0x308)==(4 if rt=='ae' else 0)
 assert struct.unpack_from('<16I',b,v+0x30c)==(RUNTIMES[rt][2],)+(0,)*15
 assert b'Data/Interface/DWL/HUD/HUD.ini' in b
 print(rt,hex(u32(v+0x30c)),sha256(b).hexdigest())
 return b
def save(path,files):
 with ZipFile(path,'w') as z:
  for f,b in sorted(files.items()):
   info=ZipInfo(f,(2026,12,17,0,0,0));info.create_system=0;info.external_attr=32
   z.writestr(info,b,compress_type=ZIP_DEFLATED,compresslevel=7)
 with ZipFile(path) as z:
  assert not z.testzip() and len({k.casefold() for k in z.namelist()})==len(files)
  assert all(z.read(k)==b for k,b in files.items())
 print(path.name,path.stat().st_size)
def xml(el):
 ET.indent(el,space='  ')
 return ET.tostring(el,encoding='utf-8',xml_declaration=True)
def data(s):return (s.strip()+'\n').replace('\n','\r\n').encode('utf-8-sig')
def clean(b):return b.decode('utf-8-sig').replace('\r','')
def version_step(update):
 s=ET.Element('installStep',name='Game version / 게임 버전')
 groups=ET.SubElement(s,'optionalFileGroups',order='Explicit')
 group=ET.SubElement(groups,'group',name='SkyrimSE.exe version / 실행 파일 버전',type='SelectExactlyOne')
 plugins=ET.SubElement(group,'plugins',order='Explicit')
 for rt,(name,skse,_) in RUNTIMES.items():
  p=ET.SubElement(plugins,'plugin',name=name)
  edition=rt.upper()
  note=('1.0.0 또는 개발판 3.6.0, 3.6.1 또는 3.7.0 본편 아래에 설치하세요. DLL만 교체합니다.\nDLL only. Install after DWL 1.0.0, 3.6.0, 3.6.1 or 3.7.0.\n\n' if update else '')
  ET.SubElement(p,'description').text=note+f'{name}  ·  SKSE64 {skse}  ·  Address Library ({edition})\n\nSkyrimSE.exe 파일 버전이 {name.split()[-1]}인 경우에만 선택하세요. 게임 버전에 맞는 FSMP와 SKSE Menu Framework 3을 사용하세요.\n\nChoose this only for SkyrimSE.exe {name.split()[-1]}. Use matching FSMP and SKSE Menu Framework 3 builds. Other versions and VR are unsupported.'
  ET.SubElement(ET.SubElement(p,'files'),'folder',source='Runtime/'+edition,destination='',priority='2')
  ET.SubElement(ET.SubElement(p,'typeDescriptor'),'type',name='Optional')
 return s
def test(zipfile,dlls,old,update):
 with ZipFile(zipfile) as z:
  cfg=ET.fromstring(z.read(XML));assert ET.fromstring(z.read(INFO)).findtext('Version')=='1.0.1'
  groups=cfg.findall('./installSteps/installStep/optionalFileGroups/group')
  assert len(groups)==(1 if update else 2)
  assert all(g.get('type')=='SelectExactlyOne' and len(g.findall('plugins/plugin'))==2 for g in groups)
  assert [p.get('name') for p in groups[0].findall('plugins/plugin')]==[v[0] for v in RUNTIMES.values()]
  assert len([p for p in z.namelist() if p.lower().endswith('.dll')])==2 and 'Core/'+DLL not in z.namelist()
  for rt,plug in zip(RUNTIMES,groups[0].findall('plugins/plugin')):
   for lang in (['-'] if update else ['ko','en']):
    folders=cfg.findall('requiredInstallFiles/folder')+plug.findall('files/folder')
    if not update:
     folders+=groups[1].findall('plugins/plugin')[int(lang=='en')].findall('files/folder')
    found={}
    for f in folders:
     assert f.get('destination')==''
     prefix=f.get('source')+'/'
     for path in z.namelist():
      if path.startswith(prefix):
       k=path[len(prefix):]
       assert k.casefold() not in {s.casefold() for s in found}
       found[k]=z.read(path)
    assert found[DLL]==dlls[rt] and len(found)==(1 if update else 120)
    if not update:
     assert found['DynamicWearableLantern.esp']==old['Language/'+lang+'/DynamicWearableLantern.esp']
     assert found['SKSE/Plugins/DWL_Language.ini']==old['Language/'+lang+'/SKSE/Plugins/DWL_Language.ini']
     for path,b in old.items():
      if path.startswith('Core/') and path.endswith(('.dds','.nif','.xml','.wav','.png','HUD.ini')):assert found[path[5:]]==b
    print('PASS',rt,lang,len(found))
def main(oldzip,out):
 assert __debug__
 out.mkdir(exist_ok=True,parents=True)
 with ZipFile(oldzip) as z:old={k:z.read(k) for k in z.namelist()}
 assert ET.fromstring(old[INFO]).findtext('Version') in ('3.7.0','1.0.0','1.0.1')
 dlls={k:checked_dll(k) for k in RUNTIMES}
 assert dlls['ae']!=dlls['se']
 full=dict(old)
 for lang in ['ko','en']:
  full[f'Language/{lang}/DWL_Readme.txt']=data((ROOT/f'docs/Readme_{lang.upper()}.txt').read_text('utf8'))
  full[f'Core/DWL_HUD_{lang.upper()}.txt']=data((ROOT/f'HUD_{lang.upper()}.txt').read_text('utf8'))
 for update in (False,True):
  files={} if update else full
  cfg=ET.fromstring(old[XML])
  cfg.find('moduleName').text='Dynamic Wearable Lantern 1.0.1'+(' · DLL Update' if update else '')
  steps=cfg.find('installSteps')
  steps.remove(steps.find('installStep'))
  if update:
   cfg.remove(cfg.find('requiredInstallFiles'))
   steps.remove(steps.find('installStep'))
  steps.insert(0,version_step(update))
  files[XML]=xml(cfg)
  info=ET.fromstring(old[INFO])
  info.find('Version').text='1.0.1'
  info.find('Name').text=cfg.findtext('moduleName')
  info.find('Description').text='Skyrim SE 1.5.97 / Skyrim AE 1.6.1170 · '+('DLL update for DWL 1.0.0, 3.6.0, 3.6.1 and 3.7.0' if update else 'Complete install · 한국어 / English')
  files[INFO]=xml(info)
  for rt,b in dlls.items():files['Runtime/'+rt.upper()+'/'+DLL]=b
  path=out/('DWL_1.0.1_DLL_Update_SE-AE_MO2.zip' if update else 'Dynamic_Wearable_Lantern_1.0.1_SE-AE_MO2_KO-EN.zip')
  save(path,files)
  test(path,dlls,old,update)
 for style in ('Amber','Moon'):
  folder=ROOT/style
  skin={f.relative_to(folder).as_posix():f.read_bytes() for f in folder.rglob('*') if f.is_file()}
  assert len(skin)==7 and all(f.startswith('Interface/DWL/HUD/') for f in skin)
  save(out/('DWL_1.0.1_'+style+'_Skin_MO2.zip'),skin)
if __name__=='__main__':main(Path(sys.argv[1]),Path(sys.argv[2]))
