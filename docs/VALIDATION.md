# DWL 0.5.6 검증 기록

- 소스: `ed04530e9545f1094815e2b35a715f7d1ac797fd`
- [GitHub Actions #49547040493](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49547040493): Windows 빌드 성공.
- 아카이브: `DWL_0.5.6_EmbeddedFlameVisibility_MO2.zip`, 2,438,666바이트.
- SHA-256: `c0b342d1810244261702e8fdca9bcf6b606ed373bc2418cace614550c4dfb7ad`
- DLL SHA-256: `56a4d507471e0e3e5b8759b838aa6ade0acf9dbcdfeb47a391d8aacec76f5d12`
- [자동 패키지 메타데이터](../dist/0.5.6/BUILD-VALIDATION.json)

## 확인한 것

- 설치 ZIP 무결성, 고정된 ESPFE 레코드·기존 아이템 ID, 이전 OFF 메시 보존.
- ON 메시 여섯 개의 NIF 재로딩. 내장 코어/아틀라스가 랜턴 몸통과 같은 단일 SMP 본과 슬롯 55을 사용합니다.
- Windows DLL의 빌드·패키징 및 로컬 C++ 모의 테스트: 실제 Biped 파트/장착 트리에서의 불꽃 찾기, 새 메시 표시 전환, 이전 메시 검출, 광원 위치 대체 경로, 연료·HUD·한 손 모션 로직.
- 별도 런타임 불꽃 NIF 생성을 포함하지 않습니다.

## 확인하지 못한 것

- 0.5.6의 실제 게임 내 불꽃 표시·아틀라스 재생.
- 실제 플레이 중 여섯 착용 위치에서의 장시간 SMP·광원 동작과 각 모션, 상점 초기화 시점. 위 테스트는 이 항목들을 게임에서 확인한 것으로 보지 않습니다.
