# DynamicWearableLantern

**현재 테스트판: 0.7.3 / Skyrim SE 1.5.97**

- 고정 육각형 노르딕 HUD와 노란 게이지, 왼손 고리 장착점과 아래로 매달리는 기본 자세, 오른팔 점등·소등 경로 개선.
- 0.7.3 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.7.3/IN_GAME_TEST_KO.md) · [HUD 편집](docs/0.6.3/HUD_CUSTOM_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/7a60d16b2ce74fa546e103df924f424593abcfdd/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49759171733) · [에셋·ESP 도구](tools/checkpoint-0.7.3)
- ZIP SHA-256: `4dff37cb4aff73784364cb64f8badf42263c88cd8d2b7549a9f67ce94aae7832`
- 파일 및 Windows 빌드 검증 완료. 무기를 뽑을 때의 손 랜턴 투명화는 인게임 진단이 남아 있다.
- [0.5.9 비교용 ZIP](dist/0.5.9/DWL_0.5.9_MO2.zip).

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
