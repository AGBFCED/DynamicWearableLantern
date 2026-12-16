# DWL 0.7.0 reproducible asset and HUD checkpoint
Base: exact 0.6.8 install ZIP. Recreate the 0.6.9 overlay from the deeper-hook source and check it with fit_tip.cpp. It is shared without any additional mesh changes.
Run test_hud_skins.cpp against Source/HudSkins.h and capture stdout in hud-qa.txt; retain the two 0.6.9 test logs for the ZIP.
Use the Windows CI artifact matching ci.json as DWL-native-070.zip. python pack.py verifies and packages the lot.
The UIs are original drawings. The user-provided Nordic HUD SWF is a static reference, never executed or included.
