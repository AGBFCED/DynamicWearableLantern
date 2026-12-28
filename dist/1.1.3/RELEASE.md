## 한국어

**Skyrim SE 1.5.97과 AE 1.6.1170**을 지원합니다. MO2에서 SkyrimSE.exe의 파일 버전과 일치하는 항목을 선택하세요.

### 1.1.3 변경 사항

- **로딩 후 HUD** — 기본 HUD가 보인 뒤 1.6초 기다렸다가 0.95초 동안 랜턴 HUD가 서서히 나타납니다. 일반 메뉴에서 게임으로 돌아올 때는 0.36초 동안 나타납니다. 바닐라, 노르딕, 커스텀 HUD에 모두 적용됩니다.
- **발도 중 손·허리 전환** — 오른쪽 뒤와 앞에서 랜턴을 꺼내거나 다시 걸 때 왼팔이 몸통을 가로지르는 현상을 줄였습니다. 왼팔 길이에 맞춰 손을 몸 앞으로 뻗고, 랜턴은 옆구리 바깥쪽을 돌아갑니다. 오른손은 무기 자세를 유지합니다.
- 납도 중 양손 전환, 왼쪽 앞 전환, 기존 단축키와 메뉴 입력 차단 기능을 유지했습니다. 새 선행 모드는 없습니다.

### 설치

| 현재 설치 상태 | MO2에서 설치할 파일 |
| --- | --- |
| 새 설치 또는 전체 교체 | **Dynamic_Wearable_Lantern_1.1.3_SE-AE_MO2_KO-EN.zip** |
| 정식 1.1.0~1.1.2 | **DWL_1.1.3_DLL_Update_SE-AE_MO2.zip** |
| 1.0.1 또는 구형 1.1 테스트판 | **DWL_1.1.3_Update_SE-AE_MO2_KO-EN.zip** |

위 세 파일 중 하나만 선택하세요. 업데이트는 기존 본편을 활성화한 채 MO2 왼쪽 목록에서 본편 아래에 놓으세요. 이전 DLL 전용 패치는 교체해도 됩니다. **1.1.3 SE HUD·전환 테스트 패치**를 이미 사용 중이면 동일한 DLL이므로 다시 설치할 필요가 없습니다. Amber와 Moon은 선택형 HUD 스킨입니다.

게임 버전에 맞는 SKSE64(SE 2.0.20 / AE 2.2.6), Address Library, FSMP, SKSE Menu Framework 3과 Open Animation Replacer 3.1.1이 필요합니다. [한국어 안내](https://github.com/AGBFCED/DynamicWearableLantern/blob/v1.1.3/docs/Readme_KO.txt)

별도 화면 효과가 기본 HUD보다 오래 암전을 유지하거나 두꺼운 갑옷을 사용하는 경우 표시 시점과 전환 간격이 달라질 수 있습니다. AE의 실제 게임 화면은 추가 확인이 필요합니다.

## English

**Skyrim SE 1.5.97 and AE 1.6.1170** are supported. Match SkyrimSE.exe when choosing a runtime in MO2.

- **HUD fade** — After loading, the lantern HUD waits 1.6 seconds once the game HUD is visible, then fades in over 0.95 seconds. Returning from ordinary menus uses a 0.36-second fade. All three HUD styles are supported.
- **Drawn weapon transfers** — Both directions now follow a curved path around the right hip. The left arm reaches in front of the torso to reduce clipping, while the right hand keeps its weapon pose. This applies to front-right and back-right mounts.
- Sheathed transfers, the front-left mount, key bindings and menu input blocking are unchanged.

Choose one archive from the table above. Use the full installer for new setups, **DLL_Update** for stable 1.1.0–1.1.2 or **Update** for 1.0.1 and older 1.1 test builds. Keep the base mod enabled and place updates below it in MO2. The 1.1.3 SE HUD and transfer test patch already contains this SE DLL. Amber and Moon are optional HUD skins.

Requires matching SKSE64 (SE 2.0.20 or AE 2.2.6), Address Library, FSMP, SKSE Menu Framework 3 and Open Animation Replacer 3.1.1. [English guide](https://github.com/AGBFCED/DynamicWearableLantern/blob/v1.1.3/docs/Readme_EN.txt)

Other screen effects can extend a blackout past the HUD delay. Bulky armor and custom poses may affect clearance. AE in-game visuals still need confirmation.
