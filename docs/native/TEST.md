# V3.4 · Skyrim SE 1.5.97

## 설치 및 복구

1. 게임을 종료한다. Dynamic Wearable Lantern 0.8.1 Height Fit, 선택한 언어, SKSE, Address Library 및 FSMP를 유지한다.
2. 구버전 DWL 패치를 비활성화한다. 새 ZIP을 MO2의 별도 모드로 설치하고 왼쪽 목록에서 본편 아래에 놓는다.
3. 새 모드가 DWL.dll, DWL_Held.xml, 손 랜턴 7개와 허리 랜턴 42개를 제공하는지 확인한다. 추가 장비, 의상, Papyrus 스크립트 및 ESP는 필요 없다.
4. 복구하려면 게임 종료 후 패치 전체를 끈다. 이전 버전으로 돌아가려면 해당 패치 하나만 다시 활성화한다.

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

Install over 0.8.1 Height Fit with the game closed. Keep your language selection and FSMP enabled. Disable all older DWL overlays. Install the entire ZIP in MO2 at higher priority than the base mod. Restart through SKSE. Disable the whole overlay to roll back.

Equip the unlit Nordic hand lantern and repeat light, extinguish and unequip cycles. Draw and sheathe a right-hand weapon in third person. Check near and normal camera distances, deliberate invisibility, rapid stops, the seven hand models and the three belt positions. The game checks are pending. The mock tests cover pose calculations and visibility rules, not Skyrim rendering or the actual physics solver.
