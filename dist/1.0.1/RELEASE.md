## 전투 중에도 랜턴을 켜고 끌 수 있습니다

손 랜턴과 허리 랜턴 모두 전투 중에 기본 **L** 키 또는 직접 지정한 키로 불을 켜고 끌 수 있습니다. 전투 중에는 팔을 뻗는 동작을 생략해 공격과 방어를 방해하지 않습니다. 기름이 평소처럼 소모되고 자동 보충 설정도 적용됩니다. 수영·탑승 중 제한과 비전투 동작은 유지했습니다.

- **1.0.0 사용자**는 기존 본편을 유지하고 **DWL_1.0.1_DLL_Update_SE-AE_MO2.zip**을 MO2 왼쪽 목록에서 그 아래에 두세요. 기존 스킨과 설정은 그대로 유지됩니다. 개발판 3.6.0, 3.6.1, 3.7.0에도 적용됩니다.
- **처음 설치할 때**는 **Dynamic_Wearable_Lantern_1.0.1_SE-AE_MO2_KO-EN.zip** 하나만 설치하세요. MO2에서 SkyrimSE.exe의 버전과 언어를 선택합니다.

| 게임 버전 / Game | SKSE64 | Address Library |
| --- | --- | --- |
| Skyrim SE 1.5.97 | 2.0.20 | SE |
| Skyrim AE 1.6.1170 | 2.2.6 | AE |

게임 버전에 맞는 FSMP와 SKSE Menu Framework 3을 사용하세요. [한국어 안내](https://github.com/AGBFCED/DynamicWearableLantern/blob/v1.0.1/docs/Readme_KO.txt) · [스킨 제작 안내](https://github.com/AGBFCED/DynamicWearableLantern/blob/v1.0.1/HUD_KO.txt)

## Combat toggle fix

Use **L** or your custom hotkey to switch hand and belt lanterns on or off in combat. The light and sound change without a reaching gesture. Fuel consumption and automatic refills now continue during combat. Existing non-combat gestures and restrictions while swimming or mounted remain in place.

For 1.0.0 or development builds 3.6.0, 3.6.1 and 3.7.0, install **DLL Update** after the existing mod. For a fresh installation use only the full **SE-AE MO2 KO-EN** archive. Select your exact runtime and language. Use matching FSMP and SKSE Menu Framework 3 builds. [English guide](https://github.com/AGBFCED/DynamicWearableLantern/blob/v1.0.1/docs/Readme_EN.txt)

손·허리 랜턴 14종의 전투 전환 로직과 SE·AE 설치 구성을 검사했습니다. 실제 게임 내 전투 검증은 남아 있습니다.

Automated tests cover the combat toggle logic for all 14 variants and both installer targets. In-game combat testing is pending.
