# DynamicWearableLantern

**현재 테스트판: 0.8.0 / Skyrim SE 1.5.97**

- 손 랜턴 본체, 기존 불꽃, 광원이 같은 HDT-SMP 샘플 좌표를 사용한다. HUD 수동 소등 속도가 기존 이벤트 설정에 선형으로 연동되며 잔량 %가 조금 왼쪽으로 이동했다.
- 0.8.0 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.8.0/IN_GAME_TEST_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/890ce4fae1a456fc2a8815b247cc3f41e7a55c86/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49787898560) · [검증·패키징](tools/checkpoint-0.8.0)
- SHA-256: `ec9554528a804995840fed0df279765ddc1a6a6085177ac541bde87583787869`
- Windows 빌드, 7종 불꽃 위치·재질과 HUD를 검증했다. SMP 움직임과 발도 재현은 인게임 확인 전이다.

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
