from pathlib import Path
from zipfile import ZipFile
import ast,re
s=Path('Source/Plugin.cpp').read_text()
old=Path('../d630-release/Source/Plugin.cpp').read_text()
pairs=re.findall(r'Localize\(("[^"\n]*"),("[^"\n]*")\)',s)
assert len(pairs)>=90
controls=0
for en,ko in pairs:
 en=ast.literal_eval(en);ko=ast.literal_eval(ko).encode('latin1').decode('utf-8')
 assert en.strip() and re.search('[가-힣]',ko)
 if '###' in en:
  assert en.split('###')[1]==ko.split('###')[1];controls+=1
assert controls>=29
assert not re.search(r'\b(Button|SliderInt|Checkbox|InputInt|TextUnformatted|Status|DebugNotification)\("',s)
for k in ('cameraTrace<<"ms,','kSerializationID','GetPrivateProfileIntW(L"Runtime"'):
 def hit(t):return [l for l in t.splitlines() if k in l]
 if k=='GetPrivateProfileIntW(L"Runtime"':assert len(hit(s))==len(hit(old))==1
 else:assert hit(s)==hit(old)
assert '[DWL]' in Path('language/ko/SKSE/Plugins/DWL_Language.ini').read_text()
print(f'PASS localized {len(pairs)} bilingual labels/messages, {controls} stable widget IDs, unchanged CSV and save ID')
