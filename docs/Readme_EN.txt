Dynamic Wearable Lantern   /   1.0.1   /   Skyrim SE 1.5.97  /  Skyrim AE 1.6.1170

The lantern HUD hides during loading and while game menus are open. After the last menu closes, normal display rules resume. Game menus also hide the manual preview in Lantern settings. Choose Custom HUD in Lantern settings to use Amber. Install Moon separately or replace the PNG files and HUD.ini in Interface/DWL/HUD/. Reload HUD.ini from the menu. Restart Skyrim for image changes. See DWL_HUD_EN.txt for skin instructions.

First light
Craft a lantern at a forge or buy one from a general goods merchant. Choose an item marked (Left Hand) for hand carry or the unmarked version for belt wear. Equip one, close the menu and press L to toggle it.
Open SKSE Menu Framework → Dynamic Wearable Lantern → Lantern settings to customize it.

Installation and updates
Existing 1.0.0 users can keep their installation and place just the 1.0.1 DLL update after it. For a full installation follow the instructions below.
Version 1.0.0 follows the 3.7.0 development build. MO2 may report a downgrade because the release numbering has restarted.
Select the file version of SkyrimSE.exe in MO2, then select a language.
• Skyrim SE 1.5.97 — SKSE64 2.0.20, Address Library SE
• Skyrim AE 1.6.1170 — SKSE64 2.2.6, Address Library AE
Use matching SKSE Menu Framework 3 and Faster HDT-SMP (FSMP) builds. Other game versions, including GOG 1.6.1179 and VR, are unsupported. The Korean menu needs a font with Korean glyphs.
Close Skyrim. Disable the old DWL base and all DWL patches in MO2. Install this complete archive as a new mod, choose one language, enable DynamicWearableLantern.esp and launch via SKSE. To migrate settings, copy only the [Runtime] section of SKSE/Plugins/DWL.ini. Check MO2 Overwrite for older DLL or mesh overrides.

Equipment and fuel
• Imperial, Nordic, Dunmer, Altmer, Dwemer, Khajiiti and Argonian designs each come in two versions. Belt positions are back right, front right and front left.
• The left-hand model uses slot 39 and the belt model uses slot 55. Shields and gear using these slots may conflict. Choose one carry type at a time.
• Participating general goods merchants roll 1–3 lantern types and 3–10 oils at restock. If a shop has old inventory, wait for the next restock or use a forge.
• All lanterns share one fuel reserve. One oil lasts 30 minutes by default, adjustable from 1 to 180. The light dims below 30%. Automatic refills consume oil from your inventory and are enabled by default.
• The settings page offers manual refills, key rebinding, light brightness and range, and fuel HUD styles and positioning. Toggle input is restricted while swimming or mounted.

Release notes for 1.0.1
You can switch hand and belt lanterns on or off during combat. The light and sound change without a reaching gesture, leaving attacks and blocks uninterrupted. Fuel use and automatic refills continue normally.
In third person outside combat, belt gestures for equipping, unequipping, lighting and extinguishing can play with weapons drawn. Toggle input can wait up to 1.2 seconds for drawing or sheathing. Attacking or blocking interrupts the drawn belt gesture.
The handle now connects directly to the roof eye. The belt clasp sits lower. Visibility checks continue after sheathing. Separate DLLs use the matching actor layouts to address a crash when reading player invisibility.
In-game stability and close third-person visibility still need testing. Keep a separate save. Please include the game version, lantern name, draw and sheathe sequence, camera distance and related mods in reports. For crashes, attach a log with personal details removed.

See DWL_ThirdPartyNotices.txt for third-party credits and licenses.
