# DynamicWearableLantern

**현재 테스트판: 0.7.7 / Skyrim SE 1.5.97**

- 소등 HUD 1.7초 페이드, 7종 손 랜턴 몸체 하향·허리 걸쇠 연장, 점등·소등 동작 완화.
- 0.7.7 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.7.7/IN_GAME_TEST_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/d37a1be56207885962e900658648996da9f2f4ee/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49776463443) · [검증·패키징](tools/checkpoint-0.7.7)
- SHA-256: `3fe8c0734ef7b73ff2b8fad07d8b834a7f69b146847fe483e5b3b4ab9f445812`
- Windows와 56개 착용 메시 검증 완료. 발도 시 손 랜턴 가시성은 인게임 확인 전이다.

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
