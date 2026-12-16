# DynamicWearableLantern

**현재 테스트판: 0.7.9 / Skyrim SE 1.5.97**

- 0.7.8 허리 걸쇠 2배·손 랜턴 하향·HUD 소등 시간 설정을 통합했다. 손 랜턴 본체와 고리는 별도 3인칭 렌더링 경로를 사용하며 불꽃·광원·연료는 유지한다.
- 0.7.9 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.7.9/IN_GAME_TEST_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/e4db0d90554086ea46701f10de0d7026acd90982/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49784968216) · [검증·패키징](tools/checkpoint-0.7.9)
- SHA-256: `73cf63020bb0dbf8fe05293ae0d565f5ca6d250c899dac7c163672fb61241415`
- Windows 빌드, 허리·손 위치 메시, 대체 모델 14개 및 장착 검증을 통과했다. 실제 발도·납도 가시성은 인게임 확인 전이다.

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
