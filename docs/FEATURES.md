# What works

[Back to the front page](../README.md)

✅ works on a real PS5 · 🧪 passes on the test setup, not tried on a PS5 yet · ⚠️ partly · ❌ not yet

## The app

| Feature | Status | Notes |
|---|---|---|
| Finding games, covers, interface | ✅ | |
| Adding a mod from the inbox | ✅ | |
| Turning a mod off and on | ✅ | |
| Controller buttons for a mod's keys | ✅ | Confirmed with a script mod's menu. Per game and per mod |
| What each key does | 🧪 | Read from the mod's own files and its web page. Tested on a PC |
| Uninstall and Back to original | 🧪 | |
| Matching a mod to its game | 🧪 | Read from the mod itself. A mod sent to the wrong game goes to the right one |
| PS4 games on extended storage are found | 🧪 | |
| Start with the console, through nexHEN | 🧪 | |
| Mods with several options | 🧪 | Starts with the one that fits the game best. You can pick another |
| Merging mods, OpenIV packages, FOMOD installers | 🧪 | |
| Nexus Mods and GameBanana search, mod updates | 🧪 | |
| Updating MADHOUSE from inside the app | ✅ | From 0.9.2 on, also where the DNS blocks GitHub |
| Logs for each time you played | 🧪 | |
| Save a report | 🧪 | |
| DualShock 4 in PS5 games (MADDS4) | 🧪 | Pair it once after every start. Leave the DualSense on while it runs |
| App sounds | ⚠️ | They play on a real PS5 since 0.9.11, but came out distorted. Rebuilt in 0.9.12, not confirmed yet |

- **Menu inside running PS5 games** (L3 + R3), messages at the start of a game, and updates that install themselves. New in 0.9.40, not yet tried on a real PS5.
- **PS2 disc images** with PS5SX2: file mods, cheats and texture packs. New in 0.9.40, not yet tried on a real PS5.

## Mods, by type

| Mod | Games | Status | Notes |
|---|---|---|---|
| `.pak` `.ucas` `.utoc` | Unreal | ✅ | One game so far. PC textures are put in the PS5's order since 0.9.42, not yet seen on a real PS5 |
| `.ff` maps and mods, `.gsc` | Call of Duty on PS4: Black Ops III, and scripts in Ghosts, Advanced Warfare and Modern Warfare Remastered | 🧪 | Runs in CoD-x. PC maps need files from the PC game |
| `.rpkg` | 007 First Light, Hitman | 🧪 | Several mods at once. PC textures, models and sounds may be wrong |
| Simple Mod Framework source mods (`.entity.patch.json`) | 007 First Light | 🧪 | Built on the console from your own game, if the mod only changes values. Others still need the PC tool. Checked on made-up files in the game's format |
| Mod menus that are one `.dll` | Unreal | 🧪 | |
| ReShade add-ons (`.addon64`) | Unreal games on PS5 | 🧪 | Those that only use ReShade to get started, with the same limits as other Windows plugins. Not those that draw through ReShade |
| Split screen | Unreal | 🧪 | An experiment. Some games won't take a second player |
| Lua scripts (UE4SS) | Unreal | ✅ | Several mods run well, in one game so far. One large mod still crashed the game |
| Blueprint mods (`LogicMods`) | Unreal | 🧪 | MADHOUSE starts them in every level |
| PS4 games on a PS5, file mods | PS4 games | ⚠️ | New, not confirmed on a console |
| MADHOUSE on a PS4, file mods | PS4 games | ⚠️ | New, not confirmed on a console |
| GTA VI plugins (`.asi`, `.dll`, Luau) | GTA VI on PS5 | 🧪 | Run in VIModLoader, which MADHOUSE fetches and starts. Its own page lists the mods that work |
| The PS5's screen on a phone or PC, with a controller | PS5 | 🧪 | In the browser, no app. Works on a PC with a stand-in for the console |
| Use it away from home, without an account | PS5 | 🧪 | Private link in Settings. Needs a network that allows direct connections |
| ReShade presets | Native PS5 games | ✅ | Nearly every preset tried works, in one game so far. MADHOUSE rebuilds the look from the preset's own values, and since 0.9.43 from its `.png` colour table |
| ReShade effect files (`.fx`) | Native PS5 games | ❌ | A [test tool](../src/ue/fxc) turns 52 of 53 of them into PS5 graphics code. Not in the app yet |
| FPS limit, 120 Hz, graphics settings | Native PS5 games | ⚠️ | The frame counter works, and can show in the game. Going above a game's own limit isn't confirmed |
| C# scripts (BepInEx, MelonLoader, Unity Mod Manager) | Unity | 🧪 | |
| Plugins and scripts (`.esp` `.esm` `.esl` `.pex`) | Skyrim | 🧪 | |
| PC textures and animations | Skyrim | ❌ | They need converting to the PS5's own kind. MADHOUSE says so when you add one |
| SKSE plugins | Skyrim | ❌ | Windows machine code |
| Files inside packed game files | RPF (7, and 3 for PC sound archives), IMG, BSA, BA2, FAT/DAT, PSARC, PAK, ZDIR, ZIP | 🧪 | Checked on copies of real game files. Not BA2 texture packs |
| .NET scripts (`.net.dll`) and Lua scripts | GTA IV, the port made from the Xbox 360 game | 🧪 | Run in MADHOUSE's own engine. `.cs` source files don't |
| ScriptHook plugins (`.asi`, native `.dll`) | GTA IV, the port made from the Xbox 360 game | 🧪 | Run in MADHOUSE's translator, whatever the plugin is. Plugins that only change the PC program can't |
| `.stage`, `.suit`, `.modular` | Marvel's Spider-Man 2 | 🧪 | Give the same index and bytes as the PC installer in tests |
| ScriptHookVDotNet scripts | GTA V | ❌ | Recognised, but the PS5 version's functions are unknown |
| Plugins that need one exact PC version | Any | ❌ | They use fixed places in the PC program, or its Direct3D graphics |
| UE4SS mods written in C++ | Unreal, PS5 games | 🧪 | New in 0.9.46, not tried on a PS5 yet. Needs no UE4SS download |
| `.asi`, `.dll` and loose files | Windows games run through Wine on the PS5 | 🧪 | Placed in the game's own folder. The mod loader and script hook are added for you |
| .NET scripts (`.cs`, `.net.dll`) | Windows games run through Wine on the PS5 | 🧪 | Placed with their script hook. The port must have .NET for them to start, and that isn't confirmed |
| Windows plugins (`.dll`, `.asi`) and their menus | PS5 games | 🧪 | Unreal games need nothing more. Others need a map of the game first. See the [guide](GUIDE.md#windows-plugins) |

Every result from a real console is on the [test results](TESTED.md) page. Which games are likely to work is on the [games](GAMES.md) page. A PC mod isn't guaranteed to load on PS5. Mods that change textures, models or materials are the riskiest, because they are often built only for PC.
