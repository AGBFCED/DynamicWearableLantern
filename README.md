# DynamicWearableLantern

**현재 테스트판: 0.7.4 / Skyrim SE 1.5.97**

- 노르딕 양끝 장식과 직사각 연료 채움 분리, 기름 아이콘 복원, 바닐라·커스텀 HUD 레이아웃 및 3인칭 손잡이 정렬 개선.
- 0.7.4 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.7.4/IN_GAME_TEST_KO.md) · [HUD 편집](docs/0.6.3/HUD_CUSTOM_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/60ad43e6c0680561105b2a4b2926c79780a6fa1c/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49762325217) · [검증·패키징](tools/checkpoint-0.7.4)
- ZIP SHA-256: `9d9eebb18d6d86d91a6f36bd76c0ec11fe956733d3af0c53e11331157ee17f93`
- 파일 및 Windows 빌드 검증 완료. 무기를 뽑을 때의 손 랜턴 투명화는 인게임 진단이 남아 있다.
- [0.5.9 비교용 ZIP](dist/0.5.9/DWL_0.5.9_MO2.zip).

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
