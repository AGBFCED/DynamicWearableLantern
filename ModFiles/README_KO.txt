DWL 0.4.3 / Skyrim SE 1.5.97 / MO2

이전 DWL과 별도 DWL용 Light Placer 설정을 끈 다음 이 ZIP으로 교체하세요.
필수: SKSE64 2.0.20, 1.5.97용 Address Library, 호환 SKSE Menu Framework 3.x 및 Faster HDT-SMP.
DWL 광원에는 Light Placer가 필요하지 않습니다. 다른 모드가 쓰는 Light Placer는 제거할 필요 없습니다.
기존 SKSE/Plugins/DWL.ini의 [Runtime] 섹션은 새 INI에 복사하면 기존 키·위치·연료 설정을 가져올 수 있습니다.
랜턴·기름 FormID와 슬롯 55는 그대로고, 연료는 SKSE 동반 저장 파일에서 읽습니다.

키 / 위치
- SKSE Menu Framework > Dynamic Wearable Lantern > Lantern settings.
- 'Rebind toggle key'를 누른 뒤 원하는 키를 누르면 바로 저장됩니다. Esc로 취소합니다.
  메뉴 자체를 여는 키는 변경하지 않습니다. 게임 및 다른 모드에 이미 지정된 키는 피하는 편이 좋습니다.
- 키 캡처가 막히는 구버전에서 'Toggle key (DX code / fallback)'에 숫자를 넣고 Enter로 적용할 수 있습니다.
- Save 버튼은 없습니다. 장착 위치는 메뉴를 닫으면 안전한 시점에 자동 갱신됩니다.

연료 HUD
- HUD Always / HUD Events / HUD Off. 이벤트 모드는 장착·연료 보충·점등·소등 때 남은 연료(%)와 ON/OFF를 표시합니다.
- HUD horizontal position / HUD vertical position으로 화면 위치를 조절합니다. 조절 시 미리보기가 켜집니다.
- 기본 5초이며 Event HUD duration에서 바꿀 수 있습니다.

물리
- 기존 여섯 메시와 광원 좌표를 보존했습니다. 흔들림 제한을 피치·롤 ±4.3°, 요 ±1.4°로 줄이고 감쇠를 강화했습니다.
- 큰 흔들림에 의한 관통을 줄이는 방식이며, 팔·몸과의 충돌 판정을 추가한 것은 아닙니다.
  기존 장비나 체형에 따라 정지 자세나 특정 모션에서 겹침이 남을 수 있습니다.
- Windows DLL 빌드·상태 로직·파일을 검증했습니다. 이번 빌드의 키 캡처, HUD, 팔과 몸 겹침은 인게임 미검증입니다.
