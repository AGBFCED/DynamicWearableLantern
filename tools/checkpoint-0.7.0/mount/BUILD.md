# 0.6.9 reproduction
1. Verify and unpack the exact 0.6.8 MO2 ZIP to base/.
2. Compile fit_tip.cpp against nifly and run ./fit_tip base ../d610-model/base overlay > hook-qa.txt. The second input is the exact original 0.5.9 reference archive extracted.
3. Compile/run mount_test.cpp (it embeds the exact pure helper section of MountPlacement.h). Save stdout to mount-qa.txt.
4. Retrieve the Windows artifact from the source snapshot/CI recorded in ci.json and save it to DWL-native-069.zip. Run python pack.py.
