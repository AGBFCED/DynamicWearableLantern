# DynamicWearableLantern

**현재 테스트판: 0.6.2 / Skyrim SE 1.5.97**

- **종족 테마 랜턴 5종**: 던머 잿불, 알트머 태양잎, 드웨머 에테르 화로, 카짓 쌍월, 아르고니안 히스트 수액등. 기존 철제·노르딕 포함 총 7종.
- 0.6.2 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.6.2/IN_GAME_TEST_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 0.6.0 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/a79d2e6cc45fe69af011dd7d39b0f9e8bfa6fb28/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49721774696) · [메시와 ESP 빌드 도구](tools/checkpoint-0.6.0)
- [0.5.9 이전 테스트판 ZIP](dist/0.5.9/DWL_0.5.9_MO2.zip)은 비교용으로 남겨 둔다.
- 0.6.2 ZIP SHA-256: `5a67529bdb8a3253fe96bbcdc3d5e7c28a1e3b9d65ce2edaaa5eb8daa0b104c6`
- [0.6.1 신규 랜턴 장착/표시 수정](docs/0.6.1/IN_GAME_TEST_KO.md). DLL·ESP와 기존 두 랜턴은 그대로다. 파일과 기존 Windows 빌드를 검증했다. 장착, 조명, 상점/제작은 실제 게임에서 확인해야 한다.

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
