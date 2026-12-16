# 0.6.2 랜턴 연결부와 재질 빌드
0.6.1과 같은 DLL·ESP. 원본 0.5.9 에셋과 0.6.0 아트 원본, 0.6.1 ZIP이 필요하다. Blender에서 extract_art.py로 기존 시안의 큰 장식 고리를 제외하고 art를 내보낸다. bake_surfaces.py를 d612-surface에서 실행하고, 생성 텍스처를 d612-fit의 overlay에 복사한다. Nifly와 C++17로 polish.cpp를 빌드하여 `./polish ../d610-model/base art overlay`를 실행한다. test_fit.py와 pack.py로 검수와 패키징한다.
