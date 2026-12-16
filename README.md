# DynamicWearableLantern

**현재 테스트판: 0.7.1 / Skyrim SE 1.5.97**

- 허리 장착 랜턴 7종의 돌출 고리 제거, 회색 Nordic HUD와 개별 크기·표시 옵션, 왼손 횃불형 3인칭 시험판.
- 0.7.1 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.7.1/IN_GAME_TEST_KO.md) · [HUD 편집](docs/0.6.3/HUD_CUSTOM_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/2db95db4c63ccbebc1b42c991831393fe2745370/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49745239100) · [에셋·ESP 도구](tools/checkpoint-0.7.1)
- ZIP SHA-256: `f83181439565a3defeaa79c9df9bbe4d378f5840583e730175c3be89d991c800`
- 파일 및 Windows 빌드 검증 완료. 렌더링·판매 및 HUD 페이드는 인게임 재확인 전이다.
- [0.5.9 비교용 ZIP](dist/0.5.9/DWL_0.5.9_MO2.zip).

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
