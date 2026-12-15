# Dynamic Wearable Lantern

Skyrim Special Edition **1.5.97**용 착용형 랜턴 모드. 현재 작업 버전은 **0.5.6 개발판**입니다.

- [0.5.6 MO2 설치 ZIP](dist/0.5.6/DWL_0.5.6_EmbeddedFlameVisibility_MO2.zip)
- [현재 구현·미확인 사항](docs/STATUS.md) · [버전별 변경 내역](CHANGELOG.md)
- [검증 결과](docs/VALIDATION.md) · [소스](Source/) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49547040493)

## 설치

이전 DWL 버전을 MO2에서 끄고 ZIP 전체를 새 모드로 설치합니다. 기존 런타임 설정을 유지하려면 전에 쓰던 `SKSE/Plugins/DWL.ini`의 `[Runtime]` 섹션을 복사합니다. 0.4.7 이하에서 처음 ESPFE 버전으로 넘어오는 경우에는 플레이 중인 저장을 백업하고 복사본에서 먼저 확인하세요.

기본 요구 사항: SKSE64 2.0.20, 1.5.97용 Address Library, SKSE Menu Framework 3.x 호환 빌드, Faster HDT-SMP. DWL의 한 손 동작에 Pandora나 OAR가 필요하지 않으며, 광원에 Light Placer나 ENB 전용 추가 광원이 필요하지 않습니다.

## 구현 개요

- 기존 철제 랜턴과 북유럽 랜턴, 착용 위치 세 가지, SMP 흔들림.
- 기름·자동 리필·게이지 설정, 조건을 충족하는 잡화상 재고와 기본 가치 10골드.
- 점등·소등 사운드, 밝기·거리·저연료 감광이 있는 자체 광원.
- 3인칭 한 손 모션: 장착·해제·점등·소등. 반대 팔과 하체의 기본 동작은 교체하지 않습니다.
- 불꽃은 모델 안에 있습니다. 0.5.6은 불꽃이 든 착용 메시를 유지한 채, 점등 상태에 맞춰 불꽃 부분만 표시하거나 숨깁니다. 별도 시각 효과를 생성하지 않습니다.

**현재 상태:** Windows DLL과 메시·모의 테스트는 통과했습니다. 0.5.5에서는 사용자 게임에서 내장 불꽃이 표시되지 않았습니다. 0.5.6에서 이를 수정했지만 그 버전의 실제 게임 화면 확인은 아직 없습니다.
