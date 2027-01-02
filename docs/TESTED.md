# Test results

[Back to the front page](../README.md)

- [On a real PS5](#on-a-real-ps5)
- [Mods from Nexus](#mods-from-nexus)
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
| Mafia: The Old Country | Private test scripts | UE4SS Lua | ✅ | Gameplay scripts run through whole fights |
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

## Mods from Nexus

The mods' own files, as downloaded, added to MADHOUSE 0.9.35 on the test setup. 🧪 goes in and passes, **not tried on a PS5 yet** · ⚠️ only partly · ❌ doesn't work, and why.

| Game | Mod | Result | Notes |
|---|---|---|---|
| Clive Barker's Hellraiser: Revival | No Intro 0.3 | 🧪 | `.pak` `.ucas` `.utoc` |
| Clive Barker's Hellraiser: Revival | Female Cultist Revealed | 🧪 | `.pak` `.ucas` `.utoc` |
| Clive Barker's Hellraiser: Revival | Ketamine Menu 0.4.15 | 🧪 | One `.dll`. In a small stand-in game it starts, finds the engine and sets its hooks |
| Clive Barker's Hellraiser: Revival | Fullscreen Cutscenes 16x9 0.2.2 | ⚠️ | `.addon64`. In a small stand-in game it gets ready and its drawing hook runs. The part for video cutscenes should work. The part for cutscenes the game draws itself probably won't, it looks for PC code |
| LEGO Batman: Legacy of the Dark Knight | Clean HUD, Glide & Grapple Overhaul, More Traffic, No Radio Interruptions, Realistic Vehicle Handling | 🧪 | `.pak` `.ucas` `.utoc` |
| LEGO Batman: Legacy of the Dark Knight | ArkhamCamera, Yonn's BetterCrimes | 🧪 | Lua scripts. BetterCrimes also wants LOTDK Expanded, a Windows program, so the police officers stay as they are |
| LEGO Batman: Legacy of the Dark Knight | Heroes in Mayhem, Dimensions Pack | ❌ | Need LOTDK Expanded, which only exists for Windows |
| 007 First Light | [Skip Intro](https://github.com/atampy25/fl-skip-intro) 1.2.0 | 🧪 | Built on the console from your own game. Checked on made-up files in the game's format, not on the real ones |
| 007 First Light | Gore 1.0.4 | ❌ | Made for one exact PC version, and draws with PC graphics. It installs, but won't do anything |
| Marvel's Spider-Man 2 | CheatsMenu 1.0.1 with ModSettings 1.0.6 | ❌ | Both look for the PC version's code, which is different on PS5 |
| GTA IV, PC version through Wine | Character Switch 1.0.2 | 🧪 | Placed with its script hooks. Whether it runs depends on the port |
| GTA IV, PC version through Wine | Dismemberment IV 1.1 | 🧪 | The same |
| GTA IV, PC version through Wine | PRGS 3.1 | 🧪 | Its sounds go into the game's `.rpf`. Turning it off gives back the same bytes |
| GTA IV, made from the Xbox 360 game | Character Switch, Dismemberment IV | ❌ | They change the PC program, which this port doesn't have |
| GTA IV, made from the Xbox 360 game | PRGS | ❌ | PC sound files. This port stores its sounds another way |

## Checked on a PC

Real open-source script mods, run through MADHOUSE's installer and compared with what its script engine offers. Each one's `main.lua` lands in the right place and every script file can be read. The UE4SS commands they use exist, except `ImportText`, which OverchargeReimagined and Easier Parry use, so part of those two won't work. **That doesn't prove they work in the game.** It means nothing on MADHOUSE's side is known to stop them, apart from the notes.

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
| Clair Obscur: Expedition 33 | [Parry timing circle](https://github.com/streeg/Riposte) | New in 0.9.15 |
| Clair Obscur: Expedition 33 | [Skip intro](https://github.com/evilbananas/Expedition33-SkipIntro) | New in 0.9.15 |
| Clair Obscur: Expedition 33 | [PS5 button pictures](https://github.com/evilbananas/Expedition33-ControllerIconSwap) | New in 0.9.15 |
| Clair Obscur: Expedition 33 | [Weapon fix](https://github.com/Reagent0/SiresoFixMod) | New in 0.9.15 |
| Clair Obscur: Expedition 33 | [Overcharge skill](https://github.com/AmethystTower/OverchargeReimagined) | New in 0.9.15 |
| Silent Hill 2 | [Collectible map](https://github.com/cheria18/SH2InteractiveMap) | New in 0.9.15 |
| Silent Hill f | [Panel. Its PC program is left out](https://github.com/Lumin0usX/SHf-Nuvelmanager) | New in 0.9.15 |
| S.T.A.L.K.E.R. 2 | [Cheat menu. Its memory patches need a PC program](https://github.com/Jackzxy123/stalker2-CheatMenu) | New in 0.9.15 |
| Lies of P | [Wider perfect parry](https://github.com/Gharantes/lies-of-p-perfect-parry-extender) | New in 0.9.15 |
| Lies of P | [Boss access](https://github.com/mattdavida/LiesofP-UltimateAccess) | New in 0.9.15 |
| The Blood of Dawnwalker | [Endless stamina](https://github.com/KintaroModding/dawnwalker_infinitestamina_ue4ss) | New in 0.9.15 |
| The Blood of Dawnwalker | [Carry weight](https://github.com/archibald-carrion/Dawnwalker-Carry-Weight-Mod) | New in 0.9.15 |
| The Blood of Dawnwalker | [Shadowstep](https://github.com/Fitchers/Unlimited-Shadowstep-Dawnwalker) | New in 0.9.15 |
| The Blood of Dawnwalker | [Target lock](https://github.com/Fitchers/TrueTargetLock) | New in 0.9.15 |
| The Blood of Dawnwalker | [Quick-time events](https://github.com/poke900310-lgtm/AutoQTE) | New in 0.9.15 |
| The Blood of Dawnwalker | [Easier parry](https://github.com/my-mods/Easier-Parry-and-Dodge-While-Blocking) | New in 0.9.15 |
| The Blood of Dawnwalker | [Next quest step](https://github.com/RaPoZaUm/NextStep) | New in 0.9.15 |
| The Blood of Dawnwalker | [Map markers](https://github.com/Miabeyefendi/ValeSangora-InGameMap) | New in 0.9.15 |
| The Blood of Dawnwalker | [Autosave](https://github.com/lucashort7/tbdw-autosave) | New in 0.9.15 |
| The Blood of Dawnwalker | [Several small ones](https://github.com/penicius-code/blood-of-dawnwalker-mods) | New in 0.9.15 |
| The Blood of Dawnwalker | [Vampiric urges](https://github.com/KarolinaSerpatowska/Mod-Dangerous-Vampiric-Urges) | New in 0.9.15 |
| Mortal Shell II | [Minimap, codex, checklist](https://github.com/KalilaViolette/mortalshell2-mods) | New in 0.9.15 |
| Wuchang: Fallen Feathers | [Auto parry and dodge](https://github.com/ngodn/wuchangff) | New in 0.9.15 |
| Star Wars Jedi: Fallen Order | [Mod menu](https://github.com/NyikoPack/VaderPack) | New in 0.9.15 |
| Remnant II | [Cheats](https://github.com/mattdavida/CheatMod-for-Remnant-2) | New in 0.9.15 |
| Ready or Not | [Recoil](https://github.com/AXC000001/RoN-Black-Recoil) | New in 0.9.15 |
| Ready or Not | [Sight adjustment](https://github.com/xtd1145/ReadyOrNot-MilZero) | New in 0.9.15 |
| Ready or Not | [Objective panel](https://github.com/Nokama0/ReadyOrNot-MissionObjectiveCounter) | New in 0.9.15 |
| Ready or Not | [Team autopilot](https://github.com/SDCOM-0415/RON_SWAT-Autopilot) | New in 0.9.15 |
| Stellar Blade | [Play as others](https://github.com/Warexpor/stellar-blade-play-as) | New in 0.9.15 |
| Stellar Blade | [Photo mode camera](https://github.com/lunastera/SBPhotoModeCutsceneFreecam) | New in 0.9.15 |
| Stellar Blade | [Collectible pins](https://github.com/ldallacqua/stellar-blade-collectiblepins) | New in 0.9.15 |
| Stellar Blade | [Companions](https://github.com/LingYi-Liang/StellarBladeCompanions) | New in 0.9.15 |
| Palworld | [Base logistics](https://github.com/tsk-yagi/EnhancedBaseLogistics) | New in 0.9.15 |
| Hogwarts Legacy | [Chest finder](https://github.com/Siriys000/CCF-UE4SS) | New in 0.9.15 |
| Hogwarts Legacy | [Spell unlocker](https://github.com/liufangrui1105/HogwartsLegacy-SpellUnlocker) | New in 0.9.15 |
| Tony Hawk's Pro Skater 3 + 4 | [HORSE start spots](https://github.com/maxvantage/thps-horse) | New in 0.9.15 |
| Sifu | [Co-op. Needs a PC program](https://github.com/mashburnn/tailcoop) | New in 0.9.15 |

Not every game in this list is on the PS5. They're here because they show what the script engine can take.

**0.9.40:** menu inside the game (drawing, buttons, changes reaching the game), changes while a game runs, messages, PS2 images checked file by file, games on USB and extended drives, working titles with 2 LEGO Batman mods, Read it now, updating by itself.

## Still waiting for a first try

- Everything new in 0.9.40 and 0.9.41.

These pass on the test setup, which is a PC with stand-in games: C# scripts for Unity games, GTA IV scripts, Skyrim plugins, mods inside packed game files, merging, OpenIV and FOMOD installers, mod updates, Save a report, Blueprint mods, split screen, DualShock 4 controllers (MADDS4), PS4 games on extended storage, and using MADHOUSE away from home. A result for any of them is very welcome.
