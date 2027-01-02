# Will it work with my game?

[Back to the front page](../README.md)

Popular games with a PC mod scene that also run on the PS5. **Only games marked ✅ were tried on a real PS5.** The rest is worked out from the game's engine, the kind of mods people make for it, and what MADHOUSE can do today. Tried one? [Tell us](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose), good or bad.

| | |
|---|---|
| ✅ | Tried on a real PS5 and works |
| 🟢 | Likely. MADHOUSE already does what this game's mods need |
| 🟡 | Maybe. Some kinds of mods fit, others don't |
| 🔴 | Not yet. The mods need something MADHOUSE can't do |

ReShade presets can be tried with any native PS5 game here, whatever its colour. Don't mod online games: you can lose your account.

## Unreal games

What fits: Lua scripts (UE4SS), `.pak` `.ucas` `.utoc` mods, graphics tweaks. Scripts and mods that only change numbers are the best first try. New models and textures are often built only for PC. Blueprint mods (LogicMods) and Windows plugins (`.dll`, `.asi`) can run too, not confirmed on a console yet. UE4SS mods written in C++ don't run.

| Game | | Good first mod |
|---|---|---|
| Mafia: The Old Country | ✅ | A ReShade preset, then a Lua script |
| Clive Barker's Hellraiser: Revival | 🟡 | A small `.pak`, such as an intro skip. [Mods checked so far](TESTED.md#mods-from-nexus) |
| Stellar Blade | 🟢 | A Lua script. Outfits are 🟡 |
| Hogwarts Legacy | 🟢 | A small Lua script |
| Clair Obscur: Expedition 33 | 🟢 | A gameplay `.pak` that changes numbers |
| Palworld | 🟢 | A Lua script, in your own world only |
| Black Myth: Wukong | 🟢 | A small `.pak` |
| Phantom Blade Zero | 🟢 | A Lua script |
| S.T.A.L.K.E.R. 2 | 🟢 | A `.pak` that changes `.cfg` values |
| Oblivion Remastered | 🟡 | A Lua script. `.esp` plugins are untested here |
| Silent Hill 2 | 🟢 | A small `.pak` |
| Silent Hill f | 🟢 | A small `.pak` |
| Metal Gear Solid Delta: Snake Eater | 🟢 | A Lua script |
| Borderlands 4 | 🟡 | A small `.pak`, offline |
| Tekken 8 | 🟡 | Outfits need PS5 models. Offline only |
| Final Fantasy VII Rebirth, Remake Intergrade | 🟡 | A `.pak` that changes numbers |
| Star Wars Jedi: Survivor, Fallen Order | 🟢 | A gameplay `.pak` |
| Lies of P | 🟢 | A gameplay `.pak` |
| Remnant II | 🟡 | A Lua script, alone |
| Atomic Heart | 🟢 | A gameplay `.pak` |
| Dead Island 2 | 🟢 | A gameplay `.pak` |
| RoboCop: Rogue City | 🟢 | A gameplay `.pak` |
| Lords of the Fallen | 🟡 | A gameplay `.pak`, offline |
| Wuchang: Fallen Feathers | 🟢 | A Lua script |
| Little Nightmares III | 🟢 | A Lua script |
| Silent Hill: Townfall | 🟢 | A Lua script |
| Tony Hawk's Pro Skater 3 + 4 | 🟡 | A Lua script, offline |
| Mortal Shell II | 🟢 | A Lua script |
| The Blood of Dawnwalker | 🟢 | A Lua script |
| Pacific Drive | 🟢 | A Lua script |
| Stray | 🟢 | A Lua script |
| The Ascent | 🟢 | The first person Lua mod |
| Grounded | 🟢 | A Lua script |
| Abiotic Factor | 🟢 | A Lua script |
| Subnautica 2 | 🔴 | Not on the PS5 yet. Its Lua mods pass here, for when it is |
| Satisfactory | 🔴 | Its mod loader is a C++ plugin |
| Ready or Not | 🟡 | A `.pak`, alone |
| Days Gone Remastered | 🟡 | A `.pak` that changes numbers |
| Kena, Sifu, Returnal | 🟡 | A small `.pak` |
| Ghostwire: Tokyo, Hi-Fi Rush | 🟡 | A small `.pak` |

## Unity games

What fits: C# mods for BepInEx, MelonLoader and Unity Mod Manager. They pass on the test setup and still need their first try on a real PS5, so everything here is 🟡 for now.

| Game | | Good first mod |
|---|---|---|
| Hollow Knight: Silksong | 🟡 | A small BepInEx plugin, such as one that always shows your place on the map |
| Hollow Knight | 🟡 | A small mod without its own mod loader |
| Subnautica, Below Zero | 🟡 | A small BepInEx plugin |
| Cult of the Lamb | 🟡 | A small BepInEx plugin |
| DREDGE | 🟡 | A small plugin |
| Slime Rancher 2 | 🟡 | A MelonLoader mod |
| Dave the Diver | 🟡 | A BepInEx plugin |
| Risk of Rain 2, Vampire Survivors | 🟡 | A small plugin, offline |
| Outer Wilds, Tunic, Inscryption | 🟡 | A small plugin |
| Cities: Skylines Remastered | 🔴 | Its mods use the PC version's own mod system |

## Bethesda games

What fits: `.esp` `.esm` `.esl` `.pex` and data files. Script extenders (SKSE, F4SE, SFSE) are Windows programs and don't run.

| Game | | Notes |
|---|---|---|
| Skyrim Special Edition | 🟡 | Plugins and scripts. PC textures and animations must be converted first, which MADHOUSE can't do yet |
| Fallout 4 | 🟡 | Plugins. Textures as above |
| Starfield | 🟡 | Plugins. Nothing has been checked yet |

## Games that keep their data in ordinary files

What fits: mods that swap or change files. MADHOUSE opens the archives itself and merges two mods that touch the same settings file.

| Game | | Notes |
|---|---|---|
| Kingdom Come: Deliverance II | 🟡 | Its `.pak` files are zips with readable settings, a good match |
| Dying Light 2, Dying Light: The Beast | 🟡 | Same kind of archive |
| SnowRunner, Expeditions | 🟡 | Same kind of archive, with cars in readable text |
| No Man's Sky | 🟡 | PSARC archives. The PS5 files may be packed differently. Offline |
| Baldur's Gate 3 | 🟡 | Data mods may fit. Script Extender mods don't |
| The Witcher 3 | 🟡 | Script and settings mods may fit. Textures don't |
| Far Cry 6 | 🟡 | FAT/DAT archives open. The mods are often made with PC tools |
| Marvel's Spider-Man 2 | 🟡 | `.stage`, `.suit` and `.modular` mods. With a mod on, the game stopped with APR_FATAL_ERROR_ASYNC on a real PS5 (0.9.31), cause not found yet. PC textures and models may look wrong. Script mods such as CheatsMenu don't work, they look for the PC version's code |
| 007 First Light | 🟡 | `.rpkg` mods, and Simple Mod Framework mods that only change values. PC textures, models and sounds may be wrong |
| Hitman (World of Assassination) | 🟡 | `.rpkg` mods. Nothing has been checked with the real game yet |
| Ratchet & Clank: Rift Apart | 🟡 | `.stage` mods, if its index matches |
| Farming Simulator 25 | 🟡 | The official mods in the game are the easier way |

## Not yet

| Game | Why |
|---|---|
| Spider-Man Remastered, Miles Morales | They use an older kind of index that MADHOUSE can't change yet |
| Cyberpunk 2077 | Its big mods need REDmod, redscript and CET, all Windows programs |
| Resident Evil 2, 3, 4, 7, Village and Requiem, Monster Hunter Wilds, Devil May Cry 5, Street Fighter 6, Dragon's Dogma 2 | REFramework scripts aren't supported. Loose file mods are made for PC file versions |
| Elden Ring, Nightreign | Mods are loaded by a Windows program, and the game is online |
| God of War Ragnarök, The Last of Us, Horizon, Ghost of Tsushima, Death Stranding | PC mods change the PC version's own packed files |
| GTA V | Scripts are recognised, but the PS5 version's own functions aren't known yet |
| Assassin's Creed, Red Dead Redemption, DOOM: The Dark Ages, Metro | Their archives aren't supported |
| Gran Turismo 7, Forza Horizon 5, Helldivers 2, EA Sports, newer Call of Duty games | Online games. Leave them alone |

## Ports and loaders made by fans

| Game | | What fits |
|---|---|---|
| GTA VI | 🟡 | Plugins and Luau scripts made for VIModLoader. MADHOUSE fetches and starts it |
| GTA IV, made from the Xbox 360 game | 🟡 | `.net.dll` and Lua scripts, and data files such as `handling.dat`. ScriptHook `.asi` plugins run in the translator. Plugins that change the PC program, and PC sound mods, don't work |
| GTA IV and other Windows games through Wine | 🟡 | `.asi`, `.dll`, scripts, loose files, and mods inside `.img` and `.rpf` files, if the port can run them |
