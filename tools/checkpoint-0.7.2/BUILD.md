# 0.7.2 verified inputs
- The previous exact 0.7.1 install ZIP is the base.
- The waist generator in waist/ is built against nifly from tools/checkpoint-0.7.1 and uses the 0.7.1 waist overlay as input, producing 42 updated meshes with the visual belt hook lowered to the roof and inward reach unchanged.
- The held generator in held/ comes from the 0.7.1 hand mesh generator; the SHIELD local Y translation is moved to +3.40 using the matching donor's actual grip. Preserve the original on/off states, shield slot and physical texture links. Generate both for all seven model families.
- Host QA files cover HUD drawing/scale and the right-arm approach calculation. Use pinned CI artifact to obtain DWL-native-072.zip. Save digest, commit, run and artifact to ci.json before python pack.py.
- Camera-trace is opt-in instrumentation for a remaining third-person visibility report, not an engine/camera fix; only their own equipped DWL clone is sampled. Do not disable clipping or change global camera settings.
