# 0.6.7 asset / DLL checkpoint
1. Unpack the untouched 0.6.6 MO2 ZIP into `base/`.
2. Build `tilt.cpp` with C++17 against nifly (same SSE parser and validation path as 0.6.6).
3. Run `./tilt base/meshes/DWL overlay/meshes/DWL > mesh-qa.txt`, `python test_keyring.py > link-qa.txt`, and build/run `check_flicker.cpp > light-qa.txt` with the pinned 0.6.7 Flicker.h from Source.
4. Get the exact Windows CI artifact `DWL-native` as `DWL-native-067.zip`. Verify GitHub's artifact digest and pinned source; save the digest, commit, run and artifact ID into `ci.json`. Run `python pack.py`.
 
Only skinned swing geometry in worn NIFs is rotated (inward about the upper moving ring center). Fixed hook vertices, bone poses, skin bind transforms, textures, ESPFE and ground models are unchanged. Actual armor clearance and game rendering still need a check. Changing mount positions while the game still uses the previous worn clone can preserve the previous baked angle until re-equipped.
