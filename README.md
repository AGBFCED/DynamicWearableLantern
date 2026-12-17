# Dynamic Wearable Lantern

**1.0.1 · Skyrim SE 1.5.97 / AE 1.6.1170 · 한국어 / English**

[정식 버전 다운로드 · Releases](https://github.com/AGBFCED/DynamicWearableLantern/releases) · [변경 기록](CHANGELOG.md) · [게임 확인 항목](docs/native/TEST.md)

제국군부터 아르고니안까지 7가지 디자인의 랜턴을 손에 들거나 허리에 찰 수 있습니다. 대장간에서 제작하거나 잡화상인에게 구입한 뒤, 장착하고 **L** 키로 불을 켜거나 끄세요.

전투 중에도 손·허리 랜턴을 단축키로 켜고 끌 수 있습니다. 전투 중에는 팔 동작을 생략하고 불빛과 효과음만 전환합니다. 기름은 평소와 같이 소모되며 자동 보충 설정도 적용됩니다.

- 손 랜턴의 손잡이가 지붕 고리에 직접 연결됩니다. 허리 랜턴은 오른쪽 뒤, 오른쪽 앞, 왼쪽 앞에서 위치를 선택할 수 있습니다.
- 비전투 3인칭에서는 발도를 마친 뒤에도 허리 랜턴을 켜고 끄는 동작이 재생됩니다.
- 기름 한 개의 기본 사용 시간은 30분입니다. 자동 보충, 밝기, 범위, 단축키를 조정할 수 있습니다.
- 로딩과 게임 메뉴에서는 연료 HUD가 숨겨집니다. 커스텀 HUD는 PNG와 HUD.ini로 바꿀 수 있습니다. [스킨 제작 안내](HUD_KO.txt)

## MO2 설치

**개발판 3.7.0 다음 버전이 정식판 1.0.0입니다.** MO2에서 다운그레이드로 표시될 수 있습니다.

| SkyrimSE.exe | SKSE64 | Address Library |
| --- | --- | --- |
| Skyrim SE 1.5.97 | 2.0.20 | SE |
| Skyrim AE 1.6.1170 | 2.2.6 | AE |

해당 버전에 맞는 FSMP와 SKSE Menu Framework 3을 준비하세요. GOG 1.6.1179, VR, 표에 없는 버전은 지원하지 않습니다.

1. 게임을 종료하고 구버전 본편과 패치를 끕니다. 통합본 **Dynamic_Wearable_Lantern_1.0.1_SE-AE_MO2_KO-EN.zip**을 새 모드로 설치합니다.
2. 실행 파일의 실제 버전과 언어를 선택하고 DynamicWearableLantern.esp를 활성화한 뒤 SKSE로 실행합니다.
3. SKSE Menu Framework에서 Dynamic Wearable Lantern 설정을 엽니다. 커스텀 HUD를 선택하면 Amber가 표시됩니다. Moon은 본편보다 아래에 별도로 설치합니다.

1.0.0 또는 개발판 3.6.0, 3.6.1, 3.7.0 사용자는 기존 설치를 유지하고 DLL Update만 그 아래에 두어도 됩니다. 이때는 통합본을 추가로 설치하지 않습니다. [한국어 상세 안내](docs/Readme_KO.txt)

## English

Install the full MO2 archive from Releases. Choose the version of SkyrimSE.exe listed above, then English or Korean. Use matching builds of SKSE64, Address Library, FSMP and SKSE Menu Framework 3. Enable DynamicWearableLantern.esp and start through SKSE. Equip a lantern and press **L**.

You can switch hand and belt lanterns on or off during combat. The light and sound change without a reaching gesture, leaving attacks and blocks uninterrupted. Fuel use and automatic refills continue normally.

The first stable release, 1.0.0, follows development build 3.7.0. For 1.0.0, 3.6.0, 3.6.1 or 3.7.0, the DLL-only update can be installed after the existing mod instead of reinstalling. [Full guide](docs/Readme_EN.txt) · [Skin guide](HUD_EN.txt)

## Build and test

Use a Visual Studio 2022 x64 Native Tools prompt with CMake, Ninja, Git, Python 3.12 and the .NET Framework C# compiler. Run from the repository root. The first command downloads pinned dependencies into deps. The second regenerates the bundled Amber and Moon artwork.

~~~bat
python tools\fetch_deps.py
tools\build_skins.cmd
Tests\run.cmd
python tools\build.py
~~~

The build creates separate se and ae folders and checks the SKSE exports. Use python tools/build.py se or python tools/build.py ae for a single target. For a fresh installer, use the complete 1.0.1, 1.0.0 or 3.7.0 archive as the source of the shared meshes, textures, sounds, ESP files and configuration.

~~~bat
python tools\package.py Dynamic_Wearable_Lantern_1.0.1_SE-AE_MO2_KO-EN.zip packages
~~~

[Windows builds](.github/workflows/build.yml) test both runtimes. Game rendering, save/load and physics still need in-game checks.
