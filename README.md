# Dynamic Wearable Lantern

**V3.6.1 베타 · Skyrim SE 1.5.97 · DLL 0.8.1.12**

손에 들거나 허리에 착용하는 기름 랜턴입니다. 손 랜턴은 지붕 고리와 손잡이를 직접 연결하고, 허리 랜턴은 세 위치에 장착할 수 있습니다. 비전투 3인칭에서는 발도를 마친 상태에서도 허리 랜턴을 켜거나 끄는 동작이 재생됩니다.

로딩, 대화, 인벤토리, 지도, 콘솔 등 게임 메뉴가 열리면 연료 HUD를 숨깁니다. 마지막 메뉴가 닫힌 뒤 기존 표시 설정을 따릅니다. 일시정지 없이 열리는 기본 메뉴와 입력을 받는 모드 메뉴도 검사합니다. 게임에 메뉴 상태를 알리지 않는 외부 오버레이는 감지하지 못할 수 있습니다.

## 설치

SKSE 2.0.20, Address Library for SE, FSMP와 호환되는 SKSE Menu Framework 3을 준비합니다. 게임을 종료하고 아래에서 한 가지 방법을 선택하세요.

- 처음 설치하면 MO2에서 3.6.1 통합본의 한국어 또는 영어를 선택합니다.
- 3.6.0 사용자는 기존 설치 아래에 3.6.1 DLL 전용 패치를 둡니다. 기존 스킨과 설정은 유지됩니다.
- 3.5.2 사용자는 기존 설치 아래에 기본 스킨을 포함한 3.6.1 업데이트를 둡니다.
- 0.8.1 Height Fit 원본을 유지하는 개발자는 구버전 패치를 끄고 아래 도구로 만든 메시 포함 패치를 적용합니다. V3.4 및 V3.5의 DLL에는 장착 중 충돌을 일으킬 수 있는 오류가 있습니다.

랜턴 설정에서 커스텀 HUD를 선택하면 Amber가 적용됩니다. 선택 스킨은 MO2 왼쪽 목록에서 본편과 업데이트보다 아래에 두세요. [한국어 스킨 안내](HUD_KO.txt) · [English skin guide](HUD_EN.txt)

## 개발용 빌드

Visual Studio 2022 x64 Native Tools 명령 프롬프트에서 저장소 루트로 이동합니다. CMake, Ninja, Git, Python 3 및 .NET Framework의 C# 컴파일러가 필요합니다. 빌드 스크립트는 고정된 버전의 의존성을 deps에 내려받습니다. 기존 폴더는 유지되므로 처음 빌드할 때는 새 작업 폴더를 사용하세요. 스킨 생성 명령은 Amber와 Moon의 기본 파일을 다시 씁니다.

~~~bat
python tools\fetch_deps.py
tools\build_skins.cmd
Tests\run.cmd
cmake -S . -B build-native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-native --target DWL --parallel 4
~~~

[Windows 빌드](.github/workflows/build.yml)의 DWL-native에는 DLL, Amber 스킨과 안내문이 포함됩니다. ESP와 메시를 포함한 본편이 별도로 필요합니다. 기존 스킨을 직접 수정했다면 별도 모드에 보관하세요. 메시를 포함한 0.8.1 개발용 패치는 NumPy와 원본 Core 폴더를 준비한 후 생성합니다.

~~~bat
python tools\native\build_overlay.py --core "D:\DWL\Core" --dll build-native\DWL.dll --out DWL_081_V361_HUD_MO2.zip
~~~

## English

Skyrim SE 1.5.97 only. The fuel HUD hides during loading and game menus, including unpaused inventory and dialogue. The selected visibility mode resumes after all menus close. Use the DLL-only overlay for 3.6.0 or the skin-inclusive update for 3.5.2. Place custom skins after updates. The CI artifact requires a matching base installation.

[게임 확인 순서 / In-game checks](docs/native/TEST.md) · [변경 기록](CHANGELOG.md) · [남은 확인 항목](TODO.md)

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>
