Dynamic Wearable Lantern 0.8.1 — Skyrim Special Edition 1.5.97

Disable previous DWL and loose lantern mesh overrides in MO2. Install this archive, select one language, and activate DynamicWearableLantern.esp. Requires SKSE64, Address Library for SE, SKSE Menu Framework and Faster HDT-SMP for physics.
If upgrading via a new MO2 mod directory, copy your effective old DWL.ini [Runtime] settings. Changing languages leaves gameplay FormIDs and saves unchanged. UI language is set in SKSE/Plugins/DWL_Language.ini and changes on game restart.

Merchants: On normal restock, eligible general goods merchants roll 3–10 Lantern Oil and 1–3 distinct lanterns from all 14 waist and hand forms. Oil's base value is 10 gold before barter. Existing cached inventory may wait until the next ordinary restock. All 14 forge recipes remain.

Waist lanterns: the hook reaches farther toward the belt with a raised inward tip. Existing body, light, and mounts are unchanged.

Held lanterns: the independent renderer prefers a newly owned skinned display bound to the existing live HDT-SMP Swing bone, preserving matching original flame geometry and materials. Check the renderer status in Lantern Settings. If the live link fails validation, the existing rigid display remains available and can be turned off with Independent 3P hand lantern body. No extra light or fuel is created.

The archive and Windows DLL were verified offline. The final merchant roll, physical fit, and live HDT sway need an in-game check.
