# DynamicWearableLantern

**현재 테스트판: 0.7.2 / Skyrim SE 1.5.97**

- 허리 랜턴 7종의 돌출 막대 제거, 투명한 소모 영역과 독립 가로·높이 설정, 왼손 횃불형 자세와 오른손 점등·소등.
- 0.7.2 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.7.2/IN_GAME_TEST_KO.md) · [HUD 편집](docs/0.6.3/HUD_CUSTOM_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/34c6754764205101ff67e8b5f7781373784f8247/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49753554728) · [에셋·ESP 도구](tools/checkpoint-0.7.2)
- ZIP SHA-256: `5cc8879f4fbea65a02a434d762b2c4230528e10d9bda509f1aa0f77999d5ef92`
- 파일 및 Windows 빌드 검증 완료. 3인칭 근거리 가시성은 미해결이며, 인게임 확인과 카메라 진단이 남아 있다.
- [0.5.9 비교용 ZIP](dist/0.5.9/DWL_0.5.9_MO2.zip).

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
