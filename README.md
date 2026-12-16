# DynamicWearableLantern

**현재 테스트판: 0.7.0 / Skyrim SE 1.5.97**

- 각진 사각형으로 다시 만든 **노드 매듭등**과 **제국군 순찰등**을 포함한 랜턴 7종의 실시간 장착 방향 보정, 안쪽으로 더 휜 벨트 훅, 바닐라풍·노르딕풍 연료 HUD, HUD 테마 편집 및 연료 30% 경고.
- 0.7.0 MO2 ZIP은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [설치·인게임 확인](docs/0.7.0/IN_GAME_TEST_KO.md) · [HUD 편집](docs/0.6.3/HUD_CUSTOM_KO.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [실제 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/c935ae02d54d335f9e72ac3155350e4ecf1f6181/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49741412588) · [에셋·ESP 도구](tools/checkpoint-0.7.0)
- ZIP SHA-256: `8da2dd3fb7c1000ff0f531715c32aa871d2d683923cdf7798aced27ff05e9548`
- 파일 및 Windows 빌드 검증 완료. 렌더링·판매 및 HUD 페이드는 인게임 재확인 전이다.
- [0.5.9 비교용 ZIP](dist/0.5.9/DWL_0.5.9_MO2.zip).

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
