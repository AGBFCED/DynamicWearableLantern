DWL 0.4.1 광원 + 고리 물리 업데이트 / Skyrim SE 1.5.97 / MO2

이전 DWL과 별도 DWL 광원 시험 모드를 끈 다음 이 ZIP으로 교체하세요.
기존의 랜턴과 전용 기름 FormID, 슬롯 55, 저장된 연료와 설정은 유지합니다.
요구 사항:
- SKSE64 2.0.20, SE 1.5.97용 Address Library 및 호환 SKSE Menu Framework 3.x
- 광원: Light Placer 5.2.0 설치 시 SE 1.5.97 선택.
  https://www.nexusmods.com/skyrimspecialedition/mods/127557?tab=files
- 고리 물리: Faster HDT-SMP 설치 시 SE 1.5.97 선택 (기존 호환 설치로 충분).
  https://www.nexusmods.com/skyrimspecialedition/mods/57339
  이 ZIP에 Light Placer/FSMP 자체는 들어 있지 않습니다.

한 랜턴을 장착하고 기본 L로 점등/소등합니다. SKSE Menu Framework에서 위치나 키를 바꾼 뒤
Save / Apply after closing menu를 눌러 닫으세요. 기본 HUD는 장착·보충 때만 나오며 설정 가능.
전용 Lantern Oil은 대장간에서 드워븐 오일 1개로 2개 제작합니다.

광원: 3인칭에선 플레이어와 함께 움직이는 광원이 세 위치 각각에 붙도록 변경했습니다.
1인칭은 지원하지 않으며 광원이 SMP로 움직이는 랜턴의 몸통을 미세하게 따라 흔들리지는 않습니다.
조명이 없으면 메뉴의 Light Placer DLL 상태를 확인하고, 모드가 로드됐으면
Documents\My Games\Skyrim Special Edition\SKSE\po3_LightPlacer.log를 확인하세요.

물리: 세 위치의 ON/OFF 여섯 메시를 모두 고리 고정점과 흔들리는 본체로 나눴습니다.
과도한 회전을 막는 각도 제한을 두었고 캐릭터 몸과의 충돌, 장착/점등 애니메이션은 포함되지 않습니다.
DLL 빌드, 메시 및 XML 파싱과 본 가중치, 광원 설정을 검증했습니다. 인게임 동작은 아직 확인하지 않았습니다.
