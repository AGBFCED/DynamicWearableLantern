# DWL 개발 기록

## 0.5.8 · 2026-12-15 · 현재 테스트판
- 0.5.6 호환 불꽃 경로를 유지한 채, 철제와 노르딕 불꽃의 가로를 직전 시안보다 20% 넓혔다. 높이와 0.53초 루프는 유지했다.
- 두 랜턴의 앞 왼쪽/오른쪽 장착을 각각 1.5유닛 더 허리 쪽으로 이동했다. 고리·랜턴·불꽃·SMP 연결점이 같이 이동한다. 기존 기울기, 뒤쪽과 지면 모델, 노르딕 고리 재질, ESP와 SMP 설정은 유지했다. BodySlide 프로젝트는 포함되지 않는다.
- SKSE 메뉴 선택을 게임 스레드에 즉시 요청하도록 수정했다. **인게임 재검에서 이미 장착한 상태의 앞/뒤 위치가 즉시 바뀌지 않는다고 확인됐다. 해결 완료로 보지 않는다.**
- [Windows x64 빌드](https://github.com/Hantoosa/DynamicWearableLantern/actions/runs/49564419996), NIF 및 ZIP 검증, 모의 테스트 통과. 사용자 갑옷에서의 간섭과 장착 위치 버그 수정은 아직 검증되지 않았다.
- [정확한 DLL 소스](https://github.com/Hantoosa/DynamicWearableLantern/tree/f5fffad131fc552d1d91796468ad671a2fbc1ea7/Source). DLL SHA-256: `f0d7bbbcf9dc3f56708042e439fba9ff7739dd8a5e2f061910beee38f5abd975`.

## 0.5.6 기반 · 불꽃과 장착 작업
- [0.5.6 안정 비교용 ZIP](https://github.com/Hantoosa/DynamicWearableLantern/blob/6029bd7033f2592edec4cab3d51988a3b49749f4/dist/0.5.6/DWL_0.5.6_EmbeddedFlameVisibility_MO2.zip). 불꽃을 랜턴 ON 메시 안에 넣고, SMP 연결점을 따라가게 했다. 점광원은 불꽃 위치를 우선 사용한다.
- 후속 0.5.6 호환 시안은 원본 불꽃의 시각 재질을 사용하되 원본 주문 파티클 시스템이나 별도 ENB 광원 마스크는 넣지 않았다. 불꽃 가로·세로 조정, 반복 0.33초 → 0.53초, 앞 장착 거리·기울기 및 노르딕 고리 색을 조정했다.
- 0.5.7 실험판은 CTD 보고 때문에 기준에서 제외했다. 접수된 이전 로그로 최근 DWL CTD 원인은 확정하지 못했다. 사용자 로그 및 원본 첨부는 저장소에 보관하지 않는다.

## 앞선 개발
- 철제·노르딕 두 종류와 장착 위치 프리셋, ESPFE, HDT-SMP 흔들림.
- 독립 점광원, 크기·밝기 조절, 연료 감소에 따른 감광, 랜턴 기름 소비·보충 및 잡화상 재고.
- 키 변경 자동 저장, 연료 HUD 위치·페이드, 점등·소등 소리와 한 손 모션 시험. 달리기·걷기 중 모션과 광원 타이밍은 인게임 검수 대상이다.
- 기존 진행 문서와 실험 소스는 [개발 기록 브랜치](https://github.com/Hantoosa/DynamicWearableLantern/tree/dwl-integrated)에 남겼다.
