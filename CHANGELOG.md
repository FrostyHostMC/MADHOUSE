# Changelog

Newest first. Each version says what is new, what is fixed, and what is still broken.

## In progress

- ReShade effect files (`.fx`). [Presets already work on a real PS5](docs/TESTED.md). They're rebuilt from the values inside them. Running the effect files themselves is the next step: a [test tool](src/ue/fxc) turns 52 of 53 of them into PS5 graphics code, but it isn't in the app yet.
- Windows plugins that change the inside of a function, or draw with the PC's graphics (Direct3D menus).
- Skyrim texture mods.
- GTA IV scripts that come as `.cs` source code.

## 0.9.55 beta (January 2, 2027)

- Changed: an update is only saved. It starts the next time MADHOUSE is loaded. A PS5 went down while 0.9.54 was taking over from an older version, and then had to be reset. The cause isn't confirmed, so the whole swap is gone.
- Fixed: the pipe the SDK uses for system memory was still pointed there when MADHOUSE, its connection part or the controller part closed, and the console then freed memory that wasn't theirs. They hold it open now (`hold.h`).
- New: every step of the start is written to `/data/madhouse/trail.txt` first. If the console goes down, the next start keeps it as `trail-crash.txt` and says so in Logs.
- Fixed: Update is refused while any game is open.
- Updating from inside the app is paused on GitHub until this has been checked on a real PS5.

## 0.9.54 beta (January 2, 2027)

- New: PC mods and maps for Black Ops III are read for shader sets they use but don't carry. Only then does MADHOUSE mention `core_common.ff`.
- Not yet tried on a real PS5.

## 0.9.53 beta (January 2, 2027)

- Fixed: every Black Ops III map and mod made for PC asked for the PC game's zone files. Only Zombies maps can't start without them, and only without `zm_levelcommon` (8 files). The others cost looks, and the message says so.
- Not yet tried on a real PS5.

## 0.9.52 beta (January 2, 2027)

- New: Unreal's event dispatcher is found when the compiler has rearranged how it calls a function, as in Unreal 5.6 games.
- Fixed: where a function keeps its address was read wrong in some games, so hooks there couldn't work. Games are studied again after this update.
- New: Unreal mods are compared with the game's own copies of the files they replace. Files made before the game's last update are counted and named.
- Not yet tried on a real PS5.

## 0.9.51 beta (January 2, 2027)

- Fixed: nexHEN hung or closed while loading MADHOUSE into a game it holds at its start. MADHOUSE's part used `pthread_setspecific`, for which nexHEN reads system code that newer firmware locks. It doesn't use it anymore.
- New: if starting with the game doesn't work once, MADHOUSE joins the old way from then on.
- Fixed: MADHOUSE kept asking a nexHEN that had stopped.
- Removed: interface sounds and music.
- Changed: samples of Unreal games need the game to be open, and the app says so.
- Not yet tried on a real PS5.

## 0.9.50 beta (January 2, 2027)

- Fixed: the update check could say "latest version" for up to five minutes after a release. It now reads the newest commit on GitHub, and falls back to the old way if GitHub doesn't answer.
- Changed: MADHOUSE looks for its own updates every hour.

## 0.9.49 beta (January 2, 2027)

- New: CoD-x 5.00 and newer releases, by itself. `auto_update 0` in CoD-x's console turns that off here too.
- New: Modern Warfare 2 Campaign Remastered.
- Fixed: script mods for Black Ops III asked for the PC game's zone files, which they don't need.
- Not yet tried on a real PS5.

## 0.9.48 beta (January 2, 2027)

- Fixed: mods were taken for another game because of files every mod can have. Project folders, short names and file types now decide, and Unreal mods only go to Unreal games.
- New: apps and homebrew have their own list. What you set by hand is in `/data/madhouse/kinds.txt`.
- New: Unreal mods are checked against the classes and files of your version of the game.
- New: **Save a sample** for Unreal games, with the game open, holds the game's own copies of the assets your mods replace.
- New: background music. `tools/lofi.py` makes it.
- Not yet tried on a real PS5.

## 0.9.47 beta (January 2, 2027)

- New: with nexHEN 2.00 or newer, each game with scripts or picture settings gets one line in `/data/nexHEN/plugins.ini`, so nexHEN starts MADHOUSE's part while it holds the game. The line goes away when the mods are off. If the console goes down during such a start, MADHOUSE goes back to the old way. Older versions of nexHEN are left alone.
- Fixed: "nexHEN isn't running" came after 12 seconds. MADHOUSE now asks for up to five minutes.
- Fixed: when a game closed before nexHEN answered, nothing was written down. The log says so now.
- Fixed: the pages said nexHEN wasn't there when only its settings files were missing.
- Fixed: a menu that couldn't be drawn kept the controller until Circle was pressed.
- Changed: scripts switched on while the game runs join it, instead of asking for a restart. File mods still need one.
- Changed: after an update of MADHOUSE, the mods of all games are set up one right after the other. There was a 20 second pause between them.
- New: loading bar in the game, with a switch.
- New: the log names the mods that were on when a game closes within a minute.
- New: interface sounds as MP4 and M4A files, for the PS5's browser. Your own sound files only play through the older ways.
- Known: LEGO Batman's event system isn't found yet, so scripts and C++ mods don't run in that game.
- Not yet tried on a real PS5.

## 0.9.46 beta (January 2, 2027)

- New: MADHOUSE's own UE4SS for C++ mods in PS5 Unreal games (`src/ue/ue4ss.inc`). Mods are found by `dlls/main.dll` or `dlls/<name>.dll`. About 290 entries of UE4SS's C++ interface are there: objects, names, text, memory, properties with import and export, searching, Lua, keys and log output.
- New: C++ mods can take part in engine ticks, every event (ProcessEvent), BeginPlay, EndPlay, InitGameState, new objects and Blueprint functions. MADHOUSE finds each place in the running game by what it does. The log says where, or that it wasn't found.
- New: a mistake inside a C++ mod stops that mod only. A mistake in the game's own code after a wrong value from a mod can still close the game.
- New: `package.loadlib` for a mod's own library, `io.popen` for folder lists (`dir`), and Windows-style script paths in `debug.getinfo`.
- Not there: UE4SS's window on the PC and its tabs, LoadMap callbacks, and things only few mods use. A mod that asks for them is left out with the reason.
- Not yet tried on a real PS5. Not in the PS4 version.

## 0.9.45 beta (January 2, 2027)

- New: a help box for every setting, for the main buttons of a game and for the effects of a preset. Shows on pointing, on controller focus, and on tapping a setting's name on a phone.
- Fixed: joining the app on screen for sound. The function was looked up in the wrong place, so logs said "this firmware can't join apps" on every console. With no app on screen it joins the PS5's own menu.
- Fixed: the flash on a button press was drawn outside the page when the press came without a position, as with a controller. It now shows in the middle of the button, and a little longer.
- New in the README: where the PS4 version stands.
- Not yet tried on a real PS5.

## 0.9.44 beta (January 2, 2027)

- Fixed: after an update of MADHOUSE, mods set up by an older version could stop working until they were switched off and on. Every game's mods are judged and put in place again once, in the background, whether they're on or off.
- Fixed: picture effects, the frame rate counter and the in-game menu were missing when the game had set up its screen before MADHOUSE joined. The wait before joining went from 2.5 to 0.6 seconds. It gets shorter for a game where that was still too late, and longer for one that closes while starting.
- Changed: mods stay on over a restart. They turn off for a game if the console went down within five minutes of opening it with mods, or while the in-game part was starting.
- New: a game that's opened while MADHOUSE runs is read by itself, also without mods. Its program is studied at the same time, so script mods can start the first time. Looks up how many mods Nexus Mods has, and again after a week.
- New: **Logs** page. One log for each of the last 30 times a game ran, and everything MADHOUSE said. Repeated lines are counted instead of listed. Home addresses are taken out.
- New: message switches for games opening, what runs, scans and new mods, and updates.
- Changed: messages are at most about 80 characters. The full text is in Logs.
- Changed: Settings, Picture and the game page are split into tabs. Split screen moved to Picture.
- Not yet tried on a real PS5.

## 0.9.43 beta (January 2, 2027)

- New: the object list and name table of an Unreal game are found by their contents while it runs, when its code doesn't show them. Also knows entries that keep the object at 0x8, as since Unreal 5.6.
- New: ReShade `LUT`, `MultiLUT` and `ApplyLUT` with the `.png` a preset brings, and `SimpleGrain`.
- New: preset strength of 150% and 200% for colours.
- New: **Clean up this game**. Turns everything off, forgets what MADHOUSE noted about the game, and moves any other patch folder for it to `/data/madhouse/put-aside`. Saves aren't touched.
- Changed: an Unreal mod that only brings new files from another project name is accepted.
- Changed: clearer reasons for C++ parts of UE4SS mods, and for ReShade presets in PS4 games. Neither works yet.
- Not yet tried on a real PS5.

## 0.9.42 beta (January 2, 2027)

- New: Call of Duty Black Ops III, Ghosts, Advanced Warfare and Modern Warfare Remastered (PS4 versions) through CoD-x 4.00. MADHOUSE downloads it, checks it, and adds it to the plugin list of nexHEN or GoldHEN for that game. The line goes again when the game's last mod is off.
- New: Black Ops III maps and mods made for PC are accepted. CoD-x converts them while they load. MADHOUSE says so when the files they need from the PC game are missing, and takes those in a zip. Files go to `/data/CoD-x` now. What MADHOUSE put in `/data/BO3-Customs` moves there.
- New: textures in PC mods for Unreal games are put in the order the PS5 stores them in, and packed again. Cube maps, texture arrays and sizes that need padding are left as they were.
- New: Play turns mods back on that are only off because the PS5 restarted. Not after the console went down within five minutes of the game opening with them.
- New: Luau scripts for GTA VI get `vise-luau.asi` 1.3.0 from VISE's own release.
- Fixed: **Keep mods on every time** changed "Start with the console" instead, so mods were always off after a restart. Please set both switches again if you used them.
- Known: a Windows plugin for a game that isn't Unreal still needs the PC game's `.exe` once. Plugins that draw with the PC's graphics don't work.
- Not yet tried on a real PS5.

## 0.9.41 beta (January 1, 2027)

- New: all ReShade presets of a game in one list, in the app and in the menu inside the game. Choosing one switches the other presets off, without closing the game.
- New: a switch for each effect in a preset.
- New: the menu inside the game has pages (L1 and R1), a choice of 8 button combinations, and an off switch that leaves mods and settings alone. Mods get no button presses while it's open.
- New: messages use the PS5's own cards at the top right, with a picture. Falls back to the old ones by itself. Switch: **Settings > Messages at the top right**.
- New: Black Ops III on PS4: converted maps and mods are placed for BO3-Customs. The SPRX itself isn't included.
- Changed: Resolution scale is now called Upscaling, with names like Quality and Performance. It uses the game's own upscaler. DLSS itself needs an NVIDIA card.
- Fixed: a mod whose main file can't be used said "Ready, except 1 file".
- Fixed: PS4 games MADHOUSE hadn't read yet were called PS5 games.
- Fixed: error 0x80020060 at Play now says what it means: the jailbreak that's running can't unlock that game's package.
- Known: models and textures made for PC can look checkered on PS5, because the PS5 stores textures in another order.
- Not yet tried on a real PS5.

## 0.9.40 beta (January 1, 2027)

- New: a menu inside running PS5 games (hold L3 and R3). It comes along when a picture setting or script mod is on, or always with **Picture > MADHOUSE menu in the game**. The game gets no buttons while it's open. Needs nexHEN.
- New: mods can be switched while the game runs. MADHOUSE remembers it and does it when the game closes.
- New: messages when a game starts: mods that are in, what runs and what doesn't. Switch: **Settings > Messages in games**.
- New: PS2 disc images (`.iso`) in `/data/PCSX2/games` and on USB or extended drives show up as games. Mods go into a second image named "(MADHOUSE)", so it needs that much free space. `.pnach` files go to the cheats or patches folder and texture packs to the texture folder of PS5SX2. Switch those two on in PS5SX2. Files that aren't on the disc can't be added.
- New: **Read it now** for installed games MADHOUSE hasn't seen inside yet.
- New: MADHOUSE installs its own updates when no game is open. Switch: **Settings > Update MADHOUSE by itself**.
- Fixed: Unreal mods were refused when the PS5 version uses a working title as its folder name.
- Fixed: the frame rate counter only showed with a frame rate limit.
- Fixed: games in other folders on USB and extended drives weren't found.
- Changed: script mods and picture settings no longer need to be unlocked per game. If the console goes down while one runs, that game is still locked until you allow it again.
- Save a report: says what was and wasn't found in the game's engine (`engine.txt`).
- Not yet tried on a real PS5.

## 0.9.39 beta (January 1, 2027)

- New: `.utoc` `.ucas` mods for installed games (packages) go into the game's own containers. Needs one start of the game first, so MADHOUSE can copy what it needs. Checked piece by piece on a stand-in with 6 real mods, including one of 270 MB. Not yet tried on a real PS5.
- Limits: containers that are locked, or where none is small enough to copy (1.5 GB), can't take mods this way. Mods that are only a `.pak` can't either. The same mods can work with the game in folder form. MADHOUSE says so when it happens.
- New: MADHOUSE looks at what the console shows an installed game, and puts it in the report (`reach.txt`, `containers.txt`).
- New: a safety net under split screen. Seen on a real PS5 in Mafia: The Old Country, where making the second player crashed the game. Not yet tried on a console.
- Fixed: readme and license files of Unreal mods were laid over the game.
- New ReShade effects: prod80 Selective Color v2, Letterbox. Lilium's HDR tools are skipped, and the other effects of the preset run.

## 0.9.38 beta (January 1, 2027)

- Fixed: installed games (packages) never had their program studied, because they're closed and locked when a mod is switched on. The message was "MADHOUSE has no notes about this game yet". It now happens when the game starts: from its files, or from memory when the file is locked. What had to wait is finished when the game closes.
- Fixed: the file loader stopped at "one step is missing" in games that bring their own libraries, because those were only kept for some games.
- Fixed: Unreal games were told to add the PC program when it was MADHOUSE's own notes that were missing.
- A picture choice can be made while an installed game is closed.
- Save a report: says why a program couldn't be read.
- Checked on a stand-in console with a locked program, not yet on a real PS5.

## 0.9.37 beta (December 30, 2026)

- Crash notes: where in the game it happened is written first, so it's there even when the rest fails.
- Save a report: also lists the files MADHOUSE has laid over the game, and whether the file loader is in place.
- Known: Marvel's Spider-Man 2 stopped with APR_FATAL_ERROR_ASYNC with a mod on, seen on a real PS5 with 0.9.31. The cause isn't found yet.

## 0.9.36 beta (December 30, 2026)

- Fixed: UE4SS Lua mods that call `Property:GetClass()` or `Property:GetFullName()` stopped with an error. Both now work as they do in UE4SS. Checked in the test engine, not yet on a console.

## 0.9.35 beta (December 30, 2026)

- Fixed: when one mod couldn't be built, its message also came up while adding another mod.
- Docs: a list of mods by name with what works and what doesn't, 007 First Light, Hitman, Hellraiser and GTA VI on the games page, and outdated lines about Blueprint mods corrected.

## 0.9.34 beta (December 30, 2026)

Tested on a PC only, not on a PS5 yet.

- ReShade add-ons (`.addon64`) that only use ReShade to get started run in the plugin runner. Those that draw through ReShade are refused with the reason.
- Plugins that study an Unreal game themselves (default objects, the text a function uses, entries in a class's table) find what they look for, and hooks they put into a class's table are translated.
- 007 First Light: `.entity.patch.json` plans that set values are built on the console. The scene comes out of the player's own game.
- RPF3, the sound archives of the PC version of GTA IV: open, replace, rebuild.
- Mods with options start with the one whose files fit the game best.
- Fixed: a mod that couldn't be built was still reported as on, without the reason.
- Still broken: plugins that need one exact PC version of a game, ReShade effect files, and GTA IV plugins for the PC program on the Xbox 360-based port.

## 0.9.33 beta (December 30, 2026)

- MADDS4: DualShock 4 and some other controllers in PS5 games, with start, stop and start by itself. Settings, PS4 controllers. Not tested on a console by us yet.

## 0.9.32 beta (December 30, 2026)

Tested on a PC only, not on a PS5 yet.

- Fixed: PS4 games installed on extended storage were missing.
- Fixed: nexHEN showed MADHOUSE as stopped after it had restarted itself.
- Fixed: single-file mod menus were refused as ReShade.
- Fixed: logs and settings a Windows plugin keeps open were never saved.
- Fixed: calls after long padding in newer plugins weren't translated.
- Mods are matched to the game they're made for, in the inbox and when added.
- Glacier games (007 First Light, Hitman): `.rpkg` mods.
- Plugins can use a library that comes with another mod.
- Plugins that swap Unreal's function pointers or walk its class tables work.
- Away from home: four message services at once.
- Start with the console, through nexHEN.
- Split screen for Unreal games, as an experiment.
- VIModLoader 0.36.
- Still broken: ReShade add-ons, Simple Mod Framework source mods, GTA IV plugins that only change the PC program.

## 0.9.31 beta (December 30, 2026)

- Windows plugins get the C++ library they need by themselves. Tested on a PC only, not on a PS5 yet.
- Over 200 more Windows functions for plugins.
- Fixed error handling in plugins made with newer Visual Studio versions.
- Fixed plugins stopping while they search the whole game.

## 0.9.30 beta (December 30, 2026)

- Blueprint mods (`LogicMods`) are started in every level, without another loader. Tested on a PC only, not on a PS5 yet.
- Lua mods: maps can be changed, event bindings, `FAnsiString`, `FUtf8String`, `println`, function flags.
- Games are found in more folders and on every USB drive, also one folder deeper.
- Backported PS5 games with a PS4 info file are recognised.

## 0.9.29 beta (December 30, 2026)

- Mod menus and trainers made with Direct3D 11 or 12 draw over the game. Tested on a PC only, not on a PS5 yet.
- The touchpad moves the pointer in them, pressing it clicks.
- Keys of Windows plugins are in the Keys tab and can be changed there.
- Plugins that need memory near the game's program get it in more games.

## 0.9.28 beta (December 30, 2026)

**Fixed**
- Unreal 5.6 games were taken for games without Unreal, so script mods, graphics settings and Windows plugins stayed off in them.
- The two console entries for a class's destructor were only recognised when one calls the other. Most are copies of each other with one more call, and those are recognised now: 5,099 of 5,099 in a real game, with 3 of 3,376 other neighbours mistaken for one.

Checked on a PC against a real game's program. Not tested on a PS5 yet.

## 0.9.27 beta (December 30, 2026)

**Added**
- Windows plugins in Unreal games without the PC program. The object list is handed over in the PC's shape, because consoles pack it tighter.
- Mods that are a single file named like a Windows library.

**Fixed**
- Calls to a class function by its number reached the one before it when the class has a virtual destructor.
- Fractions handed to a console function the map doesn't know could arrive in the wrong place.

**Tried and left out**
- Finding a PC function in the console's game from a plugin's search pattern alone. On 276 known functions it was right for 16 to 40 and wrong for more than 200, so a map stays necessary for games that don't use Unreal.

Tested on a PC with a small engine laid out like Unreal, in both list shapes. Not tested on a PS5 yet.

## 0.9.26 beta (December 30, 2026)

**Added**
- A loader for 64-bit Windows plugins, built into the part of MADHOUSE that runs inside a game. It loads the plugin, answers what it asks of Windows (about 600 functions: memory, threads, files, settings files, text, time, keys, the C library, exceptions), and turns every call between the plugin and the game from the Windows way into the console's and back.
- The mapper is in the app. A PC `.exe` sent to a game's page becomes a map of that game. It also reads what each function takes, so numbers and fractions arrive in the right place.
- Plugins that search the PC program for a pattern find it: MADHOUSE hands over the pieces they look at.
- Maps can be saved, shared and fetched.
- What plugins did, and which buttons their keys got, on the game's page.

**Changed**
- Plugins that MADHOUSE can load are marked "ready to try" where it used to say they can't run.

**Not working yet**
- Plugins that change the inside of a function, or draw with Direct3D. MADHOUSE writes down each one it meets.
- Packed or encrypted PC programs.

Tested on a PC with a test game built twice, for Windows and for another system, and a plugin made for the Windows one: searching, hooks, calls, class functions, variables, callbacks, threads, files and exceptions all worked. Not tested on a PS5, and not with a real game's PC program yet.

## 0.9.25 beta (December 29, 2026)

**Added**
- Mods for loaders that have a console version. The first is VIModLoader beta 0.35 for GTA VI, downloaded once and checked against a fixed checksum. Plugins, their folders, and `mods`, `plugins`, `scripts` and `packages` folders are sorted by themselves. A switch turns the loader off.
- Windows plugins are read for the libraries they need, and the reason they can't run names them.
- Keyboard keys and Xbox buttons in a mod's own text are shown as the PlayStation buttons that do the job.
- Reset its settings, for script mods.

**Removed**
- The line about the phone's or PC's storage in Settings.

Tested on a PC, not on a PS5 yet.

## 0.9.24 beta (December 29, 2026)

**Added**
- The PS5's screen on a phone or PC, in the browser: H.264 at up to 1080p60, sound, a controller on the screen, Bluetooth controllers, touchpad and vibration. Three quality levels. No app to install.
- Use it away from home, without an account: a private link with a key that only the player has. Off until it's switched on.
- MADHOUSE Link (`src/link`), a second program inside `madhouse.elf` that holds these connections. It starts when it's needed.
- A mod that fits none of the game's files but belongs to another installed game goes to that game.
- PS5 storage (free and total) and this device's browser storage in Settings.

**Fixed**
- Files sent from a phone could land in another game when the page changed while they were sending.
- A dropped connection ended an upload. It's tried again now, up to five times a file.
- Messages said a mod "can't run here" when it only didn't fit the chosen game.

**Removed**
- Tailscale. A copy that MADHOUSE had switched on is stopped, and the downloaded file is deleted. Its login data in `/data/tailscale` isn't touched.

Not in the PS4 version. Tested on a PC, not on a PS5 yet.

## 0.9.23 beta (December 29, 2026)

**Added**
- Tailscale in Settings, through [ps5-tailscale](https://github.com/holdmysocks/ps5-tailscale) 0.7.6. MADHOUSE downloads it once, checks it against a fixed checksum, starts it, and starts it again with MADHOUSE. The login code and the state show in Settings. Switching it off stops it.
- On a first start only your own devices are let in. Settings you already had stay.
- Files sent with Taildrop show up under Add a file.

Not in the PS4 version. MADHOUSE's part is tested on a PC, not on a PS5 yet.

## 0.9.22 beta (December 29, 2026)

**Added**
- A translator for Windows plugins, for the GTA IV port made from the Xbox 360 game. It loads a 32-bit `.asi` or `.dll`, runs its x86 code in software (integer, x87, SSE and SSE2) and answers its calls to Windows, the C library and ScriptHook. The game's functions are called by name, for any plugin. Keys get a controller button like in other script mods.
- A switch for the file loader on the game's page. Your choice stays, and MADHOUSE no longer changes it by itself.

**Removed**
- MADHOUSE's own versions of single plugins, and the switches it set for them. The game's settings go back to what they were.

**Fixed**
- Picture looks were locked in games that show their frames from the CPU.

**Not working**
- Plugins that only change the PC program at fixed places, and C++ plugins that rely on catching their own errors.

Checked on a PC: over 100,000 instructions taken from real plugins against another emulator, and a ScriptHook plugin from start to finish. Not tested on a PS5 yet.

## 0.9.21 beta (December 29, 2026)

New:

- `libSceAmpr.sprx` (ampr-emu-ng 0.5.4) is downloaded when a mod needs it, and checked against a fixed checksum. A game that uses the PS5's fast loader and closes twice within 90 seconds of starting with mods on gets it too. If that doesn't help, it's taken out again.
- PS4 games on a PS5 are listed. File mods only.
- A PS4 version, `madhouse-ps4.elf`. Mods go over a game through GoldHEN's `afr.prx`. File mods only, no scripts or picture settings.
- A frame rate counter in the game, at the top right.

Changed:

- Sounds on the PS5 ask to be joined to the app on the screen. The sound test has two more ways.
- Labels: Ready, Ready to try, Can't be used.

Not tested on a console yet.

## 0.9.20 beta (December 29, 2026)

New:

- ReShade effects that need the pixels around a pixel: LumaSharpen, UnsharpMask, HighPassSharp, AdaptiveSharpen, CAS, FilmicSharpen, FineSharp, FXAA, SMAA, Deband, SurfaceBlur, GaussianBlur, Clarity, TiltShift, chromatic aberration, Bumpmapping, FakeHDR and seven blooms. A preset can use up to 14 steps.
- Effects in games that show their frames from the CPU (`sceVideoOutSubmitFlip`).
- If a game leaves no memory for the copies these effects need, the colour effects still run.

Fixed:

- A mod that is on with nothing usable in it now shows as a problem.
- PC sound banks and script source that belongs to an `.asi` say why they can't run in GTA IV built from the Xbox 360 version.

Still missing: effects that need depth (MXAO, SSDO, depth of field), and MotionBlur. Not tested on a PS5 yet.

## 0.9.19 beta (December 29, 2026)

**Added**
- Marvel's Spider-Man 2 still stopped with APR_FATAL_ERROR_ASYNC in 0.9.18. The likely reason: the PS5's own fast loader can't read files that are layered over a game. MADHOUSE can now use the open source stand-in for it, `libSceAmpr.sprx` ([ampr-emu-ng](https://github.com/quer3q/ampr-emu-ng), [ampr_emu](https://github.com/drakmor/ampr_emu)). It isn't included. Add it like a mod, or MADHOUSE finds the copy ShadowMount+ or Kraken Mount already has.
- The game's own fakelib files go along, and a game that brings its own `libSceAmpr.sprx` keeps it.
- If the loader is missing, MADHOUSE says so when you turn a mod on.

Tested on a PC, not on a PS5 yet.

## 0.9.18 beta (December 29, 2026)

**Fixed**
- Marvel's Spider-Man 2 crashed with a mod on (CE-108255-1, APR_FATAL_ERROR_ASYNC). The console reads exactly as many bytes as the game's index says, and PC mods leave the old size there. The size is now corrected for every file.
- MADHOUSE's own archive now ends on a whole 4 KB block, like all 225 of the game's.

**Changed**
- Spider-Man 2 files that would crash the game are left out, and the mod's page says why. That is mostly PC textures of another size than the console's.

After updating, turn your Spider-Man 2 mods off and on once. Tested on a PC, not on a PS5 yet.

## 0.9.17 beta (December 29, 2026)

**Fixed**
- Marvel's Spider-Man 2 mods said "Couldn't read this game's index". The index is over 50 MB, which may not fit in the memory a console app gets, so big files now get memory of their own. A copy of the index is also kept for when the game's files aren't open.
- If the index still can't be read, the mod's page says why.

**Added**
- ReShade: FilmicPass, with the same results as on PC, and Lightroom, which is MADHOUSE's own version and looks close, not identical.
- ReShade: FXAA, SMAA and Deband are skipped instead of counting as missing. They only smooth the picture.
- Save a sample now includes how a game's index is built.

Tested on a PC, not on a PS5 yet.

## 0.9.16 beta (December 29, 2026)

**Fixed**
- Work on a plugin copy that was removed in 0.9.22.

**Added**
- Hits, and why a part can't come off, are in Save a report.

Tested on a PC, not on a PS5 yet.

## 0.9.15 beta (December 29, 2026)

**Added to the Lua script engine**
- Data tables: `FindRow`, `ForEachRow`, `GetRowNames`, `GetRowMap`, `GetAllRows`. A mod can read and change prices, weights and the like.
- Enums: `ForEachName`, `GetNameByValue`, `GetEnumNameByIndex`.
- `RegisterConsoleCommandHandler`. The PS5 has no console to type in, but a mod that offered commands stopped with an error before.
- Pausing and changing timers, `IsChildOf`, text helpers, thread questions and property details.

**Fixed**
- App sounds stayed silent on a PS5 although the output was open. An output opened while the page is still appearing seems to stay silent for good. MADHOUSE now moves to a new one again and again.
- **Test**, next to Sounds, goes through five ways and keeps the one you hear. The fifth is the controller's speaker.
- A script mod in a folder with a name like `src` or `source` gets the mod's own name. Two such mods would have ended up in one folder.
- UE4SS signature files are left out quietly. MADHOUSE finds those places itself.

Tested on a PC, not on a PS5 yet.

## 0.9.14 beta (December 29, 2026)

**Fixed**
- **App sounds were mostly silent on a PS5, except during an update.** If the sound output failed to open once, every later sound was lost. A short click could also be swallowed by an output that had just opened. The output is now opened before the opening screen appears, tried again if it fails, and kept open while MADHOUSE is on the screen. It closes when a game starts.
- Clicks play as you press, at full volume, on every button.

**Changed**
- What the sound output did is part of Save a report.

Tested on a PC, not on a PS5 yet.

## 0.9.13 beta (December 29, 2026)

**Added**
- **Marvel's Spider-Man 2 mods**: `.stage`, `.suit`, `.suit_style` and `.modular`. The new files go in an archive of their own, and a copy of the game's index points to them. The game's own files stay as they are. MADHOUSE compares the index with your game's files first and leaves it alone if anything doesn't match. PC textures and models may still look wrong on PS5, because it can store them differently.
- Own versions of two plugins on the GTA IV port. Removed in 0.9.22, which runs plugins themselves where it can.
- `Body` functions for Lua mods on that port, to hide or show parts of a person.

**Fixed**
- Lua mods made of several files started every file by itself. Only `main.lua` starts now, and it loads the rest.
- Whole numbers and text were mixed up in some of the game's functions for Lua mods.

**Not working**
- Other `.asi` plugins on that port.

Tested on a PC, not on a PS5 yet.

## 0.9.12 beta (December 29, 2026)

**Fixed**
- **App sounds came out distorted on the PS5.** The console reads a sound a little later than it is handed over, and MADHOUSE had already written the next one over it. Fast clicks also piled up until they cracked. The player is rebuilt, and silence at the start of your own sounds is skipped so clicks are on time.

**Added**
- **Script mods packed without a `Scripts` folder** are recognised and put in the right place.
- A few more commands for script mods, and scripts can now read which buttons are held.

**Changed**
- Files that only matter to a mod's maker, such as `.github` and `.gitignore`, are left out quietly.
- These pages are sorted anew: a [guide](docs/GUIDE.md), [what works](docs/FEATURES.md), [games](docs/GAMES.md) and [test results](docs/TESTED.md).

Tested on a PC, not on a PS5 yet.

## 0.9.11 beta (December 29, 2026)

**Added**
- **Script mods for GTA IV**, on the PS5 port made from the Xbox 360 game. Scripts written for ScriptHookDotNet (`.net.dll`) and Lua scripts run in MADHOUSE's own engine. Keys get controller buttons by themselves, and you can change them on the game's page.
- Lua mods written for LuaModLoader, and plain Lua scripts with a `main()` function, both work.
- **Your own app sounds.** Put `click.wav` and `intro.wav` (16-bit, 48 kHz) in `/data/madhouse/sounds`.
- A list of [games](docs/GAMES.md).

**Changed**
- **App sounds are now played by MADHOUSE itself**, not by the PS5's browser, which stayed silent. If that fails too, the older two ways are still tried.

**Fixed**
- C# scripts: text built from several values could come out empty, and some conversions picked the wrong type.

**Not possible on that GTA IV port:** `.asi` plugins that change the PC program. `.cs` source files don't run either, only the finished `.net.dll`.

Tested on a PC against the port's own script interpreter, not on a PS5 yet.

## 0.9.10 beta (December 29, 2026)

**Changed**
- The newest three versions are also kept in [builds](builds), each at an address that never changes. The updater uses that one first.

## 0.9.9 beta (December 29, 2026)

**Fixed**
- **Updating from inside the app no longer fails with "The download didn't match the one on GitHub".** MADHOUSE remembered a version it saw hours earlier. If a newer one came out in between, the file never fit. It now looks again right before every update.

If you see that message in 0.9.8 or older: load `madhouse.elf` again, wait ten seconds, then press Update.

Tested on a PC by replaying the problem, not on a PS5 yet.

## 0.9.8 beta (December 29, 2026)

**Added**
- **Windows games that run on the PS5 through Wine.** MADHOUSE finds the PC game folder by itself and puts `.asi`, `.dll`, script and loose-file mods where the game looks for them.
- **Mod loaders are set up for you.** If a mod needs an ASI loader or a script hook and doesn't bring it, MADHOUSE downloads it from the people who make it. This needs internet the first time.
- **Files inside `.img` archives.** Models and textures can be swapped or added without a PC tool. The archive keeps its own lock.
- Originals are set aside in the game's folder while mods are on, and put back when they go off. This also works if MADHOUSE itself was deleted in between.

**Fixed**
- A PC file is now refused when the game stores the same file in another console's byte order or packing. Before, it could be put in and break the game.

Tested on a PC with real archives and real plugins, not on a PS5 yet. Whether a plugin runs depends on the port. .NET scripts also need .NET inside the port, and that isn't confirmed.

## 0.9.7 beta (December 29, 2026)

**Added**
- **Buttons now says what each key does.** Every line starts with what the key is for, with the PC key underneath. MADHOUSE works it out by itself for any mod: from its readme, its settings file, the comments and names in its code, and once per mod from its Nexus Mods or GameBanana page.
- When a mod never says what a key does, the line says so instead of showing only the key.

Tested on a PC with made-up mods and with the scripts of real ones, not on a PS5 yet. Reading the page on Nexus Mods has not been tried against the real site.

## 0.9.6 beta (December 29, 2026)

**Fixed**
- **Script mods no longer lose a little memory every time they ask the game for a list**, such as every character nearby. The loss was small, but it added up over a long session with mods that ask often.

Tested on a PC with four script mods running together, not on a PS5 yet.

## 0.9.5 beta (December 29, 2026)

**Fixed**
- **Script mods zipped without their folder now work.** Some apps leave out the mod's own folder when they save a zip, so it opens straight on `Scripts/main.lua`. MADHOUSE said such a mod can't run. It now uses the mod's name as the folder. Mods you already added are judged again by themselves after this update.
- **Sounds have a second way to play.** They were silent on a real PS5. If the first way gives nothing, MADHOUSE switches to the other by itself.

**Added**
- **Test**, next to Sounds in Settings. It plays a shot, asks if you heard it, and keeps the way that works.
- **Tips on the update screen.** One set, shuffled, and none comes back until you've seen them all. You'll see them from the next update on.
- What happened with sound goes in **Save a report**.

**Confirmed on a real PS5** (firmware 14.42)
- Updating from inside the app, from 0.9.2 to 0.9.3.

The fixes in this version are tested on a PC, not on a PS5 yet.

## 0.9.4 beta (December 29, 2026)

**Added**
- **Clear answers for Skyrim mods.** MADHOUSE looks inside each file and says before you play if the PS5 version can use it:
  - Models made for the 2011 game are left out, because they can crash this version.
  - PC animations are left out, because the PS5 lays them out differently.
  - PC textures and sounds are marked as likely black or silent.
  - Plugins, scripts and Special Edition models go in as they are.

**Changed**
- The README lists what works by type of mod, with real console results kept apart from test results.

**Known limits**
- MADHOUSE can't convert Skyrim textures, animations or sounds yet. What each file needs is documented in [skyrim-ps5-modding](https://github.com/bt-rs/skyrim-ps5-modding).

Tested on a stand-in game on a PC, not in Skyrim on a PS5 yet.

## 0.9.3 beta (December 29, 2026)

**Fixed**
- **Script mods can place new things in the world.** The `World:SpawnActor` call was missing from the script engine, so a mod that adds people, cars or objects with it failed at that step. It works for every Unreal game now. Checked on the test bench, not on a PS5 yet.

## 0.9.2 beta (December 29, 2026)

**Added**
- **A second way online.** If the PS5's own download service can't find a site, MADHOUSE looks the address up itself through Cloudflare or Google and connects directly. The site's certificate is still checked. This is for consoles whose DNS blocks more than Sony, and it covers updates and mod downloads.
- **Save a report**, at the bottom of a game's Mods tab. It puts the logs in one small zip, `/data/madhouse/report.zip`. On a phone or PC you can download it right there. No game files go in, and home network addresses are taken out.
- **Crash notes.** If a game crashes with script mods on, the log now says which script and line was running, and the last game functions it used.
- The log of the time before is kept.

**Confirmed on a real PS5** (0.9.0, firmware 14.42, Mafia: The Old Country)
- ReShade presets work.
- UE4SS Lua mods run, and a mod's menu opens with buttons picked on the Buttons page.
- Free Ride 0.2.0 starts and its menu opens, but the game crashed later. Being looked into.

The new parts of this version are tested on a PC, not on a PS5 yet.

## 0.9.1 beta (December 29, 2026)

**Changed**
- **Play gets the game ready first.** When you start a modded game from MADHOUSE, it checks that one game. If the game or MADHOUSE changed since last time, it puts the mods together again and studies the game's program, after the other game has closed. If nothing changed, the game starts right away. No other game is looked at.
- Mods you already added are judged again once after each MADHOUSE update, so new features reach them.

**Corrected**
- Earlier versions said a PS5 can never run Windows machine code. That was wrong: [VIModLoader](https://github.com/flashierpeak/VIModLoader) runs some PC `.asi` and `.dll` mods for one game by standing in for Windows and for that game's script hook. MADHOUSE can't do this yet, and now says so.

Not confirmed on a real PS5 yet.

## 0.9.0 beta (December 29, 2026)

**Added**
- **C# script mods for Unity games** (`.dll` mods for BepInEx, MelonLoader and Unity Mod Manager). MADHOUSE reads the DLL, translates its code and runs it in its own engine. It asks the running game for its classes by name, so nothing is stored per game.
- **Harmony patches**: a mod's code can run before or after a method of the game, and change its values.
- **Mod menus.** Menus drawn with `OnGUI` show up as a list you walk with the d-pad.
- **Buttons, for every game.** Pick which controller button presses which PC key, per mod or for all mods in a game. You can set it before the game ever runs, and turn a key off.
- Keys that Lua scripts name are listed before the first start.
- Mods keep their settings in the usual `.cfg` files.

**Changed**
- Files that can't run now say why: Windows machine code, a script for another kind of game, or part of a mod loader.

**Known limits**
- DLLs, `.asi` and `.exe` files made of Windows machine code can't run.
- GTA V scripts (ScriptHookVDotNet) are recognised, but can't run yet. MADHOUSE doesn't know the PS5 version's functions.
- Harmony transpilers, pictures in mod menus and Windows asset bundles aren't supported.
- C# scripts start locked, like Lua scripts, because that part once turned a PS5 off in testing.

Tested on a stand-in game on a PC. **It hasn't run in a real Unity game on a PS5 yet.**

## 0.8.3 beta (December 28, 2026)

**Added**
- Another kind of packed game file (`ZDIR` and `ZZDATA`). MADHOUSE finds the right entry from the mod's own file path and changes a copy.
- **Save a sample**, under a game's mods. For mods that need converting: it puts the game files those mods want to change in one zip, so the format can be worked out. It stays on your console until you share it.

**Changed**
- Models and textures made for the PC version are kept out of these console packs, because they would only crash the game. Converting them is being worked on.

**Fixed**
- Adding a mod for a game with number-named packs could crash MADHOUSE.

Not confirmed on a real PS5 yet.

## 0.8.2 beta (December 28, 2026)

**Added**
- **Games that keep their files outside the app.** Many console ports ask for your own disc and unpack it to a folder in `/data`. MADHOUSE now finds that folder by itself and can mod it. Your files there are only read, and a mod takes no extra space for the files it doesn't touch.

**Known limit**
- PC car and model files still need converting for ports of console versions. MADHOUSE can place them, but it doesn't convert them yet.

Not confirmed on a real PS5 yet.

## 0.8.1 beta (December 28, 2026)

**Fixed**
- Mods with very long installers keep every choice you make. Before, the later ones could be lost.
- When you update a mod that has an installer, your choices carry over only if it still asks the same questions. If not, it goes back to the usual choices and tells you.

Not confirmed on a real PS5 yet.

## 0.8.0 beta (December 28, 2026)

**Added**
- **Mods can go inside a game's packed files.** MADHOUSE opens the pack, adds or changes the files in a copy, and leaves the real one alone. If a pack is locked, it finds the key in your own copy of the game.
- **Merging.** Two mods that change the same settings file now both work. A mod that only brings a few lines or entries is added to the game's file instead of replacing it.
- **Installers.** Mods with options (FOMOD) show the choices in their details. OpenIV packages (`.oiv`) install by themselves.
- A mod that adds a new content pack is put on the game's own list, so the game loads it.
- Textures are converted for PS5 inside packs too.

**Changed**
- **A whole new look.** New pictures, icon, intro, home screen background, buttons, switches, menus and lettering. Home now shows your recent games first.
- **Faster.** On the test setup, adding a 15,000-file mod went from 8 seconds to under 2, and turning it on from 4 seconds to under 1.
- **Smaller.** The app went from 8.4 MB to 2.9 MB.

**Known limits**
- PC models often need a PS5 version to work, and MADHOUSE can't make one.
- Some mods name files by a number that is different on console. Those can't be matched.
- BA2 texture packs and newer FAT/DAT packs can't be changed yet.

Not confirmed on a real PS5 yet.

## 0.7.2 beta (December 28, 2026)

**Added**
- **Mod updates.** MADHOUSE looks for newer versions of your mods on Nexus Mods and GameBanana, and tells you when there is one.
- An **Update** button on each mod. GameBanana mods update right there. Nexus mods show a code to scan, because Nexus needs you to sign in to download.
- **Update mods by itself**, a switch in Settings for GameBanana mods. It's off until you turn it on, and never runs while the game is open.
- **Go back** to the version before an update, and **Skip this version**.
- A new zip of a mod you already have now takes the old one's place, instead of showing up twice.

Not confirmed on a real PS5 yet.

## 0.7.1 beta (December 28, 2026)

**Added**
- **Update from inside MADHOUSE.** It looks for new versions by itself, and Home and Settings show an **Update** button when one is out. A loading screen covers the app until it's done.
- The download is checked against this page before anything is replaced. If it's damaged or cut off, your version stays as it is.
- A **Check** button next to **Version** in Settings.

You need to install this version by hand one last time.

Not confirmed on a real PS5 yet.

## 0.7.0 beta (December 28, 2026)

**Added**
- A new 4K picture behind the MADHOUSE icon on the PS5 home screen. If it doesn't show, restart the console once.
- An intro when the app opens, with the house from the icon and a spinning revolver cylinder.
- Sounds: a click as you move, a cylinder spin when you change pages, a revolver shot when you choose something. All made for MADHOUSE.
- A new moving Home page and smoother page changes.
- **Sounds** and **Movement** switches in Settings.

**Fixed**
- **Play** ended in a "can't start" message. MADHOUSE's page runs in the console's browser, which could still have the screen. It is closed first now. If another game is open, MADHOUSE asks before closing it.

Not confirmed on a real PS5 yet.

## 0.6.9 beta (December 28, 2026)

**Fixed**
- **Recently modded** on Home forgot a game as soon as it had no mod installed, and ignored picture settings. It now remembers every game you mod or change, newest first, also after a restart.

## 0.6.8 beta (December 28, 2026)

**Added**
- A copyright entry for StoneByte in Settings, in the source files and in [NOTICE](NOTICE).

## 0.6.7 beta (December 28, 2026)

**Confirmed on a real PS5 (0.6.6)**
- The in-game part starts in Mafia: The Old Country, counts its frames, and the console stays on when the game closes.

**Fixed**
- Script mods and Unreal graphics settings stopped at "step 2" in that game. The search for the game's frame clock gave up after one long loading pause, and one pointer changed by the game was enough to refuse it. Both are more forgiving now.
- Uneven motion with a frame rate limit above the game's own. MADHOUSE showed frames at the new rate before the game's own cap was lifted. It now waits for that, and lifts it again if the game changes its graphics mode.
- The Picture page says why something didn't start, with a log under **What happened**.

**Known problems**
- Script mods, effects and Unreal graphics settings are not confirmed on a real PS5 yet, so this part still starts locked.

## 0.6.6 beta (December 28, 2026)

**Fixed (not confirmed on a real PS5 yet)**
- The part inside a game no longer opens any files there. Some games run with a file emulator that takes over the game's file calls, and that broke it ("code 9"). MADHOUSE now sends it everything over the console's own internal link, and saves its changes and log.
- 0.6.5 raised the game's rights for a moment while reading files. Mafia: The Old Country crashed at start with that version, so it is gone. **Skip 0.6.5.**

**Known problems**
- Picture settings and script mods stay locked until they are confirmed on a real PS5.

## 0.6.5 beta (December 28, 2026)

**Changed (not confirmed on a real PS5 yet)**
- The part that runs inside games could be started without being able to open its own files. It then said "this game was updated" or "it never answered". It now works out which rights it needs, raises them only for each file call and puts them back.
- It waits up to 30 seconds for a game to settle before deciding that it doesn't match.
- Messages now say what failed, with a code.
- **Read again** also studies the game's program again.

**Known problems**
- Picture settings and script mods stay locked until they are confirmed on a real PS5.

## 0.6.4 beta (December 28, 2026)

**Changed**
- Reading a game's files is fully automatic, so the **Learn files** button is gone. If a game has to be opened first, MADHOUSE keeps your mod, reads the game when you start it, and adds the mod after you close it.
- Files are read again after a game update.
- A small **Read again** button is at the bottom of each game's page, in case you ever need it.

**Known problems**
- Picture settings and script mods stay locked until the shutoff fix from 0.6.1 is confirmed on a real PS5.

## 0.6.3 beta (December 28, 2026)

**Fixed**
- Deleting `/data/madhouse` while mods were on left them on for good, because the next install took them for your own files. MADHOUSE now finds its leftovers when it starts and takes them off. Leftovers from older versions are moved aside to `off-leftover-<TITLE ID>` in the backports folder, not deleted.

**New**
- The README explains how to update and how to uninstall. Settings has a short reminder too.

**Known problems**
- Picture settings and script mods stay locked until the shutoff fix from 0.6.1 is confirmed on a real PS5.

## 0.6.2 beta (December 28, 2026)

**Fixed**
- Picture settings and script mods work with games packed in an image file, such as `.exfat` or `.ffpkg`. ShadowMount+ opens the game for a moment, so you don't have to start it first.
- Some `.rar` mods could fail to unpack for no clear reason.

**Changed**
- If a game is already open when you first turn on picture settings, they wait for its next start. MADHOUSE doesn't load into a game you're already playing.

**Known problems**
- Picture settings and script mods stay locked until the shutoff fix from 0.6.1 is confirmed on a real PS5.

## 0.6.1 beta (December 28, 2026)

**Fixed**
- The likely cause of the PS5 turning off. When MADHOUSE's part started inside a game, two threads used the same unprotected way into system memory at the same moment, so one could write to the wrong place. It now goes one at a time, and the step that clashed is gone. **Not confirmed on a real PS5 yet.**
- Closing a game can no longer release memory that this part was still pointing at.
- A game that is missing for a moment after a restart no longer loses its saved notes.

**New**
- **What happened** in the Picture tab now shows the logs even without a crash report.

**Known problems**
- Picture settings and script mods stay locked until the fix is confirmed.

## 0.6.0 beta (December 28, 2026)

First version on GitHub.

**New**
- **Uninstall** removes a mod from the game and the app, with its settings, saves and inbox zip.
- **Back to original** asks whether to turn everything off or delete everything.
- Nexus Mods search. Downloading needs your own Nexus login, so the TV shows a code to scan with your phone.
- Home shows the games you modded most recently. Library shows every game A to Z, with a search box.
- An animated "No cover" case for games without a picture.
- The version number is shown in Settings.

**Fixed**
- PS4 games and homebrew no longer show up, on any drive. The ID and the program itself are both checked.
- Mod search could show mods for a different game in the same series. It now takes only the exact game.
- Downloads use a more reliable method and bring their own security certificates.
- Extra files from a mod's author no longer make the mod look broken.

**Known problems**
- Picture settings and script mods are locked, because that part turned a PS5 off in testing. The cause isn't confirmed yet.

## 0.5 (December 28, 2026)

- Fixed "error 46" when nexHEN tried to load the in-game part.
- Added a safety lock and a report for when the console goes down.
- Only PS5 games are listed.

## 0.4 (December 28, 2026)

First version run on a real PS5.

- Game cases with covers.
- Mods turn themselves off after a restart, or when MADHOUSE or the game is deleted. You can keep them on for each game.
- New and deleted games are noticed without a manual scan.

## 0.3 (December 28, 2026)

- Picture tab: FPS limit, 120 Hz, ReShade presets, built-in looks and Unreal graphics settings.
- Buttons tab: keyboard keys from script mods get controller buttons.

## 0.2 (December 28, 2026)

- Script engine for UE4SS-style Lua mods in Unreal games.

## 0.1 (December 28, 2026)

- First build: finds games, adds mods from an archive, turns them on and off, saves modlists, GameBanana search, home screen icon.
