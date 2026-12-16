# DynamicWearableLantern

**현재 테스트판: 0.8.1 / Skyrim SE 1.5.97**

- 잡화상인 기름 3~10개·랜턴 14종 중 1~3종 무작위 재입고, 손 랜턴 본체의 실제 HDT-SMP 본 연결, 허리 걸쇠의 허리띠 도달 범위 연장.
- 0.8.1 한영 MO2 설치본은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [한국어 설치·검증](docs/0.8.1/IN_GAME_TEST_KO.md) · [English instructions](docs/0.8.1/IN_GAME_TEST_EN.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/eb0ab61c5291a811bfeb6b3c608196f62b73e233/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49791036610) · [검증·패키징](tools/checkpoint-0.8.1)
- SHA-256: `f57b5776786409c482a0b378a6ee30875bfe7c8d94db458a3aa5fa3cb24f09b6`
- Windows 빌드, FOMOD 7z 왕복, 재입고 분기 3,752개와 영문·한글 게임 데이터 연결 확인. 실제 상점·장착·HDT 동작은 인게임 확인 전이다.

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
