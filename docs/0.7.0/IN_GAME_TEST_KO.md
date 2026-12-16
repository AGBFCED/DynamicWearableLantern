# 0.7.0 인게임 확인

Dynamic Wearable Lantern 0.7.0 테스트판
Skyrim SE 1.5.97 · Mod Organizer 2

게임을 끈 뒤 MO2에서 이전 DWL과 별도 랜턴 메시 덮어쓰기를 끄고 이 ZIP을 활성화하세요.

- 장착 중 위치를 바꿀 때 기존 랜턴 메시도 새 슬롯 방향으로 회전합니다. 오른쪽 앞·뒤의 기본 본체 각도는 유지했습니다.
- 7종의 벨트 훅은 허리 안쪽으로 약 1.5게임 유닛 더 휘었습니다. 의상에 훅 끝이 일부 들어갈 수 있습니다.
- SKSE Menu Framework > Dynamic Wearable Lantern > Lantern settings에서 바닐라풍(Vanilla), 노르딕풍(Nordic), 기존 커스텀(Custom) HUD를 선택할 수 있습니다. 기본은 Vanilla입니다.
- Nordic은 주신 HUD의 사선 끝, 얇은 은회색 테두리, 반투명 검정 바탕을 참고해 만든 별도 연료 표시입니다. 바닐라 게임이나 다른 HUD 모드의 hudmenu.swf를 덮어쓰지 않습니다.
- 커스텀을 고르면 기존 DWL_HUD.ini 설정을 사용합니다. 두 프리셋에서도 해당 파일의 크기 배율, 제목, ON/OFF 문구가 적용됩니다. HUD 위치와 표시 모드, 저연료 이벤트, 페이드는 유지했습니다.
- HUD 도형·연료 경계값, 착용 메시 42개, 장착 전환 방향, Windows DLL과 압축 검증을 마쳤습니다. 인게임 재시험 전입니다.

확인 순서: 장착 중 오른쪽 앞 → 왼쪽 앞을 테스트하세요. 이어 Lantern settings에서 Vanilla/Nordic을 전환해 보세요.
SKSE 메뉴가 게임을 정지시키면 메뉴를 닫거나 Resume Game을 눌러 장착 위치 변경을 진행하세요.
