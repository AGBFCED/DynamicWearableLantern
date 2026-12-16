DWL HUD 테마 편집
================
MO2 왼쪽 모드 목록에서 DWL을 우클릭해 폴더를 열고
SKSE/Plugins/DWL_HUD.ini를 메모장 등으로 엽니다.
테마를 배포할 때는 위 경로의 INI 하나만 별도 MO2 모드에 넣고 DWL보다 아래에 두면 됩니다.

[HUD] 아래의 값을 수정하고 UTF-8로 저장합니다. DWL의 Lantern settings → Reload HUD style.
게임 재시작은 필요 없습니다. 테마 파일이 없거나 읽을 수 없으면 기본 HUD가 사용됩니다.
실제 화면 위치는 기존 SKSE 메뉴의 Hud X / Hud Y 설정을 그대로 씁니다.

치수: Width, Height, Scale, Padding, Radius, Border,
      BarY, BarHeight, BarRadius, TextY.
표시: Icon=1(작은 랜턴 아이콘), ShowText=0(텍스트 숨김), Title, OnLabel, OffLabel.
색상: Background, Frame, Track, Fill, WarningFill, TextColor.
색상은 #RRGGBB 또는 #RRGGBBAA. 끝 두 자리는 투명도. FF는 불투명, 00은 투명입니다.
글자는 사용 중인 SKSE Menu Framework 폰트에 해당 글꼴이 있을 때 표시됩니다.

간단한 황동 테마 예시 (다른 키는 기본값):
[HUD]
Width=220
Height=45
Border=1
Icon=1
Title=Oil
Background=#151211E0
Frame=#AD8656FF
Fill=#E3B367FF
