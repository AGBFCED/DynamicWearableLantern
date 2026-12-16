from pathlib import Path
import json,re
p=Path('Source/Plugin.cpp');s=p.read_text()
rows='''Mount update: game paused. Resume Game or close the menu.|장착 위치 변경: 일시 정지 중입니다. 게임을 재개하거나 메뉴를 닫으세요.
Mount update: waiting for a safe player state.|장착 위치 변경: 변경할 수 있는 상태를 기다리는 중입니다.
Mount update: checking the worn lantern model.|장착 위치 변경: 장착 중인 랜턴 모델을 확인하는 중입니다.
Mount update: worn model reached the selected position.|장착 위치 변경: 랜턴을 선택한 위치로 옮겼습니다.
Mount update: worn rig did not reach the selected position. Check for old mesh overrides.|장착 위치 변경 실패. 이전 메시가 덮어쓰고 있는지 확인하세요.
Mount update: queued.|장착 위치 변경: 적용 대기 중입니다.
Mount update: preset saved for the next equip.|장착 위치 변경: 다음 장착에 적용할 위치를 저장했습니다.
Load a game first.|먼저 게임을 불러오세요.
DWL ESP / forms missing. Check mod installation.|DWL ESP 또는 레코드를 찾을 수 없습니다. 모드 설치 상태를 확인하세요.
Lantern is empty. Refill it with Lantern Oil.|랜턴 기름이 없습니다. 기름을 보충하세요.
Lantern Oil form missing.|랜턴 기름 레코드를 찾을 수 없습니다.
No Lantern Oil in inventory.|소지품에 랜턴 기름이 없습니다.
Refilled with 1 Lantern Oil.|랜턴 기름 1개를 사용해 보충했습니다.
DWL flame: 0.5.6 mesh not found on worn lantern.|DWL 불꽃: 장착한 랜턴에서 호환 메시를 찾지 못했습니다.
DWL flame: older mesh is overriding this version.|DWL 불꽃: 이전 메시가 이 버전을 덮어쓰고 있습니다.
DWL flame: 0.5.6 mesh found, switched OFF.|DWL 불꽃: 호환 메시를 찾았습니다. 소등 상태입니다.
DWL flame: 0.5.6 mesh found, switched ON.|DWL 불꽃: 호환 메시를 찾았습니다. 점등 상태입니다.
DWL flame: 0.5.6 mesh found, visibility blocked.|DWL 불꽃: 호환 메시를 찾았지만 불꽃이 표시되지 않습니다.
DWL flame: no lantern equipped.|DWL 불꽃: 장착한 랜턴이 없습니다.
Camera trace could not be opened.|카메라 진단 파일을 열 수 없습니다.
Camera trace saved: SKSE/DWL-camera.csv|카메라 진단 저장: SKSE/DWL-camera.csv
Equip the DWL lantern first.|먼저 DWL 랜턴을 장착하세요.
Lantern out of fuel.|랜턴 기름이 떨어졌습니다.
Equip a DWL lantern first.|먼저 DWL 랜턴을 장착하세요.
Cannot toggle during combat, swimming, riding or unloaded 3D in this test.|전투·수영·승마 중이거나 캐릭터 모델을 불러오지 못한 상태에서는 켜거나 끌 수 없습니다.
Seven wearable lanterns / three mount presets / shared fuel tank|랜턴 7종 / 장착 위치 3곳 / 연료 공유
Back Right|뒤 오른쪽
Front Right|앞 오른쪽
Front Left|앞 왼쪽
Current toggle key: |현재 점등·소등 키: 
Restart key capture|키 입력 다시 받기
Rebind toggle key|점등·소등 키 변경
Press the new key. Escape cancels. Do not use the framework menu key.|새 키를 누르세요. Esc로 취소할 수 있습니다. 프레임워크 메뉴 키는 지정하지 마세요.
Cancel capture|키 지정 취소
Toggle key (DX code / fallback)|점등·소등 키 (대체 DX 코드)
Burn time per oil (minutes)|기름 1개 사용 시간 (분)
Automatically refill when empty|기름이 떨어지면 자동 보충
Light range|광원 범위
Light brightness|광원 밝기
Brightness fades automatically below 30% fuel.|남은 기름이 30% 미만이면 불빛이 자동으로 약해집니다.
HUD Always|HUD 항상 표시
HUD Events|HUD 이벤트 표시
HUD Off|HUD 숨김
HUD While Lit|HUD 점등 중 표시
HUD always visible while worn|랜턴을 장착하면 HUD를 항상 표시합니다.
HUD on equip, refill, ON / OFF and below 30%|장착·보충·점등·소등, 또는 기름이 30% 미만으로 떨어질 때 HUD를 표시합니다.
HUD hidden|HUD를 숨깁니다.
HUD while lit, with a slow fade after switching off|점등 중에 HUD를 표시하고 소등하면 서서히 숨깁니다.
HUD Events / OFF fade time (seconds)|HUD 이벤트 표시 / 소등 페이드 시간 (초)
Switching off: fully visible to invisible over this many seconds (Events / While Lit).|직접 소등하면 설정한 시간 동안 HUD가 서서히 사라집니다 (이벤트 / 점등 중).
Other events: total display time, including their usual short fade.|그 외 이벤트에는 끝의 짧은 페이드를 포함한 전체 표시 시간입니다.
HUD horizontal position|HUD 가로 위치
HUD vertical position|HUD 세로 위치
Preview HUD position|HUD 위치 미리보기
HUD style: Vanilla|HUD 스타일: 바닐라
Nordic##hudstyle|노르딕
Now using: Vanilla|현재 스타일: 바닐라
Now using: Nordic|현재 스타일: 노르딕
HUD size|HUD 크기
HUD gauge length|HUD 게이지 길이
HUD gauge height|HUD 게이지 높이
Reset gauge dimensions|게이지 크기 초기화
Show HUD text (title / ON / OFF)|HUD 글자 표시 (이름 / 점등·소등)
Show fuel percentage|남은 기름량 % 표시
Independent 3P hand lantern body|3인칭 손 랜턴 본체 별도 표시
Original equipment renderer|기본 장비 표시 방식
Waiting for verified held rig|손 랜턴 모델 확인 중
Independent hand lantern renderer: compatibility mode|손 랜턴 별도 표시: 호환 모드
Independent hand lantern renderer: live HDT-SMP|손 랜턴 별도 표시: 실시간 HDT-SMP
Original renderer fallback|기본 표시 방식으로 전환
Record 12s camera trace|12초 카메라 진단 기록
Close menu and zoom now. Trace: SKSE/DWL-camera.csv|메뉴를 닫고 시점을 확대하거나 축소하세요. 기록: SKSE/DWL-camera.csv
Refill with one Lantern Oil|랜턴 기름 1개로 보충
Close the menu to refill.|메뉴를 닫으면 기름을 보충합니다.
Restore defaults|기본값으로 되돌리기
INI write failed; settings still apply to this game session.|INI 파일에 저장하지 못했습니다. 지금 실행 중인 게임에는 설정이 적용됩니다.
Changes save automatically. Position previews live when safe.|변경 사항은 자동 저장합니다. 변경 가능한 상태에서는 장착 위치를 바로 미리 볼 수 있어요.
Requested state: ON|요청 상태: 점등
Requested state: OFF|요청 상태: 소등
Buy Lantern Oil at general-goods stores or craft it at a forge.|랜턴 기름은 잡화점에서 사거나 대장간에서 만들 수 있습니다.
Buy or forge either lantern type. The hand lantern uses the left shield slot and shares fuel.|두 종류 모두 잡화점에서 사거나 대장간에서 만들 수 있습니다. 손 랜턴은 왼손 방패 슬롯을 쓰며 기름은 공유합니다.
General merchant stock bases linked: |랜턴 재고가 연결된 잡화상인 수: 
One-arm motion: third-person idle, walk and run.|한 팔 모션: 3인칭 대기·걷기·달리기에 적용됩니다.
One-arm motion unavailable: sound and light still work.|한 팔 모션을 쓸 수 없습니다. 소리와 불빛은 작동합니다.
DWL native light: registered|DWL 광원: 활성
DWL native light: idle|DWL 광원: 비활성
HDT-SMP DLL loaded. DWL meshes have a ring-pivot rig.|HDT-SMP DLL을 불러왔습니다.
HDT-SMP DLL not loaded. Install the Skyrim SE 1.5.97 build for swing.|HDT-SMP DLL을 불러오지 못했습니다. 흔들림을 쓰려면 Skyrim SE 1.5.97용 빌드를 설치하세요.
Unsupported Menu Framework API.|지원되지 않는 메뉴 프레임워크 API입니다.
Lantern settings|랜턴 설정'''
T=dict(line.split('|',1) for line in rows.splitlines())
def ascii_cpp(k):return '"'+''.join(chr(b) if 32<=b<127 and b not in (34,92) else chr(92)+format(b,'03o') for b in k.encode('utf-8'))+'"'
def tr(a,b):return 'Localize('+json.dumps(a)+','+ascii_cpp(b)+')'
def rep(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b,1)
rep('#include "State.h"','#include "State.h"\n#include "Language.h"')
rep('Experimental: craft a hand lantern at a forge. Uses the left shield slot and the same fuel.','Buy or forge either lantern type. The hand lantern uses the left shield slot and shares fuel.')
rep('Button(armed?"Restart key capture":"Rebind toggle key")','Button(armed?'+tr('Restart key capture###dwl_key_capture',T['Restart key capture']+'###dwl_key_capture')+':'+tr('Rebind toggle key###dwl_key_capture',T['Rebind toggle key']+'###dwl_key_capture')+')')
seen=[]
def widget(m):
 call,a=m.groups();caption=T[a];id='###dwl_control_'+str(len(seen)+1);seen.append(a)
 return call+'('+tr(a.split('##')[0]+id,caption+id)
s=re.sub(r'\b(Button|Checkbox|InputInt|SliderInt)\("([^"\\]*)"',widget,s)
assert len(seen)>=24,seen
for a,b in T.items():
 v=json.dumps(a)
 if v in s:s=s.replace(v,tr(a,b))
 else:assert a in seen or a in ('Restart key capture','Rebind toggle key'),a
s,n=re.subn(r'RE::DebugNotification\("(?:\\x[0-9A-F]{2})+"\);',lambda _:'RE::DebugNotification('+tr('Not enough lantern oil.','기름이 부족합니다.')+');',s,count=1);assert n==1
rep('  view=state;theme=ResizeFuelGauge(HudThemeFor(view.config.hudStyle),view.config.hudLength,view.config.hudHeight);','  view=state;theme=ResizeFuelGauge(HudThemeFor(view.config.hudStyle),view.config.hudLength,view.config.hudHeight);\n  theme.title='+tr('Lantern','랜턴')+';theme.on='+tr('ON','점등')+';theme.off='+tr('OFF','소등')+';')
rep(' SKSE::Init(skse);ini=std::filesystem::absolute(L"Data/SKSE/Plugins/DWL.ini").wstring();',' SKSE::Init(skse);ini=std::filesystem::absolute(L"Data/SKSE/Plugins/DWL.ini").wstring();\n const auto languageIni=std::filesystem::path(ini).parent_path()/L"DWL_Language.ini";\n koreanUi=GetPrivateProfileIntW(L"DWL",L"Korean",0,languageIni.c_str())==1;\n status='+tr('Load a game first.',T['Load a game first.'])+';')
assert 'ms,view,weapon_drawn,kind,' in s and '"third_or_other"' in s
assert all(ord(c)<128 for c in s)
p.write_text(s)
Path('Source/Language.h').write_text('''#pragma once
namespace dwl {
inline bool koreanUi=false;
inline const char* Localize(const char* english,const char* korean){return koreanUi?korean:english;}
}
''')
print(len(T),'translated visible phrases; stable widgets:',len(seen))
