# DWL 0.6.0 제작 도구

SKSE DLL은 [전용 소스 커밋](https://github.com/Hantoosa/DynamicWearableLantern/tree/a79d2e6cc45fe69af011dd7d39b0f9e8bfa6fb28/Source)으로 빌드했다. 이 디렉터리는 모델·ESP·ZIP 재현 도구다. 메인 브랜치 최상위 Source는 과거 버전이다.

작업 레이아웃: `dwl-lantern-foundry` 및 `dwl-runtime/{d610-model,d610-esp,d610-release,d610-native,d69-release}`. 먼저 시안 폴더에서 Blender 4.3.2로 `forge.py`를 실행한다. `exports` 디렉터리를 만들어 두어야 한다.
`d610-model/base`에 0.5.9 ZIP을 풀고, `extract_art.py`를 Blender에서 실행한 뒤 `python surface.py`로 DDS를 만든다. `skyrim.cpp`를 Nifly 헤더 및 정적 라이브러리와 함께 C++17로 빌드하고 `./skyrim base art overlay > meshes.txt`를 실행한다.
`build_race_lanterns.py`를 0.5.9 ESP와 별도 출력 경로를 인자로 실행한다. 최종 ZIP 패커는 0.5.9 원본, 0.6.0 Windows CI 아티팩트, 체크 결과 및 레이아웃을 확인한다.
