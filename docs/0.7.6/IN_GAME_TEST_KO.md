Dynamic Wearable Lantern 0.7.6 · Skyrim SE 1.5.97 · MO2

## 설치 / 기존 설정 복사
1. 게임을 종료하고 MO2의 기존 DWL 모드 또는 Overwrite에서 실제로 적용되던
   SKSE/Plugins/DWL.ini를 백업하세요.
2. MO2에서 이전 DWL과 별도 메시/불꽃 덮어쓰기를 끄고 0.7.6 ZIP만 활성화하세요.
3. 기존 설정을 옮길 때는 백업의 [Runtime] 항목을 새 DWL.ini의 해당 부분으로 복사하세요.
   HudStyle=2(이전 Custom)만 Vanilla로 읽힙니다. 기존 DWL_HUD.ini는 삭제할 필요가 없습니다.
4. 필수: SKSE64, SE용 Address Library, SKSE Menu Framework, Faster HDT-SMP.

## 0.7.6
- 연료 %는 바의 고정된 우측 끝 바로 위에 오른쪽 정렬. 아이콘은 유지.
- Vanilla는 기본 속성 게이지 느낌의 얇은 검은 홈, 은회색 테두리, 따뜻한 유색 채움.
  Nordic 외형은 그대로 두고 Custom 테마만 제거. 원본 HUD SWF는 덮어쓰지 않습니다.
- HUD While Lit: 랜턴이 켜져 있는 동안만 HUD가 상시 표시됩니다.
  기름이 없어 점등이 실패하면 화면에 "기름이 부족합니다."가 표시됩니다.
- 단축키, HUD, 장착 위치, 밝기/범위 등은 DWL.ini의 [Runtime]에 자동 저장.
  게임 재실행에 이 값을 읽고 세이브를 불러와도 설정을 다시 덮어쓰지 않습니다.
  연료량과 점등 여부만 세이브별 SKSE 데이터에서 읽습니다.
  세이브 시에도 남은 옵션 저장을 시도하고 실패 시 메뉴에 경고가 나옵니다.
- FSMP가 붙인 고리 본 이름도 인식해서 기존 손 맞춤을 적용합니다. 7종의 ESP/메시 연결 확인.
- 장비 모델이 일시적으로 사라져도 장비 해제로 처리해 불을 끄지 않습니다.
  실제 렌더링이 사라지는 원인은 별개이며 아직 확인되지 않았습니다.

## 근접 사라짐 확인
왼손 랜턴을 장착한 3인칭에서 SKSE Menu Framework > Lantern settings >
Record 12s camera trace를 누르고 메뉴를 닫으세요. 확대해서 랜턴이 사라졌다가
다시 보이게 축소하세요. 이후 Documents\My Games\Skyrim Special Edition\SKSE\DWL-camera.csv를 보내 주세요.
이 기록은 장착 모델 탈락, 화면 가림, 화면 밖 컬링, 고리 추적 여부를 구분합니다.
Windows 빌드와 파일 검증은 인게임 확인을 대체하지 않습니다.
