# Games worth trying

Popular PS5 games that also have a PC version and an active mod scene, grouped by what MADHOUSE already knows how to do. **Nothing here is confirmed unless it is on the [tested list](TESTED.md).** The group only says which part of MADHOUSE would do the work.

## Unreal games

What fits: `.pak` `.ucas` `.utoc` mods, UE4SS Lua scripts, ReShade presets, graphics tweaks. This group comes first, because it is the only one with results from a real PS5.

| Game | Good first mod to try |
|---|---|
| Stellar Blade | A small outfit or colour `.pak` |
| Hogwarts Legacy | A small UE4SS Lua script |
| Clair Obscur: Expedition 33 | A gameplay `.pak` that only changes numbers |
| Oblivion Remastered | A UE4SS Lua script. `.esp` plugins also belong to this game, and they are untested here |
| Palworld | A UE4SS Lua script |
| Black Myth: Wukong | A small `.pak` |
| Phantom Blade Zero | A UE4SS Lua script |
| Silent Hill 2, S.T.A.L.K.E.R. 2, Borderlands 4, Tekken 8 | A small `.pak` |

Blueprint mods (LogicMods) and UE4SS mods written in C++ don't run.

## Unity games

What fits: C# mods for BepInEx, MelonLoader and Unity Mod Manager.

| Game | Good first mod to try |
|---|---|
| Hollow Knight: Silksong | A small BepInEx plugin, such as one that always shows your place on the map |
| Subnautica, Cult of the Lamb, DREDGE | A small BepInEx plugin |

## Bethesda games

What fits: `.esp` `.esm` `.esl` `.pex` and data files. PC textures and animations need converting first, which MADHOUSE can't do yet.

Skyrim Special Edition, Fallout 4.

## GTA IV

The PS5 port made from the Xbox 360 game runs `.net.dll` and Lua scripts, and takes data files such as `handling.dat`. Plugins (`.asi`) change the PC program, so they need the port that runs the PC version.

## Not ready

| Game | Why |
|---|---|
| Cyberpunk 2077, Baldur's Gate 3, The Witcher 3 | Big mod scenes, but their script systems aren't supported. Mods that only replace files may go in |
| Resident Evil 4, Monster Hunter Wilds, Street Fighter 6 | REFramework scripts aren't supported. Mods that only replace files may go in |
| GTA V | Scripts are recognised, but the PS5 version's own functions aren't known yet |
| Online games | Don't mod these. You can lose your account |

Tried one? [Send the result](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose), good or bad.
