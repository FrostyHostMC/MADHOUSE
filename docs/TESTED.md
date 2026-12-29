# Tested games and mods

Only results from a **real PS5** go here. [Send yours in](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose).

✅ works · ⚠️ partly works · ❌ doesn't work · ⏳ waiting for a fix

## Games

| Game | Title ID | Engine | Firmware | MADHOUSE | Result |
|---|---|---|---|---|---|
| Mafia: The Old Country | PPSA14251 | Unreal | 14.42 | 0.5 | ✅ File mods load, and turning them off brings the original back |

## Mods

The version in the notes is the MADHOUSE version it was tried with.

| Game | Mod | Type | Result | Notes |
|---|---|---|---|---|
| Mafia: The Old Country | White Dot Reticle (With Black Backing) 1.6 | `.pak` `.ucas` `.utoc` | ✅ | The dot shows on the revolver and shotgun. The normal crosshair is back with the mod off |
| Mafia: The Old Country | BISRESHADE | ReShade preset | ✅ | 0.9.0 |
| Mafia: The Old Country | An intro skip | Game files | ✅ | 0.9.0 |
| Mafia: The Old Country | Mafia Free Ride 0.2.0 | UE4SS Lua | ⚠️ | 0.9.0. Starts, and its menu opens with the chosen buttons. The game crashed later |

## Features

| Feature | Firmware | Result | Notes |
|---|---|---|---|
| Picture settings start and stop with the game | 14.42 | ✅ | 0.6.6, Mafia: The Old Country. Versions before 0.6.1 could turn the console off |
| Frame counter | 14.42 | ✅ | 0.6.6. Showed 45 with the limit at 60, and 30 in the game's Quality mode |
| Frame rate limit above the game's own | 14.42 | ⏳ | Didn't lift Quality mode's 30 in 0.6.6. Changed in 0.6.7 |
| Buttons picked in MADHOUSE work in a script mod | 14.42 | ✅ | 0.9.0, Mafia: The Old Country |
| Updating from inside the app | 14.42 | ✅ | 0.9.2 to 0.9.3. Failed in 0.9.0, because the console's DNS blocked GitHub |
| App sounds | 14.42 | ⏳ | Silent up to 0.9.10. 0.9.11 plays them without the browser |

## Not tried on a console yet

These pass on the test setup, which is a PC with stand-in games: C# scripts for Unity games, GTA IV scripts, Skyrim plugins, mods inside packed game files, merging, OpenIV and FOMOD installers, mod updates, and Save a report. A result for any of them, good or bad, is very welcome.
