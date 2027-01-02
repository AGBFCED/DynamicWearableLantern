# 1.1.3.1 게임 확인 · SE 1.5.97 및 AE 1.6.1170

게임을 종료하고 별도 MO2 프로필에서 통합본을 설치하세요. 실행 파일 버전과 언어를 고른 뒤 SKSE로 실행합니다. 각 게임 버전에서 저장 불러오기, 광원, 장착, 발도와 납도, 게임 재시작 후 설정과 기름 잔량을 확인합니다. 자동 테스트는 게임 렌더링과 물리 시뮬레이션을 대체하지 않습니다.

## 1.1.3.1 대기 모션과 팔 동작

- MO2의 파일 충돌 목록에서 1.1.3.1의 `SKSE/Plugins/DWL.dll`이 우선하는지 확인합니다. Arm Priority Test와 정식 핫픽스는 DLL이 같으므로 둘 중 하나만 사용합니다.
- 팔짱을 끼거나 허리에 손을 올리는 대기 자세에서 장착·해제, 점등·소등, 수동 보충과 허리 ↔ 손 전환을 각각 시도합니다. 대기 모션이 바뀌는 순간에도 반복합니다.
- 손을 뻗을 때 팔꿈치가 갑자기 뒤집히지 않는지, 반대 팔이 불필요하게 움직이지 않는지, 동작이 끝나면 현재 대기·이동 자세로 자연스럽게 이어지는지 확인합니다. 오른쪽 허리에서 납도한 채 전환할 때는 양손을 사용합니다.
- 동작 도중 걷기·정지·발도·납도를 시도합니다. 문제가 남으면 게임 버전, 대기·횃불 모션 모드, 랜턴 위치, 무기 상태와 발생 시점을 기록합니다.

## 1.1.3 표시 및 전환

- 랜턴을 켠 채 저장을 불러오고 실내외 이동 및 연속 빠른 이동을 반복합니다. 로딩 직후 HUD가 튀어나오지 않는지, 일반 메뉴 복귀 시 짧게 페이드인하는지 확인합니다.
- 바닐라, 노르딕, 커스텀 스킨과 일정 시간만 표시하는 모드를 확인합니다. HUD 미리보기와 수동 소등 시의 페이드아웃도 확인합니다.
- 오른쪽 뒤와 앞에 각각 장착하고 한손 무기를 뽑은 뒤 정지 및 이동 중 왕복 전환합니다. 정면과 측면에서 팔꿈치·옆구리·랜턴의 간격을 확인합니다. 왼쪽 앞과 납도 상태에서도 기존 경로를 확인합니다.
- 별도 화면 효과가 기본 HUD보다 늦게 끝나는지, 방어구 두께나 전투 자세에 따라 걸쇠에서 손까지 간격이 생기는지 기록합니다.

## 메뉴 입력

- 인벤토리, 마법, 콘솔과 Modex 검색창에서 L, K, ]를 입력합니다. 검색 문자는 입력되고 랜턴 상태, 장착 위치와 기름 잔량은 유지되어야 합니다. 수동 보충 테스트는 자동 보충을 끄고 진행합니다.
- 정지하지 않는 메뉴와 중첩된 창에서도 반복합니다. 키를 누른 채 창을 닫아도 예약된 동작이 실행되지 않고, 게임에서 새로 누르면 한 번만 실행되는지 확인합니다.
- SKSE 설정에서 변경 대기 중 Esc를 누르면 해당 키만 비워지고, 취소하면 기존 키가 유지되는지 확인합니다. 재시작 후에도 확인합니다.
- Modex, PrismaUI, dMenu NG가 없는 구성에서도 일반 플레이와 메뉴 차단을 확인합니다.

## 전환 및 기름 보충

- 대장간과 잡화점에서 허리 랜턴과 기름을 확인합니다. 기존 세이브의 손 랜턴도 확인합니다.
- 왼손 장비 또는 양손 무기를 든 채 K로 전환합니다. 장비 해제와 걸쇠에서 들어 올리는 동작을 확인하고 다시 허리에 겁니다.
- 3인칭에서 손 랜턴을 들고 발도·납도와 전투 상태에서 각각 L을 눌러 오른손 동작과 불빛을 확인합니다. OAR 연결 상태, 횃불 자세와 무기 간섭을 확인합니다.
- 자동 보충을 끈 뒤 보충 키를 변경합니다. 꺼진 상태와 켜진 상태에서 점등 동작이 나오고 기름 한 개만 쓰는지 확인합니다. 가득 찬 상태와 기름이 없는 상태도 확인합니다.

## HUD 확인

1. 표시 모드를 항상 표시로 바꾸고 랜턴을 장착한다. 실내외 출입, 빠른 이동, 저장 불러오기 중 HUD가 사라지고 조작이 가능해지면 다시 표시되는지 확인한다.
2. 인벤토리, 지도, 대화, 거래, 콘솔, 즐겨찾기를 열어 본다. 대화 위에서 상점을 열고 상점만 닫으면 대화가 끝날 때까지 HUD가 숨겨져야 한다.
3. 일시정지를 해제하는 모드가 있으면 같은 순서를 반복한다. 랜턴 설정에서 미리보기를 켰을 때 다른 게임 메뉴가 열리면 미리보기도 숨겨져야 한다.
4. 스킨 세 종류와 점등 중 표시, 이벤트 표시, 숨김 설정을 확인한다. 메뉴가 닫혔다고 만료된 알림이 새로 시작되면 안 된다.

## 게임 확인 순서

| 조건 | 기대 결과 |
| --- | --- |
| 노르드형 소등 장착, 점등, 해제, 재장착 10회 | 종료나 중복 메시가 없어야 한다 |
| 3인칭에서 오른손 한손검 발도와 납도, 전투 진입 | 지붕과 몸체가 보이고 왼손 고정점이 손을 따라간다 |
| 카메라를 당겼다가 멀리 이동 | 일반 거리의 반투명과 카메라 근접 절단을 구분한다 |
| 투명화 효과 시작 및 종료 | 투명화 중 랜턴만 강제로 떠 보이지 않는다 |
| 걷기, 달리기, 급정지 | 지붕 고리가 핀에서 벗어나지 않고 본체가 흔들린다 |
| 불꽃 켜기와 끄기, 허리형 전환 | 불꽃, 광원, 연료가 일치한다 |

방패 위치를 바꾸는 모드가 있으면 같은 세이브와 위치에서 설정별로 비교한다. 발도 중 플레이어와 장비 전체가 투명해지는 경우에는 캐릭터 및 카메라 설정도 분리해서 확인한다. 이 패치는 전역 카메라 설정이나 다른 장비의 가시성을 변경하지 않는다.

## English

Test a folded-arm or hand-on-hip idle during equip, unequip, toggle, manual refill and transfer. Repeat across an idle change, a walking transition and a weapon draw. Watch for sudden elbow flips, unintended movement of the unused arm and a snap when the gesture ends. A sheathed right-side handoff uses both arms. Record the runtime, idle and torch replacers, mount and weapon state if the issue persists.

Check loading, fast travel, inventory, map and console with Always enabled. Close a barter window while dialogue remains open. The gauge should resume only after leaving dialogue. Repeat with unpaused menus and each skin.

Equip the unlit Nordic hand lantern and repeat light, extinguish and unequip cycles. Draw and sheathe a right-hand weapon in third person. Check near and normal camera distances, deliberate invisibility, rapid stops, the seven hand models and the three belt positions. The game checks are pending. The mock tests cover pose calculations and visibility rules, not Skyrim rendering or the actual physics solver.
