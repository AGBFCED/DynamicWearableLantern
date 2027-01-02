## 한국어

**3인칭 랜턴 동작 중 커스텀 대기 모션과 겹쳐 팔이 튀거나 손목이 비틀리는 문제를 줄였습니다.** v1.1.3 기반 버그 수정판입니다.

- 장착·해제, 점등·소등, 수동 기름 보충, 허리와 왼손 사이의 전환에 적용됩니다.
- 동작을 시작할 때 사용하는 팔의 자세를 한 번 읽고, 위팔·아래팔·손목에 랜턴 동작을 우선 적용합니다. 동작을 마치면 현재 자세로 부드럽게 돌아갑니다.
- 몸통, 다리와 동작에 쓰지 않는 팔은 기존 모션을 따릅니다. 양손으로 넘길 때는 두 팔이 각자의 동작을 마치는 시점에 맞춰 복귀합니다.
- 새로운 선행 모드는 없습니다. 1.1.3.1 Arm Priority Test와 같은 DLL을 사용합니다. 이 테스트 패치를 이미 사용 중이라면 다시 설치할 필요가 없습니다.

### MO2 설치

| 사용 중인 버전 | 아래에서 하나만 선택하세요 |
| --- | --- |
| 정식 1.1.0~1.1.3 | **DWL_1.1.3.1_DLL_Update_SE-AE_MO2.zip** |
| 새 설치 또는 전체 교체 | **Dynamic_Wearable_Lantern_1.1.3.1_SE-AE_MO2_KO-EN.zip** |
| 1.0.1 또는 구형 1.1 테스트판 | **DWL_1.1.3.1_Update_SE-AE_MO2_KO-EN.zip** |

게임을 종료하고 SkyrimSE.exe 버전에 맞는 항목을 선택하세요. 업데이트는 기존 본편을 켜 둔 채 MO2 왼쪽 목록에서 본편 아래에 놓으세요. DLL 업데이트는 기존 ESP와 설정을 유지합니다. Amber와 Moon은 선택형 HUD 스킨입니다.

**지원 환경**은 SE 1.5.97(SKSE64 2.0.20)과 AE 1.6.1170(SKSE64 2.2.6)입니다. 게임에 맞는 Address Library, FSMP, SKSE Menu Framework 3과 Open Animation Replacer 3.1.1이 필요합니다.

두 버전의 Windows 빌드와 모의 골격 테스트를 통과했습니다. 실제 게임에서의 결과는 대기 모션, 체형과 갑옷에 따라 다를 수 있습니다. [한국어 안내](https://github.com/AGBFCED/DynamicWearableLantern/blob/v1.1.3.1/docs/Readme_KO.txt)

## English

**This hotfix reduces arm snaps and wrist twisting when a custom idle overlaps a third-person lantern gesture.**

- Equip, unequip, toggle, manual refill and hand-to-belt transfers start from the arm pose at the beginning of the gesture. The participating joints follow the lantern movement and ease back to the current animation.
- The torso, legs and unused arm keep their existing animations. During a two-handed pass, each arm returns as its part of the gesture ends.
- The DLLs are identical to the 1.1.3.1 Arm Priority Test. If that patch is active, no reinstall is necessary.

Choose one installer from the table. Use **DLL_Update** for stable 1.1.0–1.1.3, the **full installer** for a new setup or **Update** for 1.0.1 and earlier 1.1 test builds. Keep the base mod enabled and place updates below it in MO2. The DLL update preserves the ESP and settings. Amber and Moon are optional HUD skins.

Supports SE 1.5.97 with SKSE64 2.0.20 and AE 1.6.1170 with SKSE64 2.2.6. Requirements remain Address Library, FSMP, SKSE Menu Framework 3 and Open Animation Replacer 3.1.1.

Windows builds and simulated skeleton tests passed for both runtimes. In-game results with individual idle mods, armor and body shapes still need confirmation. [English guide](https://github.com/AGBFCED/DynamicWearableLantern/blob/v1.1.3.1/docs/Readme_EN.txt)
