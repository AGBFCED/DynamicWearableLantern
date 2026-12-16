# DynamicWearableLantern

**현재 테스트판: 0.7.5 / Skyrim SE 1.5.97**

- 노르딕 HUD 무채색 테두리·황금색 금속광, 세 HUD의 잔량 수치를 바 오른쪽으로 이동, 실제 손고리 접점 정렬, 랜턴 몸체 근접 페이드 방지 설정.
- 0.7.5 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.7.5/IN_GAME_TEST_KO.md) · [HUD 편집](docs/0.6.3/HUD_CUSTOM_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/5b7a578a394bb594d76af5980de31e236eced898/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49769886969) · [검증·패키징](tools/checkpoint-0.7.5)
- ZIP SHA-256: `c58b24fe8afc37cd0e0eeb9e9efbac19161585bd526e2b42f720c1b8bb0f3ad9`
- 파일 및 Windows 빌드 검증 완료. 3인칭 실제 손 접점과 근접 가시성은 인게임 확인 전이다.
- [0.5.9 비교용 ZIP](dist/0.5.9/DWL_0.5.9_MO2.zip).

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
