# DynamicWearableLantern

**현재 테스트판: 0.7.6 / Skyrim SE 1.5.97**

- HUD 수치는 오른쪽 위, 바닐라풍과 노르딕만 유지. 점등 중에만 HUD 표시 및 기름 부족 알림, FSMP 손고리 이름 보정.
- 0.7.6 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·설정 유지·인게임 확인](docs/0.7.6/IN_GAME_TEST_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/f23e95d88128f37a578859732cd44d9d970919a9/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49773438254) · [검증·패키징](tools/checkpoint-0.7.6)
- ZIP SHA-256: `837771c9b3c675c68b0dfa7abd289602e45654e8f38134bce17b6fb399f1a85f`
- 빌드, HUD 및 설정 테스트, 7종 손 랜턴 연결 검증 완료. 실제 3인칭 근접 가시성은 로그 확인 필요.
- [0.5.9 비교용 ZIP](dist/0.5.9/DWL_0.5.9_MO2.zip).

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
