# DynamicWearableLantern

**현재 테스트판: 0.5.8 / Skyrim SE 1.5.97**

- [MO2 설치 ZIP](dist/0.5.8/DWL_0.5.8_ENBFlame_HipFit_LiveMenu_MO2.zip) · [개발 기록](CHANGELOG.md) · [다음 작업 체크리스트](TODO.md)
- [0.5.8 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/f5fffad131fc552d1d91796468ad671a2fbc1ea7/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49564419996)
- **알려진 문제:** 이미 착용 중인 랜턴은 앞/뒤 프리셋을 바꿔도 즉시 이동하지 않을 수 있다. 후속 수정 1순위다.
- MO2에서 이전 DWL·별도 불꽃 오버레이를 끄고 새 ZIP으로 교체한다. SKSE64, Address Library, 호환 SKSE Menu Framework와 Faster HDT-SMP가 필요하다. 기존 설정을 유지하려면 이전 `DWL.ini`의 `[Runtime]` 항목을 보존한다.

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
