# Dynamic Wearable Lantern 1.1.3.1

[GitHub Releases](https://github.com/AGBFCED/DynamicWearableLantern/releases) · [한국어 안내](docs/Readme_KO.txt) · [English guide](docs/Readme_EN.txt) · [변경 기록](CHANGELOG.md)

| SkyrimSE.exe | SKSE64 | Address Library |
| --- | --- | --- |
| Skyrim SE 1.5.97 | 2.0.20 | SE |
| Skyrim AE 1.6.1170 | 2.2.6 | AE |

## 한국어

3인칭에서 랜턴 조작에 쓰는 팔 관절에만 랜턴 동작을 우선 적용합니다. 장착·해제, 점등·소등, 수동 기름 보충과 허리 ↔ 손 전환에 적용됩니다. 손을 뻗을 때는 시작 자세를 기준으로 삼고, 손을 뗄 때는 그때의 대기·이동 자세로 돌아갑니다. 동작 도중 대기 모션이 바뀌면서 팔이 튀거나 뒤틀리는 현상을 줄이기 위한 변경입니다.

1.1.3.1 Arm Priority Test를 이미 사용 중이라면 DLL이 같으므로 다시 설치할 필요가 없습니다. 대기 모션이나 횃불 모션을 바꾸는 모드와의 조합은 게임에서 확인해 주세요.

### 주요 기능

로딩이 끝나고 기본 HUD가 보이면 1.6초 기다린 뒤 랜턴 HUD가 0.95초에 걸쳐 나타납니다. 일반 메뉴를 닫으면 0.36초 동안 서서히 나타납니다. 바닐라, 노르딕, 커스텀 스킨에 모두 적용됩니다.

무기를 뽑고 오른쪽 허리에서 랜턴을 꺼내거나 다시 걸 때 왼팔이 몸 앞에서 움직이고 랜턴은 옆구리 바깥쪽을 돌아갑니다. 오른손은 무기 자세를 유지합니다. 오른쪽 앞과 뒤에 모두 적용됩니다.

인벤토리, 마법 메뉴, 콘솔, Modex 등에서 검색하거나 메뉴를 조작할 때 점등·소등, 손과 허리 전환, 수동 보충 단축키가 작동하지 않습니다. 메뉴를 닫은 뒤 새로 누른 키만 처리합니다.

키 변경 중 Esc로 선택한 단축키를 해제합니다. 취소를 누르면 기존 키를 유지합니다.

랜턴 한 개를 허리에 걸거나 손에 들 수 있습니다. 대장간과 잡화상인에게서는 허리 랜턴 7종과 기름을 구할 수 있습니다. 기존 손 랜턴은 세이브 호환을 위해 유지했습니다.

- **K**로 허리와 왼손 사이를 전환합니다. 손으로 옮길 때 방패나 양손 무기 등 충돌하는 장비를 먼저 해제합니다. 해제한 장비는 자동으로 다시 장착되지 않습니다.
- **L**로 전투 중에도 불을 켜고 끕니다. 손 랜턴은 3인칭 횃불 자세를 사용하고 오른손으로 불을 조작합니다.
- 자동 보충을 끄면 **`]`** 키로 기름 한 개를 보충합니다. 점등 동작을 사용하고 불의 상태는 유지합니다. 키는 SKSE 메뉴에서 바꿀 수 있습니다.

**필수 모드**는 게임 버전에 맞는 SKSE64, Address Library, FSMP, SKSE Menu Framework 3과 [Open Animation Replacer 3.1.1](https://www.nexusmods.com/skyrimspecialedition/mods/92109)입니다.

**MO2 설치** 시 SE 1.5.97 또는 AE 1.6.1170을 선택하세요. DLL 전용 업데이트는 기존 언어를 유지합니다.

- 정식 1.1.0~1.1.3 사용자는 기존 모드를 켜 두고 **DWL_1.1.3.1_DLL_Update**를 아래에 배치하세요. 이전 DLL 패치는 꺼도 됩니다.
- 새 설치는 **Dynamic_Wearable_Lantern_1.1.3.1** 통합본을 사용하세요.
- 1.0.1 또는 구형 1.1 테스트판 사용자는 기존 설치를 유지하고 **DWL_1.1.3.1_Update**를 아래에 배치하세요. 기존 DWL.ini는 유지됩니다. 정식 1.1.3.1에 1.1.4 테스트판 기능이 포함되어 있어 MO2의 버전 표시가 낮아질 수 있습니다.
- Amber와 Moon은 선택 사항입니다. 커스텀 HUD의 기본 스킨은 Amber입니다.

## English

In third person, lantern gestures take priority only on the arm joints they use. Each reach starts from the pose at the beginning of the gesture and blends back into the current idle or movement as the hand releases. This reduces abrupt arm twists when a custom idle changes during equip, unequip, lighting, refilling or transfer.

If you already use 1.1.3.1 Arm Priority Test, you have the same DLL and can skip this update. Check your particular idle and torch animation replacements in game.

### Features

After a load, the lantern HUD waits 1.6 seconds once the game HUD is visible, then fades in over 0.95 seconds. It fades back in over 0.36 seconds after ordinary menus. This applies to Vanilla, Nordic and custom skins.

With a weapon drawn, the left arm stays in front of the torso while the lantern travels around the outside of the right hip in both directions. The right hand keeps its weapon pose. This applies to both front-right and back-right mounts.

Lantern toggling, carry switching and manual refills ignore shortcuts in menus and search fields, including Inventory, Magic, Console and Modex. Press the key again after returning to gameplay.

Press Esc while rebinding to clear the selected shortcut. Click Cancel to keep it.

Use **K** to move a lantern between your belt and left hand, and **L** to switch the light in or out of combat. With automatic refills disabled, **`]`** uses one oil without changing the light state. All three keys are configurable. Taking the lantern clears conflicting equipment and leaves it unequipped. Existing hand lantern IDs remain compatible with old saves.

Install matching SKSE64, Address Library, FSMP, SKSE Menu Framework 3 and Open Animation Replacer 3.1.1. Choose SE 1.5.97 or AE 1.6.1170 in MO2 and select your language when prompted. Use the full installer for a new setup. For stable 1.1.0–1.1.3, place **DLL_Update** below your existing installation in MO2. For 1.0.1 or a legacy 1.1 test build, use **Update** instead. Both updates preserve DWL.ini. Stable 1.1.3.1 includes the features of test build 1.1.4. Amber and Moon are optional HUD skins.

[HUD 제작 안내](HUD_KO.txt) · [Custom HUD](HUD_EN.txt) · [게임 확인 항목](docs/native/TEST.md)

## Building on Windows

Use an x64 Visual Studio 2022 Native Tools prompt with Python, CMake and Ninja. Run these commands from the repository root.

~~~bat
python tools\fetch_deps.py
tools\build_skins.cmd
Tests\run.cmd
python tools\build.py
python tools\package.py dist\1.0.1\Dynamic_Wearable_Lantern_1.0.1_SE-AE_MO2_KO-EN.zip packages
python Tests\test_unified.py packages
~~~

The packager uses the previous full 1.0.1 release as the base for the shared assets. The OAR conditions API is included under [Source/OAR](Source/OAR/NOTICE.txt). The runtime is installed separately. [Optional UI integrations](Source/UI/NOTICE.txt) do not require any additional mods. Local tests cover DLL metadata, arm poses, fuel and installer contents. Verify in-game rendering and physics on your setup.
