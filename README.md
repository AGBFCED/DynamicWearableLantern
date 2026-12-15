# DynamicWearableLantern

> **현재 개발판: 0.5.6.** [개발 브랜치](https://github.com/Hantoosa/DynamicWearableLantern/tree/dwl-integrated) · [MO2 설치 ZIP](https://github.com/Hantoosa/DynamicWearableLantern/blob/dwl-integrated/dist/0.5.6/DWL_0.5.6_EmbeddedFlameVisibility_MO2.zip) · [진행 상태](https://github.com/Hantoosa/DynamicWearableLantern/blob/dwl-integrated/docs/STATUS.md)
>
> 0.5.6은 빌드·메시 검증을 마쳤으며 실제 게임의 불꽃 표시는 아직 확인하지 못했습니다. 아래는 `main`에 보존된 초기 DLL 시험판 안내입니다.

## 초기 DLL 시험판 안내

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.
