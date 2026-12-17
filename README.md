# Dynamic Wearable Lantern

**V3.4 테스트 패치 · 0.8.1 Height Fit 기반 · Skyrim SE 1.5.97**

손 랜턴 7종의 사슬을 제거하고 손잡이 핀을 지붕 고리에 연결했다. 왼손 본에 직접 연결하고 3인칭 발도 시 손 랜턴의 불투명 부품을 복구한다. 허리형은 세 착용 위치와 낮은 걸쇠를 유지한다.

- [설치 및 게임 확인 / Installation and game checks](docs/native/TEST.md)
- [현재 DLL 소스](Source) · [C++ 테스트](Tests) · [메시 생성 및 MO2 패키징](tools/native) · [변경 기록](CHANGELOG.md) · [확인할 항목](TODO.md)
- Windows x64 로컬 빌드와 모의 테스트, 49개 NIF 및 설치 ZIP 검증을 마쳤다. 발도 중 가시성, FSMP 관성, 장착 시 CTD 재발 여부는 게임에서 확인해야 한다.

## 설치

기존 0.8.1 Height Fit 본편과 언어 선택은 유지하고 이전 DWL 수정 패치를 끈다. V3.4 ZIP을 MO2에서 별도 모드로 설치하고 본편 아래에 배치한다. SKSE로 게임을 다시 시작한다. 이전 버전의 DLL과 새 메시를 따로 섞지 않는다.

## 빌드

GitHub Actions의 [Windows DLL 빌드](.github/workflows/build.yml)는 DLL만 생성한다. 게임에 설치하려면 원본 0.8.1 Height Fit의 Core 폴더와 새 DLL을 아래 패키징 도구에 전달한다. 생성된 ZIP에는 DLL과 장착용 메시, FSMP XML, 안내문이 들어 있다.

Visual Studio 2022 x64 Native Tools 명령 프롬프트에서 저장소 루트를 기준으로 실행한다. DLL 빌드는 기존 워크플로의 vcpkg 및 SKSE Menu Framework 3 API 설정을 사용한다. 메시 생성에는 Python 3.12와 NumPy가 필요하다.

```bat
Tests\run.cmd
python tools\native\build_overlay.py --core "D:\DWL\Core" --dll build-native\Release\DWL.dll --out DWL_081_V34_Direct_MO2.zip
```

스크립트는 원본 폴더를 읽기만 하며 기존 출력 ZIP을 덮어쓰지 않는다. [릴리스별 설치 기록](docs/0.8.1/IN_GAME_TEST_KO.md)과 이전 체크포인트는 해당 버전 기준으로 보존한다.

## 0.8.1 기반 버전 기록

- 잡화상인 기름 3~10개·랜턴 14종 중 1~3종 무작위 재입고, 손 랜턴 본체의 실제 HDT-SMP 본 연결, 허리 걸쇠의 허리띠 도달 범위 연장.
- 0.8.1 한영 MO2 설치본은 채팅과 라이브러리의 스카이림 랜턴 모드 폴더에서 제공한다. [한국어 설치·검증](docs/0.8.1/IN_GAME_TEST_KO.md) · [English instructions](docs/0.8.1/IN_GAME_TEST_EN.md) · [변경 기록](CHANGELOG.md) · [체크리스트](TODO.md)
- [0.8.1 당시 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/eb0ab61c5291a811bfeb6b3c608196f62b73e233/Source) · [Windows 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49791036610) · [검증·패키징](tools/checkpoint-0.8.1)
- SHA-256: `f57b5776786409c482a0b378a6ee30875bfe7c8d94db458a3aa5fa3cb24f09b6`
- Windows 빌드, FOMOD 7z 왕복, 재입고 분기 3,752개와 영문·한글 게임 데이터 연결 확인. 실제 상점·장착·HDT 동작은 인게임 확인 전이다.

<details>
<summary>보존된 초기 DLL 시험판 안내 (0.3.0)</summary>

DWL v0.3.0 — Skyrim SE 1.5.97 native plugin build trial.

Single ARMO 0x801 / ARMA 0x800 in DynamicWearableLantern.esp. The plugin requests the selected model on the game task queue. Requires matching v0.3.0 ModFiles assets, SKSE 2.0.20, Address Library for SE and a compatible SKSE Menu Framework 3 release. No MCM. This is a DLL-only build repository: existing ESP, NIF and DDS files remain in the original development archive. No fuel, HUD, physics or actual light in this DLL trial. Game behavior is not verified.

Download the DWL-native artifact from Actions after a successful run and use DWL.dll with the matching development ModFiles folder, not v0.2.0.

</details>

