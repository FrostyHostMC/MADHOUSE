# How MADHOUSE works

`madhouse.elf` runs in the background on the PS5 and serves its interface on port 6660. The home screen icon opens that page.

- **Files:** everything lives in `/data/madhouse`. The mod layer for a game is `/data/homebrew/backports/<TITLE ID>`, which ShadowMount+ puts over the game. A backport you already had becomes the bottom layer and is put back when the last mod is off.
- **Matching:** nothing is stored per game. MADHOUSE lists the game's files, compares names and folders with the mod's, and works out where each file belongs.
- **Network:** searching sends the game's name and your search words to nexusmods.com or gamebanana.com. Nothing else is sent. Anyone on your home network can open the page.
- **Phone and PC:** `src/link` (MADHOUSE Link) is a second ELF inside `madhouse.elf`, started through the ELF loader on port 9021. It listens on 127.0.0.1:6659 only and holds WebRTC connections (UDP 47660, DTLS and SRTP). At home the page and the PS5 swap their descriptions over MADHOUSE's own HTTP. Away, the link's 128-bit key gives a room name and an AES-256-GCM key; the two descriptions go through ntfy.sh, ntfy.envs.net, ntfy.adminforge.de and ntfy.hostux.net at once locked with it, and the key itself stays after the `#`, which browsers don't send. Every request of the page is one data channel, passed to 127.0.0.1:6660. STUN servers of Cloudflare and Google tell each side its public address. There is no relay for the traffic. Reading the picture, sound and the virtual controller are ProsperoSunshine's files, unchanged, in `src/link/ps`.
- **PS4 controllers:** `src/pads` (MADDS4) is another ELF inside `madhouse.elf`. It shares the Bluetooth chip with the system, adds a virtual DualSense for each controller, and listens on 127.0.0.1:6658 only.
- **Mod sites:** Nexus is read through its public API without an account. Downloading from it needs your own login.

## Build
Everything is in `src`. Install [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk) and set `PS5_PAYLOAD_SDK`. Build zlib, xz (liblzma), libarchive 3.7.7 and Mbed TLS 3.6.8 (with `src/tls_config.h` as its config file) as static libraries into `src/deps/ps5`, then run `make`. `make mock` builds a Linux test version that uses `/tmp/ps5` as a fake console. It needs the same libraries in `src/deps/host`.

## Art
All artwork is original. `art/wood.py` prints every picture as a woodcut in three flat inks: black, violet and white. Each tone is a carved line. The home picture and the empty cover come in two sheets, so the page can turn the cylinder between them. The dashboard pictures are packed as BC7 by `art/bc7.py`. `src/word.py` holds the lettering, and `src/gun.py` makes the sounds. The page is `src/index.src.html` with `src/style.css`, joined by `src/embed.py`. Fonts: Big Shoulders and Hanken Grotesk (SIL OFL, see `licenses`).

GPL-3.0-or-later. Uses libarchive (BSD), liblzma (0BSD), zlib and Mbed TLS (Apache-2.0 or GPL-2.0-or-later). Overlay behaviour learned from ShadowMountPlus; API notes from Akeno PS5 Mod Manager.

## Script mods

A mod folder that holds `Scripts/main.lua` is a UE4SS-style Lua mod. MADHOUSE runs these with its own engine in `ue/`:

- `uefind.c` studies the game's `eboot.bin` as a file and finds the object list, name table and event dispatcher by what the code does most. Nothing is stored per game. The result goes in `/data/madhouse/ue/<TITLEID>/profile.txt`.
- `engine.c`, `thunks.S`, `prelude.lua` run inside the game. They work out Unreal's data layout from things every Unreal game has, find a once-a-frame call by comparing its time argument with the clock, and hook script functions by swapping pointers held in data. Game code is never read or patched.
- `start.h` watches for games and asks nexHEN (local port 9030) to start the in-game part. It doesn't use nexHEN's `?autoload`, which on many versions loads every file as a signed module and fails on plain ELFs with error 46.
- Safety lock: `ue/trying` is written to disk before the in-game part starts and removed when the game closes. If the console restarts in between, that game's picture settings and scripts stay locked off, with a report in the app. Until the known shutoff is fixed, this part is also locked for every game until the player unlocks it.
- The SDK reaches system memory through one shared channel with no lock. Every use here takes a lock, and the in-game part's `main()` never returns, because the SDK's exit path uses that channel too. Keep it that way: two threads in it at once can take the console down.
- `ue_ps5.c` is the ELF that nexHEN starts inside the game. If the game doesn't match its profile, it does nothing.
- `box.c` and `part_link` in `start.h`: the in-game part never opens a file. Games run in a sandbox, and some have libkernel's file calls replaced by an emulator whose descriptors only work with its own calls. It connects to port 6660 on 127.0.0.1 instead, gets a copy of `/data/madhouse/ue/<TITLEID>` (notes, `files`, `Mods`), and sends back changed files, log lines and frame counts. MADHOUSE only accepts this link from the console itself, while a game it started is running.
- Keyboard keys become controller buttons automatically. The choices are in `files/keys.txt`, and the Buttons tab edits them.
- What a key does is worked out in the page (`src/keysay.js`). `/keysrc` hands it the lines that can matter, and it ranks what it finds: readme, then the mod's web page, then descriptions and comments, then names in settings and code. Web page text is kept next to the mod as `about.txt`, so it is asked for once.

Not supported: C++ mods (`dlls/main.dll`), Blueprint-only loaders (LogicMods), custom events and console command handlers. When a Blueprint calls a hooked native function, the hook runs but can't read the call's values.

### C# scripts in Unity games

- `dll.h` looks inside each DLL and tells Windows machine code from C#, and which script system it was made for.
- `ue/cs/cil.lua` reads the DLL and turns each method into Lua the first time it is called. `ue/cs/bcl.lua` is the part of .NET that mods use.
- `ue/unity.inc` and `ue/cs/unity.lua` connect to the game. Console Unity games keep their C# side in one module (`Il2CppUserAssemblies.prx`) with named functions. MADHOUSE looks those up, then asks for classes, methods and fields by name.
- `ue/hookcode.h` moves the first instructions of a game method, so a Harmony patch catches every call. If the code can't be written, only calls made by the engine itself are caught, and the log says so.
- `ue/cs/loaders.lua` answers for BepInEx, MelonLoader, Unity Mod Manager and Harmony. None of their code is included.
- `files/keys.txt` holds the button choices: `mod|KEY|buttons`, with `*` for every mod and `off` for unused.

`ue/lua` is Lua 5.4.7 (MIT).

### C++ mods

A folder that holds `dlls/main.dll` is a UE4SS C++ mod. The Windows plugin loader in `ue/pe/` loads it, and `ue/ue4ss.inc` answers as `UE4SS.dll`.

- `ue/u4names.h` lists what is offered, by decorated name. The app reads the same list when a mod is added, so it can say what is missing.
- C++ mods start on the game's own thread, before any Lua script, so scripts find the functions their C++ part adds.
- New objects: MADHOUSE lets the game make one harmless object and watches which function gets the request.
- Blueprint functions: the function most Blueprint functions point at, and the biggest one it calls.
- BeginPlay and EndPlay: when their Blueprint event first comes by, the function that sent it is still on the stack.
- The game's memory: read from its own Free function.

The shape of what mods derive from follows [RE-UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) (MIT).

## GTA IV scripts (the port made from the Xbox 360 game)

- The port is the original program turned into PS5 code. The game's memory sits in one block, and each original function has an entry in a table behind it. `ue/gta4.inc` finds that block, checks that the game's own list of script functions is where it belongs, and replaces the entry for `WAIT`. Every script of the game calls `WAIT` once a frame, so that is the frame signal. No program code is changed.
- While mods run, the game sees a script of MADHOUSE's own as the running one. What a mod creates never belongs to a mission.
- `ue/cs/gta4.lua` runs the scripts, each in a thread of its own that can wait. `ue/gta4api` is ScriptHookDotNet's API by Hazard (MIT), built for this engine.
- The names and value types of the game's functions were checked against ScriptHookDotNet and Aru's ScriptHook SDK.

- `ue/x86cpu.h` is a 32-bit x86 processor in software. `ue/x86win.inc` loads a plugin and runs it a few milliseconds per frame, in 24 MB of its own. `ue/x86imp.inc` holds the answers to about 420 Windows, C library and ScriptHook functions. A plugin can only touch its own memory: anything else stops the plugin, not the game. `ue/test` has the comparison with another emulator and a sample plugin.
- Body parts are hidden at the step that turns a skeleton into what is drawn. Bones past the cut are drawn at almost no size, and the skeleton itself is put back right after, so the game's own logic never sees a change.

## Games with a `toc` index (Marvel's Spider-Man 2)

- `ins.h` reads the game's index, checks every number in it against the game's files, and writes a new index with the mod's files in an archive of their own. The new archive is marked so that the console opens it at the start.
- The formats were learned from [Overstrike](https://github.com/Tkachov/Overstrike) by Tkachov. The code is new. Tests compare the result with Overstrike's own installer.

## Glacier games (007 First Light, Hitman)

- `glacier.h` gives each `.rpkg` mod the next free patch number and writes the game's list of archives to match.
- `glent.h` builds simple entity patches. It takes the scene out of the player's own archive, changes the value where it stands, and writes a patch archive with the result. A value several objects share is copied first. The layout is 007 First Light's.

## Plugins that study an Unreal game

`ue/pe/unreal.c` stands in for the PC program. For plugins that read the classes' default objects, those objects get a table of functions that leads through the stand-in to the game's own. A plugin can then tell a function by the text it uses. A hook written into such a table is translated between the PC's and the console's way of calling.

## App sounds

`sound.h` mixes the sounds and sends them to the PS5's main output. The output stays open, playing silence, while the page is on the screen, and closes before a game starts. A page that opens or comes back gets a new one. A page open on another device plays its own.

## Windows games run through Wine

- `side.h` collects every `/data/<name>` folder the port's program mentions. `win.h` looks there for the biggest `.exe` with `.dll` files beside it, and treats that folder as the game. Nothing is stored per game.
- Mod files are placed in the real folder, not in a layer. The list of placed files is written first, and each original is moved to `.madhouse/keep` inside the game's folder. Taking mods off works from that list, so an interrupted copy can be undone too.
- `winmod.h` decides where a file goes and which loader is missing. It downloads [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) and the [script hooks](https://github.com/Tomasak/gta4_scripthookdotnet) when a mod needs them. None of them is included in MADHOUSE.
- `imgv3.h` reads and writes RAGE IMG version 3 and RPF3, the sound archives, which know their files by hash only. The key for locked archives is looked up in the player's own copy of the game. A rewrite without changes gives the same bytes.

## Picture and frame rate (native PS5 games)

- `ue/uefind.c` also finds the game's import slots for a few Sony graphics calls by their system names. Works for any engine that imports them. Only native PS5 games get this: the ID must start with PPSA and the program must be stamped for PS5, so PS4 games, homebrew and apps stay out wherever they are stored.
- `ue/gfx.c` runs inside the game and listens to those calls. It sets the flip rate, asks for 120 Hz, and adds one compute pass to the game's own command list just before each frame is shown. Pictures that are compressed or in an unknown format are left alone.
- `ue/fx.c` reads ReShade presets. Supported: Curves, DPX, Technicolor, Technicolor2, Vibrance, LiftGammaGain, Levels, Tint, Tonemap, Monochrome, ColorMatrix, FilmicPass, Lightroom (an own version), FilmGrain, Vignette, Border, and with neighbouring pixels: LumaSharpen, UnsharpMask, HighPassSharp, AdaptiveSharpen, CAS, FilmicSharpen, FineSharp, FXAA, SMAA, Deband, SurfaceBlur, GaussianBlur, Clarity, TiltShift, chromatic aberration, Bumpmapping, FakeHDR and seven blooms. These are own versions written to look like the originals, so small differences are normal. They run in several compute passes over copies of the frame. Games that flip from the CPU get a command list of their own just before the flip. Effects that need depth or their own textures are not supported.
- `ue/gpu` holds the shader. `make gpu` rebuilds `ue/gfx_shader.h` with clang and LLVM 18.
- Unreal settings and `Engine.ini` tweaks are applied as console variables by `ue/prelude.lua` and read back.

Credits: sending a list of our own follows KongaTime's Prospero Win (LGPL-2.1+). SimpleBloom's look is by its author (CC BY-SA) and Bumpmapping's by its authors (GPL-2.0+). The compute-pass approach and working register values come from ViceTuner by HSgod and contributors (GPL-3.0, github.com/HSgod/ViceTuner). Effect maths comes from SweetFX by CeeJay.dk and others (MIT, github.com/CeeJayDK/SweetFX).

## Covers

The library shows each game as a case, made from the game's own icon. To use another cover, put a picture in `/data/madhouse/covers/` named after the title ID, such as `PPSA12345.jpg` (jpg, png or webp).

## Switching off by itself

MADHOUSE keeps the console's start time in `/data/madhouse/ue/boot`. When it starts and that time has changed, it turns mods and picture settings off for every game that isn't set to keep them, and remembers them in `mods/<TITLEID>/resume`. The same happens for all games when its icon or `madhouse.elf` is deleted while it runs. A deleted game's layer is removed on the next look round, which happens by itself. The in-game engine makes the same check, so scripts and picture settings don't start after a restart until MADHOUSE has run.

## Packed files, merging and installers

Nothing here is tied to one game. Formats are recognised by their content.

- `arc.h` opens, reads and rebuilds RPF7, BSA 103 to 105, BA2 (general), FAT/DAT version 8, PSARC, id PAK and ZIP, also when one is inside another. Unchanged files are copied as they are. For encrypted packs it tries the bytes in the game's own `eboot.bin` as a key until the pack's index makes sense. No keys are included in MADHOUSE.
- `merge.h` compares the game's file, the result so far and the new mod's file. It understands XML, JSON and INI, and lines of text. Entries are paired by name, or by place when they have none. If two mods set the same value, the later one wins.
- `fit.h` matches a mod's files with files inside packs, unpacks the packs a mod brings, reads OpenIV `assembly.xml` and FOMOD `ModuleConfig.xml`, and adds new content packs to the list file the game reads them from. It builds the finished pack once, in the mod layer, from all mods that are on.

## Games with files outside the app

`side.h` reads the paths a game's own program names. If it knows a folder both as `/app0/<name>` and as `/data/.../<name>` (or on USB), and only the outside one exists, MADHOUSE treats that folder as part of the game. When a mod changes something in it, the mod layer gets hard links to every other file, because such a program uses one folder or the other, never both. If links don't work, the files are copied. The outside folder is never written to.

## Skyrim

The PS5 version reads PC plugins, Papyrus scripts and Special Edition models as they are. Textures have to be GNF with the PS5's tiling, animations need another memory layout, and sounds are ATRAC9. `judge()` in `core.h` reads each file's first bytes and marks what won't work: models with stream version 83, Havok files with PC layout rules (byte `0x12` is 0), and PC textures and sounds. New plugins are added to the game's `.ccc` list. The format facts come from [skyrim-ps5-modding](https://github.com/bt-rs/skyrim-ps5-modding) by bt-rs.

## ZDIR packs and samples

`zdir.h` handles games that keep everything in numbered `ZZDATA` files listed in `ZDIR.BIN`. Entries only have a checksum of their path, so a mod's path is hashed and looked up. Changes go to the end of a copy of the last data file, and only that file and the list are written to the layer. `sample.h` collects the game's own versions of the files a mod names, for working out a conversion.
