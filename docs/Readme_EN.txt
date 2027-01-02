Dynamic Wearable Lantern 1.1.3.1

In third person, lantern gestures take priority only on the arm joints they use. Each reach starts from the pose at the beginning of the gesture and blends back into the current idle or movement as the hand releases. This reduces abrupt arm twists when a custom idle changes during equip, unequip, lighting, refilling or transfer.

If you already use 1.1.3.1 Arm Priority Test, you have the same DLL and can skip this update. Check your particular idle and torch animation replacements in game.

After a load, the lantern HUD waits 1.6 seconds once the game HUD is visible, then fades in over 0.95 seconds. It fades back in over 0.36 seconds after ordinary menus. This applies to Vanilla, Nordic and custom skins.

With a weapon drawn, the left arm stays in front of the torso while the lantern travels around the outside of the right hip in both directions. The right hand keeps its weapon pose. This applies to both front-right and back-right mounts.

Lantern toggling, carry switching and manual refills ignore shortcuts in menus and search fields, including Inventory, Magic, Console and Modex. Press the key again after returning to gameplay.

Shortcuts
Click the change button or the current key. While waiting for input, press Esc to clear only that shortcut. Click Cancel to keep it. An empty key remains unbound across restarts. Advanced key codes are optional.

Features in 1.1
Equip one lantern and switch between belt and hand with K. Press L for the light. With automatic refills off, use ] for oil.
The left hand holds the lantern. The right hand now operates it even in combat and with a weapon drawn. A weapon in that hand remains equipped and may follow the gesture. Crafting and general goods vendors offer seven belt lantern designs plus oil. Use the transfer key to carry a lantern in hand. Older hand item IDs remain available for existing saves.

Manual refill
In SKSE Menu Framework, open Dynamic Wearable Lantern and turn off automatic refills. Select Change refill key and press a key. Esc clears the selected shortcut. Click Cancel to keep the existing key. The default is ] (DX 27). Choose a separate key from toggle and transfer.
Equip a lantern, carry oil, close the menu and press the key. When the display shows less than 100%, one oil fills the tank at the contact point of the ignition gesture. The light keeps its previous state. If the light was off, press the toggle key to light it. First person has no third-person arm motion. Enabling automatic refills disables the dedicated key.
A key press during equip or transfer waits up to 3.2 seconds. Unequipping or opening a menu cancels a pending key request.

Requirement · Open Animation Replacer (OAR) 3.1.1
https://www.nexusmods.com/skyrimspecialedition/mods/92109
Enable OAR before launching the game.

Third-person motion
The hand lantern requests Skyrim's left-hand torch stance even when unlit. No torch item, extra light or vanilla HKX files are added. Other torch replacers can affect the result. DWL uses its previous carry pose if the OAR connection or graph request fails.
Taking the lantern takes 1.50 seconds and stowing it takes 1.45 seconds. The hand follows the belt as you move, lifting clear of the clip before the handoff. With weapons sheathed the right hand helps on right-side mounts. Drawn weapons and the left mount use a left-arm transfer.
OAR authors can use DWL_IsHandLantern for hand carry and DWL_IsTransferringLantern for either transfer. Both apply only to the player.

Use one installation route
• With stable 1.1.0–1.1.3, install DWL_1.1.3.1_DLL_Update_SE-AE_MO2.zip below the existing mod. This replaces only the DLL.
• For 1.0.1 or a legacy 1.1 test build, keep the current installation enabled and place DWL_1.1.3.1_Update_SE-AE_MO2_KO-EN.zip below it in MO2. Let the new DLL, ESP, meshes and physics files win. DWL.ini is preserved.
• Stable 1.1.3.1 includes the features of test build 1.1.4. MO2 may show a version downgrade.
• For a fresh installation disable older versions, install Dynamic_Wearable_Lantern_1.1.3.1_SE-AE_MO2_KO-EN.zip and enable DynamicWearableLantern.esp. Select SE 1.5.97 with SKSE64 2.0.20 or AE 1.6.1170 with SKSE64 2.2.6. Use matching Address Library, FSMP and SKSE Menu Framework 3 builds.

Controls
Craft or buy one lantern and equip it in slot 55. Use L for the light and K to take or stow the lantern. Existing bindings in SKSE Menu Framework take priority. Taking the lantern clears conflicting left-hand weapons, shields, torches, spells or two-handed weapons including bows and crossbows. Right-hand one-handed weapons remain equipped. Cleared items stay unequipped. A newly equipped offhand item stows the lantern. Blocked releases time out without repeated requests. Switching preserves light, oil, design and belt position. Gestures are for third person. Input is restricted when paused, mounted or swimming.

In-game checks
Use a separate save. Watch the equip motion after closing inventory. With a sword and shield equipped, press transfer once. Check shield release, unhook, persistent carry and return. Verify toggling both styles in combat, drawn and sheathed. Test left-hand spells, two-handed weapons and FSMP on your character.
