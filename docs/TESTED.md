# Test results

[Back to the front page](../README.md)

- [On a real PS5](#on-a-real-ps5)
- [Checked on a PC](#checked-on-a-pc)
- [Still waiting for a first try](#still-waiting-for-a-first-try)

## On a real PS5

[Send yours in](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose). ✅ works · ⚠️ partly · ❌ doesn't work · ⏳ changed since, waiting for a new try

### Games

| Game | Title ID | Engine | Firmware | Result |
|---|---|---|---|---|
| Mafia: The Old Country | PPSA14251 | Unreal | 14.42 | ✅ File mods, ReShade presets, script mods and controller buttons |

### Mods

| Game | Mod | Type | Result | Notes |
|---|---|---|---|---|
| Mafia: The Old Country | White Dot Reticle (With Black Backing) 1.6 | `.pak` `.ucas` `.utoc` | ✅ | The normal crosshair is back with the mod off |
| Mafia: The Old Country | ReShade presets, many of them | ReShade | ✅ | Nearly every one tried works. The first was BISRESHADE |
| Mafia: The Old Country | An intro skip | Game files | ✅ | |
| Mafia: The Old Country | [Vendetta](MODS.md) 1.0 | UE4SS Lua | ✅ | Ragdolls and gore |
| Mafia: The Old Country | [Smart Enemies](MODS.md) 1.2 | UE4SS Lua | ✅ | |
| Mafia: The Old Country | [MiniMap](MODS.md) 1.3 and 1.4 | UE4SS Lua | ⏳ | 1.3 showed the map and enemies. 1.4 didn't show. 1.5 is out |
| Mafia: The Old Country | Settings rows in the game's menu | UE4SS Lua | ⏳ | The rows show with proper text. Changing them did nothing, and they could vanish. Rebuilt since |
| Mafia: The Old Country | MafiaFreeRide 0.2.0 | UE4SS Lua | ⚠️ | Starts, and its menu opens with the chosen buttons. The game crashed later |

### Features

| Feature | Result | Notes |
|---|---|---|
| Picture settings start and stop with the game | ✅ | 0.6.6. Versions before 0.6.1 could turn the console off |
| Frame counter | ✅ | 0.6.6. Showed 45 with the limit at 60, and 30 in the game's Quality mode |
| Frame rate limit above the game's own | ⏳ | Didn't lift Quality mode's 30 in 0.6.6. Changed in 0.6.7 |
| Buttons picked in MADHOUSE work in a script mod | ✅ | 0.9.0 |
| Updating from inside the app | ✅ | 0.9.2 to 0.9.3. Failed in 0.9.0, because the console's DNS blocked GitHub |
| App sounds | ⏳ | Silent up to 0.9.10. Distorted in 0.9.11. Rebuilt in 0.9.12 |

## Checked on a PC

Real open-source script mods, run through MADHOUSE's installer and compared with what its script engine offers. All 26 land in the right place, every script file can be read, and the UE4SS commands they use exist. **That doesn't prove they work in the game.** It means nothing on MADHOUSE's side is known to stop them, apart from the notes.

| Game | Mod | Notes |
|---|---|---|
| Phantom Blade Zero | [PhantomPact](https://github.com/yhsharaf/PhantomPact) | Split screen and online. The online part needs a PC program |
| Phantom Blade Zero | [PhantomGladiator](https://github.com/LingYi-Liang/PhantomGladiator) | Made to be used with a desktop app |
| Phantom Blade Zero | [PBZ MOD Framework](https://github.com/FBTHUST/PBZ-MOD-Framework) | Its C++ part won't run |
| Hogwarts Legacy | [HogwartsDevTools](https://github.com/Serofix-code/HogwartsDevTools) | |
| Hogwarts Legacy | [Wandsong](https://github.com/matalvernaz/wandsong) | Speaks through a PC screen reader, so there is no voice |
| Oblivion Remastered | [OblivionMods](https://github.com/dicene/OblivionMods) (4 mods) | Console commands don't exist on PS5 |
| Oblivion Remastered | [Inventory effects panel fix](https://github.com/ma1tea/oblivion-inventory-effects-panel-fix) | |
| Oblivion Remastered | [FSR overlay](https://github.com/ma1tea/oblivion-remastered-fsr-overlay) | Little use on a PS5 |
| Stellar Blade | [Gore mod](https://github.com/Warexpor/stellar-blade-gore-mod) | |
| Stellar Blade | [EveProportions tuner](https://github.com/Pahiro/eveproportions-tuner) | Needs the mod it tunes. New in 0.9.12: packed without a `Scripts` folder |
| Stray | [Stray Loop](https://github.com/Shariiik/stray-loop) | New in 0.9.12, same reason |
| The Ascent | [First person](https://github.com/dimap/ascent-fps) | |
| Grounded | [Toolkit](https://github.com/XinLinYu/grounded-toolkit-mod) | |
| Pacific Drive | [Co-op](https://github.com/BroZYTnikkkk/pacific-drive-coop) | Needs two players on a PC-style connection |
| Little Nightmares III | [Local co-op](https://github.com/EugeneErg/LittleNightmares3-LocalCoopMod) | Its second controller comes from a Windows `.dll`, so no |
| Abiotic Factor | [Cheat console commands](https://github.com/igromanru/CheatConsoleCommands-UE4SS-AF) | Made for a console the PS5 doesn't show, and needs its author's helper files as well |
| Mafia: The Old Country | [MafiaFreeRide](https://github.com/pvictorlv/MafiaFreeRide) | Tried on a real PS5, see above |
| Supraland, Supraworld | [SupraTools](https://github.com/joric/SupraTools) | |
| Project Wingman | [Co-op](https://github.com/exraven99-design/PWCoop) | Needs a PC program |
| Motor Town | [MotorTownMods](https://github.com/drpsyko101/MotorTownMods) | For servers |
| Warrior Cats: Clans of the Forest | [Clan tools](https://github.com/kyotozx/warrior-cats-clan-tools) | |
| RV There Yet? | [Gear hotkeys](https://github.com/bitterbutt/RVThereYet-GearHotkeys) | |
| Abyssal Lapidary | [Sorting and more](https://github.com/lantijungh/abyssal-lapidary-mods) (5 mods) | |
| MECCHA CHAMELEON | [Field of view](https://github.com/TakoKylo/MecchaChameleon-FOVControl) | |
| Several | [UE4SS Bakery](https://github.com/CookiePLMonster/UE4SS-Bakery) | |
| Several | [HDR scripts](https://github.com/marat569/HDRUE4SS) | Made for Windows graphics. Use the console's HDR |

Not every game in this list is on the PS5. They're here because they show what the script engine can take.

## Still waiting for a first try

These pass on the test setup, which is a PC with stand-in games: C# scripts for Unity games, GTA IV scripts, Skyrim plugins, mods inside packed game files, merging, OpenIV and FOMOD installers, mod updates, and Save a report. A result for any of them is very welcome.
