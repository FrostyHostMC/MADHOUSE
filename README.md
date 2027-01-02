<div align="center">

<img src="docs/images/icon.png" width="140" alt="MADHOUSE icon">

# MADHOUSE: PS5 mod manager

**The mod manager that runs on the PS5 itself, as one ELF.**<br>
For jailbroken PS5 consoles, with a first test version for PS4. Pick a game, add a PC mod, play. Your real game files are never changed.

![Version](https://img.shields.io/badge/version-0.9.55_beta-7434ff) ![Firmware](https://img.shields.io/badge/tested_on-14.42-5a21c4) ![License](https://img.shields.io/badge/license-GPL--3.0-0b0713) [![Discord](https://img.shields.io/badge/Discord-join_us-5865F2?logo=discord&logoColor=white)](https://discord.gg/j3BX7GkHWm)

[**Download madhouse.elf**](https://github.com/FrostyHostMC/MADHOUSE/raw/main/madhouse.elf) · [How to use it](docs/GUIDE.md) · [What works](docs/FEATURES.md) · [Games](docs/GAMES.md) · [Test results](docs/TESTED.md) · [What changed](CHANGELOG.md) · [**Discord**](https://discord.gg/j3BX7GkHWm)

</div>

> [!WARNING]
> **Updating from inside MADHOUSE is paused. Don't use 0.9.54 or older to update itself.** On one PS5 the whole console crashed during that, and it then had to be reset in Safe Mode, which erased everything on it. The exact cause isn't confirmed.
>
> 0.9.55 changes how updating works, but **nobody has tried it on a real PS5 yet**. If you don't want to take a risk, wait. If you do want it: back up your saves, copy the new `madhouse.elf` over the old one, **restart the PS5**, and only then load it. Don't load it while an older MADHOUSE is running.

> [!CAUTION]
> **Always check that you have the newest version.** Updates come out often. In MADHOUSE, open **Settings** and look at **Version**. Updating from inside the app is paused for now, see above.
>
> On 0.7.0 or older there is no Update button: [download madhouse.elf](https://github.com/FrostyHostMC/MADHOUSE/raw/main/madhouse.elf) once more, copy it over the old one and run it.

![MADHOUSE home screen](docs/images/home.jpg)

## What's new in 0.9.55

- **Updating no longer swaps MADHOUSE while it runs.** The new version is saved and starts the next time you load MADHOUSE. Before, the old copy closed itself and the new one took over, and a PS5 crashed during that.
- **Closing MADHOUSE is safer.** The way it reads system memory could make the console free memory that something else was using. Newer nexHEN loaders guard against this. Now MADHOUSE does it itself, on any loader.
- **It writes down each step of its start.** If the console ever goes down, the next start says in **Logs** where it was.

We don't know for sure which of these caused the crash. **Tested on a PC only, not on a PS5 yet.**

## The PS4 version

MADHOUSE also runs on a jailbroken PS4 with GoldHEN, as a **first test version**: [madhouse-ps4.elf](https://github.com/FrostyHostMC/MADHOUSE/raw/main/madhouse-ps4.elf), [how to use it](docs/GUIDE.md#ps4).

| | PS4 version |
|---|---|
| Tried on a real PS4 | Nobody has reported back yet |
| Finding games, adding mods, mods that replace files | Built in, not confirmed |
| Call of Duty maps and mods through CoD-x | Built in, not confirmed |
| Script mods, ReShade, frame rate, graphics, menu in the game | Not there yet |
| Windows plugins (`.asi`, `.dll`) | Not there yet |

The goal is that the PS4 version does everything the PS5 version does. The PS5 version comes first: once that works well, its parts move over to PS4. Until then the PS4 version gets each update, but no big new parts.

**Do you have a jailbroken PS4?** Trying it helps a lot. [Open an issue](https://github.com/FrostyHostMC/MADHOUSE/issues) and say which system version you have, which game and mod you tried, and what happened. "It doesn't even start" is useful too.

## What was new in 0.9.54

- **Black Ops III character and weapon mods that bring everything they need are no longer told to get PC files.** MADHOUSE reads the mod and only warns when something is really missing. Checked with a big model replacement mod for Zombies: nothing missing.

## What was new in 0.9.53

- **Black Ops III says exactly what a map needs.** Multiplayer maps and mods made for PC go in without any extra files. Only Zombies maps need the 8 `zm_levelcommon` files from your own PC copy, 335 MB, once. MADHOUSE counts which of them are there.
- Maps are converted while they load and nothing is left behind.

## What was new in 0.9.52

- **Scripts and UE4SS mods can start in more Unreal games.** MADHOUSE now finds the event system in newer Unreal builds, where it was hidden before. LEGO Batman: Legacy of the Dark Knight is one of them.
- **Fixed: hooks in some Unreal games pointed at the wrong place,** Hellraiser: Revival for example.
- **Tells you when a mod was made before the game was updated.** With the game open, MADHOUSE compares the files a mod replaces with the game's own. Old files in an updated game are a common reason for a crash while loading. The mod then says so and names what's missing.

## What was new in 0.9.51

- **Fixed: nexHEN 2.00 stopped working when a game opened with mods on.** On newer firmware, nexHEN hung while it put MADHOUSE's part into a game, and after that scripts, ReShade and the L3 + R3 menu didn't start anywhere. **If that happened to you, load nexHEN again after this update.** If nexHEN still can't bring MADHOUSE in at the start of a game, MADHOUSE goes back to joining a moment later by itself.
- **Says so when nexHEN has stopped,** instead of waiting for it.
- **Sounds and music are gone.** They never played on the PS5.
- **Save a sample** now tells you to open the game first. Before, it saved an empty one.

## What was new in 0.9.50

- **Updates show up right away.** MADHOUSE could say you had the latest version for a few minutes after a release, because GitHub still gave it the old answer. It now asks for the newest one directly, and looks every hour instead of every six. **On 0.9.49 or older, wait about five minutes after a release, then press Check again.**
- **CoD-x stays current.** For your Call of Duty mods, MADHOUSE gets the latest [CoD-x](https://github.com/ItsJokerZz/CoD-x), checks it against GitHub's checksum and replaces older versions by itself, on PS5 and PS4. If a new version makes the game close early twice, the one before it comes back.
- **Modern Warfare 2 Campaign Remastered** (version 1.00) works through CoD-x 5.00: scripts, and whole h2-mod mods in the game's MODS menu.
- **PS5 firmware 14.00 or newer:** CoD-x needs [kstuff-ng 1.06](https://github.com/EchoStretch/kstuff-ng/releases/tag/v1.06) or newer there.

## What was new in 0.9.48

- **Mods stop being mixed up between games.** MADHOUSE now reads which engine a mod was made for, the game's name and its short forms (BO3, GTA 4), and the kinds of files in it. Common files such as a license or `main.lua` no longer count. When it isn't sure, it says "probably for" instead of deciding.
- **Games and homebrew are kept apart.** Only games are listed, scanned and announced. If it gets one wrong, change it at the bottom of the **Library**. Your choice is kept over restarts and updates.
- **Warns about Unreal mods made for another version of your game.** After you open a game once, MADHOUSE compares what each mod needs with what your version has. Mismatched mods are a common reason for a crash while loading.
- **Says why a mod can't be used** right on the mod, not only in its details.

## What was new in 0.9.47

- **Mods come in before the game begins.** nexHEN 2.00 can hold a game at its start until its mods are inside. MADHOUSE uses that now and shows up in nexHEN's plugin list. Scripts, ReShade, the frame rate counter and the menu should all be there from the first picture. **With an older nexHEN, update it:** open nexHEN's toolbox and choose **Update nexHEN**.
- **A slow nexHEN no longer costs you your mods.** MADHOUSE gave up after 12 seconds and told you nexHEN wasn't running. Now it keeps asking while the game is open, and joins as soon as it gets an answer.
- **Less closing and reopening.** Turn on a script while you play, and it joins the open game. Mods that replace files (`.pak`, textures, models) still need a fresh start, because games read those files once. ReShade and the menu may need one too.
- **A loading bar** at the top right shows how far your scripts, plugins and looks are. You can switch it off under **Settings > Messages**.
- **The menu never traps your controller.** If it can't be drawn, it closes by itself and says so.
- **If a game closes within a minute,** the log names the mods that were on and says what to try.
- **Sounds on the PS5:** a new way that goes through the PS5's own video player. If you still hear nothing, go through **Settings > Look and sound > Test**.
- **PC game's `.exe`:** the app says more clearly which file it needs. Only the `.exe`, never the whole folder. Add it like a mod.

## What was new in 0.9.46

- **UE4SS is built in now, for C++ mods too.** Unreal mods that come as a `dlls` folder with `main.dll` used to be left out. MADHOUSE has its own console version of UE4SS for them. Add the mod like any other. You don't need UE4SS itself.
- **Lua mods with a C++ part** get both halves, and the two can talk to each other.
- **If a C++ mod crashes inside its own code,** only that mod is stopped, not your game.
- **If a mod needs something MADHOUSE's UE4SS doesn't have yet,** the app says so before you play, and names it.
- **Keys** that C++ mods ask for get controller buttons, like all others. You see them under **Buttons**.
- **Lua scripts** that list the files in a folder, or look up where they are installed, work now.

Three real C++ mods start and run in the test program, which stands in for an Unreal game. Mods that change the PC game's own program at fixed places can start, but that part stays off.

## What was new in 0.9.45

- **Every setting explains itself.** Point at a setting, or move to it with the controller, and a small box says what it does. On a phone, tap its name.
- **Sounds on the PS5:** MADHOUSE plays through the app on the screen, the way the PS5 wants it. Until now it never found the functions for that, and stayed silent. If you still hear nothing, open **Settings > Look and sound** and press **Test**.
- **The flash when you press a button** works with a PS5 controller too, not just on phones.

## What was new in 0.9.44

- **Mods keep working after an update.** When MADHOUSE updates, it puts the mods of every game in place again by itself. You don't need to switch them off and on or install them again.
- **Mods stay on when the PS5 restarts.** They only turn off if the console went down while that game ran with them. You can change this for each game under **Options**.
- **ReShade, the frame rate counter and the menu in the game** were missing when MADHOUSE joined a game too late. It joins about two seconds sooner now, and learns the right moment for each game.
- **Any game you open is scanned by itself** while MADHOUSE runs. A short message tells you it's ready and how many mods Nexus Mods has for it.
- **Logs:** a new page shows every game you played, what ran, what didn't and why. Search it, copy it, download it, or open it on your phone with a code.
- **Tidier pages:** Settings has tabs, Picture has parts, and a game's other choices moved to **Options**.
- **Shorter messages,** with a switch for each kind under **Settings > Messages**.

## What was new in 0.9.43

- **Newer Unreal games:** MADHOUSE can now find Unreal's tables in the running game by what's in them, not only by how the program looks. This is for games like LEGO Batman (Unreal 5.6), where scripts, graphics tweaks and menus couldn't start. Play such a game once for two minutes, close it, and start it again.
- **ReShade colour tables (LUT):** presets that come with a `.png` table now show its colours.
- **Stronger looks:** set a preset to 150% or 200%, also live in the menu inside the game.
- **Clean up this game:** for a game that still acts up after removing mods. Under **Take it back to original**. It clears what MADHOUSE and older versions left, and puts other patches aside instead of deleting them.
- **Fewer refusals:** Unreal mods made under another project name go in.

## What was new in 0.9.42

- **Call of Duty on PS4 games:** Black Ops III, Ghosts, Advanced Warfare, Modern Warfare Remastered and Modern Warfare 2 Campaign Remastered. MADHOUSE gets [CoD-x](https://github.com/ItsJokerZz/CoD-x) by ItsJokerZz, puts your files where it wants them and has nexHEN or GoldHEN start it with the game.
  - **Black Ops III:** maps and mods made for PC go in as they are. CoD-x converts them while they load. They also need [files from your own PC copy](docs/GUIDE.md#call-of-duty) of the game.
  - **The other three:** a mod's scripts (`.gsc`). Maps and weapon packs for PC can't run there yet.
- **PC textures in Unreal mods** are put in the PS5's own order. Characters, cars and clothes made for PC showed up as a checkerboard before.
- **Play brings your mods back.** Mods turn off when the PS5 restarts. Press Play in MADHOUSE and they come along, unless the console went down right after the game opened with them.
- **Keep mods on every time** works again. In earlier versions that switch changed another setting, so mods, DLLs and menus were off after every restart.
- **GTA VI mods with Luau scripts,** like PsychokinesisVI: MADHOUSE gets the one file of [VISE](https://github.com/letilav0/VISE) they need.

## What was new in 0.9.40

- **A menu inside the running game.** Hold **L3 and R3**. Change the frame rate, look, resolution and more while you play. Mods you switch there change when you close the game. Needs nexHEN and a PS5 game.
- **More messages.** When a game starts you see which mods are in, and what runs or doesn't.
- **Frame rate counter** has its own switch and no longer needs a frame rate limit.
- **LEGO Batman and other games with a working title:** mods were refused as "made for another game" because the PS5 version's folder has another name. MADHOUSE now looks at what is inside the mod.
- **PS2 games:** put mods on disc images (`.iso`), and use cheats (`.pnach`) and texture packs with PS5SX2. Your own disc image is never changed.
- **More games found:** any folder on USB and extended drives, two levels deep, and the folders set in ShadowMount+.
- **Read it now:** installed PS4 and PS5 games can only be read while open. One button opens the game, reads it and closes it again.
- **MADHOUSE updates itself** when no game is open. You can turn that off in Settings.

**Tested on a PC only, not on a PS5 yet.**

## What was new in 0.9.39

- **Unreal mods for installed games**: the console only lets an installed game see swapped files, not new ones, so a mod's `.pak` `.ucas` `.utoc` was never found. MADHOUSE now builds the mod into containers the game already has. Your real files stay as they are. Not yet tried on a real PS5.
- **Split screen**: some games crashed on things only player 1 has. A safety net now catches that while split screen is on.
- **ReShade**: Selective Color and Letterbox are new. HDR tools are left out, as the console does that part, and the rest of the preset runs.

## What was new in 0.9.38

- **Installed games** (packages) can only be read while they're open. MADHOUSE now studies their program by itself when you start them, so picture settings, script mods and Windows plugins get what they need. Tested on a stand-in, not yet on a real PS5.
- **Picture choices** can be made while such a game is closed. They join at the next start.
- **File loader**: the libraries a game brings along are kept for every game, so the loader no longer stops at "one step is missing".

## What was new in 0.9.37

- **Crash notes** say where in the game it happened, even if the rest can't be written.
- **Save a report** also lists what MADHOUSE has laid over the game, and whether the file loader is in place.

- **UE4SS Lua mods** (0.9.36): scripts that ask what kind of value a property holds (`Property:GetClass()`) now get an answer. Before, they stopped at that line.

## What was new in 0.9.34 and 0.9.35

Some mods MADHOUSE used to refuse now install, without needing a PC program.

- **ReShade add-ons** (`.addon64`) that only use ReShade to get started run like any other plugin.
- **007 First Light:** mods in Simple Mod Framework's source form are built on the console from your own game, as long as they only change values.
- **PC version of GTA IV:** sound mods go into the game's `.rpf` sound archives by themselves.
- A mod with several options starts with the one that fits your game best.
- If a mod can't be built, the message says why.

**Tested on a PC only, not on a PS5 yet.**

## What was new in 0.9.33

- **MADDS4: use a DualShock 4 in PS5 games.** Open **Settings**, then **PS4 controllers**. Start it, press **Add a controller**, and hold Share and PS on the controller. It can start by itself with MADHOUSE. The PS5 sees the controller as a DualSense, so no game is patched. It's built on [AnyPad](https://codeberg.org/elmonomalva0/Any-Pad-ps5) by elmonomalva0.

**Not tested on a console by us yet.** Others confirmed the same method with a DualShock 4 on firmware 10.01 and 14.23. Leave your DualSense on while it runs: if it switches off, it can stay blinking blue until you restart the PS5.

## What was new in 0.9.32

- **PS4 games on an extended storage drive show up.** The console keeps their details in another folder than for internal games, and MADHOUSE never looked there. If the details are missing altogether, it reads them from the game's own package.
- **MADHOUSE knows which game a mod is for.** It reads that from the mod itself. Files waiting in the inbox or on USB only show at the game they belong to, and a mod sent to the wrong game goes to the right one.
- **Mods for 007 First Light and other Glacier games** (`.rpkg`). Mods that want the same slot no longer clash: each gets its own number, and the game's list is updated to match.
- **Windows mod menus that are one file** (such as `winmm.dll`) are no longer mistaken for ReShade. They find Unreal's object list, names and event function by themselves now.
- **Mods that need another mod** wait for it and switch on when you add it.
- **Away from home** uses four message services at once instead of one, so a blocked one doesn't matter.
- **Start with the console:** a switch in Settings for nexHEN. nexHEN also keeps showing MADHOUSE as running after an update.
- **Split screen (experiment):** a new tab for Unreal games. It asks the game's engine for a second player: a copy of the main character, or the other one if the game has one. Some games won't take a second player.
- **VIModLoader 0.36** for GTA VI. After updating, restart the PS5 once.
- When a mod can't be used, the reason is clearer.

**Tested on a PC only, not on a PS5 yet.** 

## What was new in 0.9.31

- **Many more Windows plugins can start.** Most `.dll` and `.asi` mods need Microsoft's C++ library next to them. MADHOUSE now brings one along by itself (Wine's open source version) when a plugin asks for it, and takes it away with the plugin.
- **Over 200 more Windows functions**, for files, threads, windows, time and text.
- **Fixed:** plugins made with newer versions of Visual Studio could crash after handling an error of their own.
- **Fixed:** plugins that search through the whole game no longer stop at places that don't exist on PS5.

**Tested on a PC only, not on a PS5 yet.** UE4SS mods written in C++ still don't run. UE4SS's own library now loads and starts in the test program, but it doesn't find its way around the game yet.

## What was new in 0.9.30

- **Blueprint mods work like the loader on PC does it.** Mods that come as a `LogicMods` folder are put into every level by MADHOUSE, with no extra loader. It also spots them without that folder, by what is inside the pak. The pak itself must be one the PS5 version can read.
- **More of UE4SS for Lua mods.** Scripts can change maps (add, remove, clear), listen in on the game's own events, use the newer text types and change function flags. Checked against UE4SS's own list of functions.
- **Games are found in more places.** `homebrew`, `etaHEN/games`, `games` and the top folder of the internal storage, extended storage and every USB drive, also when a game sits one folder deeper. Folder names don't matter.
- **Backported PS5 games that carry a PS4 info file** are no longer mistaken for PS4 games.
- **Checked on 500 made-up games.** A test invents games with random names, folders, letter case and drives, and mods each one. Every game was found and every mod landed where the game reads it.

**Tested on a PC only, not on a PS5 yet.** UE4SS mods written in C++ (a `dlls` folder with `main.dll`) still don't run. Lua and Blueprint ones do.

## What was new in 0.9.29

- **Mod menus and trainers draw over the game.** Most PC trainers draw their own window with Direct3D 11 or 12. MADHOUSE now gives them a stand-in for the PC's graphics, catches what the menu draws, and lays it over the game's picture. It works from the drawing itself, so it isn't tied to one menu library or one mod. On a PC it was checked with Dear ImGui, which many of these menus are built on, in both versions.
- **You can use them with the controller.** With a menu open, your finger on the touchpad moves the pointer and pressing the touchpad clicks.
- **Plugin keys are in the Keys tab**, next to the ones of script mods. Each gets a free button by itself, and you can change it, also while the game runs.
- **Fixed:** plugins that ask for memory near the game's program get room in more games.

**Tested on a PC only, not on a PS5 yet.** Menus that draw things in 3D, such as boxes around enemies placed by the graphics chip, and menus made with Direct3D 9, Vulkan or OpenGL don't show.

## What was new in 0.9.28

- **Newer Unreal games are recognised**, up to Unreal 5.6. Their code reaches the engine's object list in another way, and MADHOUSE knows both now. This is for script mods, graphics settings and Windows plugins. Checked against the program of a real Unreal 5.6 game for PS5, not in the running game yet.
- **Class functions are matched by a better rule.** On that game it is right for all 5,099 object classes.

## What was new in 0.9.27

- **No PC `.exe` needed for Unreal games.** MADHOUSE gives Windows plugins a stand-in for the PC program, made from the engine inside your PS5 game: the object list, the names, the world, the engine object and the function every event goes through. Plugins that search for those find them. Plugins with fixed addresses are recognised by how they use them.
- **Mods that are one file named like a Windows library** (`winmm.dll`, `version.dll` and so on) go in as mods. Earlier versions took them for loaders and left them out.
- **Class functions land in the right place.** PC and console compilers number them differently, and MADHOUSE corrects for that now, in every game.

For games that don't use Unreal, a plugin that reaches into the game still needs a map: from your PC `.exe`, or [shared by someone else](maps). **Tested on a PC only, not on a PS5 yet.**

## What was new in 0.9.26

- **MADHOUSE is its own plugin loader now.** 64-bit Windows plugins (`.asi`, `.dll`) run inside a PS5 game, in the same MADHOUSE part that already runs scripts. No other loader, no list made for one mod.
- **Any game can get a map.** Send the `.exe` of your own PC copy to the game's page. MADHOUSE matches it with the PS5 version by itself, function by function. Plugins use that map to call the game, change its values and take over its functions.
- **Maps can be shared.** A map only says where things are, with nothing of the game in it. If one for your game version is in [maps](maps), MADHOUSE gets it by itself and you don't need the PC game.
- **Keyboard keys a plugin listens for become buttons** (hold the touchpad and press another button). The game's page lists them.
- **The page says what really happened** the last time the game ran: which plugins ran, how many functions they took over, and what they couldn't find.

**This is new and tested on a PC only, not on a PS5 yet.** Plugins that change the inside of a function don't work yet. PC programs that are packed or encrypted can't be read. [How to use it](docs/GUIDE.md#windows-plugins)

## What was new in 0.9.25

- **GTA VI mods (`.asi`, `.dll`, Luau).** They run in [VIModLoader](https://github.com/flashierpeak/VIModLoader) by flashierpeak, a loader made for the PS5. You add the mod's zip as you downloaded it. MADHOUSE unpacks it, puts each file where the loader looks, leaves the PC installers out, downloads the loader once and starts it. Turning the mod off takes its files out again. The loader has its own switch under the mod list.
- **MADHOUSE says what a Windows plugin needs**, in every PS5 game. It reads that from the plugin itself: "made for UE4SS.dll", for example, or "changes the PC game's own program".
- **PlayStation buttons in a mod's own text.** "Press F7" or "Hold LB + RB" on the screen becomes the button you really press, for Lua mods in Unreal games and script mods in GTA IV.
- **Reset its settings**, in a script mod's details: the mod starts as it came, and its buttons stay.
- The storage line for the phone or PC is gone, since browsers don't tell how much is free.

**Tested on a PC so far, not confirmed on a PS5.** VIModLoader is a beta: the game can crash and the console can restart. Save first, and stay offline.

## What was new in 0.9.24

- **Play your PS5 on your phone or PC, inside MADHOUSE.** Open a game and press **Play on this iPhone** (or phone, tablet, PC). The game starts on the PS5 and its picture and sound show up right there, with a controller on the screen. A Bluetooth controller works too. Close it and keep playing on the TV: it's the same running game.
- **Use it away from home, free and without an account.** Switch it on in **Settings** and open the private link it gives you. The same MADHOUSE then opens anywhere: add mods, start games, play. The connection goes straight between your device and your PS5, and it's encrypted.
- **Tailscale is gone.** MADHOUSE has its own way now. If an older version had switched it on, it's stopped and its file is removed.
- **Mods added from a phone no longer get mixed up.** Every file goes to the game you picked it for, even if you open another game while it sends. If the connection drops, it tries again. A mod that turns out to be for another of your games is put there by itself.
- **Storage** in Settings shows the PS5's free and total space.

**Tested on a PC so far, not confirmed on a PS5.** The PS5 has to be on, with MADHOUSE running. Some mobile networks block direct connections. [How to use it](docs/GUIDE.md#play-on-your-phone-or-pc)

## What was new in 0.9.22

- **Windows plugins can run (`.asi`, `.dll`).** MADHOUSE now has a translator: a 32-bit Windows processor in software. It runs the plugin's own code and answers what it asks of Windows, ScriptHook and the game. Nothing in it is made for one mod. It works for ScriptHook plugins on the GTA IV port made from the Xbox 360 game.
- **What the translator can't do:** plugins that only change the PC game's program at fixed places. The port has another program, so there is nothing for them to change. MADHOUSE says so when you add one.
- **No more versions of single mods.** Earlier versions had their own copy of what two plugins do. Those are gone. What they had set in the game goes back to how it was.
- **A switch for the file loader**, on the game's page, once MADHOUSE has added it.

All of this is tested on a PC, not on a console yet.

## What was new in 0.9.21

- **The file loader some games need comes by itself**, for games such as Marvel's Spider-Man 2.
- **PS4 games on a PS5** take file mods, and there is a **first MADHOUSE for PS4**: [madhouse-ps4.elf](https://github.com/FrostyHostMC/MADHOUSE/raw/main/madhouse-ps4.elf). [How to use it](docs/GUIDE.md#ps4).
- **Frame rate counter in the game**, in the **Picture** tab once you pick a frame rate limit.
- **Sounds on the PS5:** a new way to play them. If you still hear nothing, run the sound test in Settings.

## What was new in 0.9.20

- **Many more ReShade effects**: sharpening, bloom, blur, edge smoothing, tilt shift, fake HDR and more, also in games that show their frames from the CPU. Effects that need depth, such as MXAO, SSDO and depth of field, aren't possible yet.

## What was new in 0.9.18

- **Marvel's Spider-Man 2:** a fix for the crash (CE-108255-1) with mods on. After updating, turn your Spider-Man 2 mods off and on once.

## What was new in 0.9.17

- **Marvel's Spider-Man 2:** fixes for "Couldn't read this game's index". If it still can't be read, MADHOUSE now says exactly why.
- **ReShade presets with Lightroom and FilmicPass** work now. FXAA, SMAA and Deband no longer count as missing.

## What was new in 0.9.16

- **More Lua mods can run.** The script engine now has data tables, enum names and typed commands, among others. About 50 more real mods were [checked on a PC](docs/TESTED.md#checked-on-a-pc).
- **Another try at the app sounds.** They could stay silent on a PS5 although the output was open. If you still hear nothing, press Test next to Sounds in Settings: it goes through five ways.

Everything before that is in the [changelog](CHANGELOG.md).

## What it does

- Finds your PS5 and PS4 games, on the console and on USB or external drives.
- Takes a PC mod as a zip, 7z or rar and works out where each file goes, also inside the game's own packed files.
- Merges mods that change the same settings file.
- Runs Lua and C# script mods in its own engine, and puts PC keys on your controller with what each key does spelled out.
- Turns mods on and off with a switch, and takes them out cleanly.
- Searches Nexus Mods and GameBanana for the exact game you picked, and updates your mods.
- Opens on the PS5, your phone or a PC.

| | |
|---|---|
| ![Library](docs/images/library.jpg) | ![Mods](docs/images/mods.jpg) |

<sub>Screenshots use made-up games.</sub>

## Does it work with my game?

| | On a real PS5 so far | More |
|---|---|---|
| ✅ | Mafia: The Old Country: file mods, ReShade presets, Lua script mods, controller buttons | [Test results](docs/TESTED.md) |
| 🟢 🟡 🔴 | More than 90 popular games sorted into likely, maybe and not yet, before anyone has tried them | [Games](docs/GAMES.md) |

> **This is an early beta, tested on one console so far.** Script mods and picture settings start locked for each game, because a version before 0.6.1 once turned the console off.

## What you need

- A jailbroken PS5. It has only been tested on **14.42**.
- An ELF loader or payload manager
- kstuff
- [ShadowMount+](https://github.com/drakmor/ShadowMountPlus), running. It layers the mod over the game, so mods don't load without it.
- [nexHEN](https://github.com/ItsJokerZz/nexHEN), only for script mods and picture settings

## Install

1. Download [`madhouse.elf`](https://github.com/FrostyHostMC/MADHOUSE/raw/main/madhouse.elf), or use a command:

   ```sh
   curl -L -o madhouse.elf https://github.com/FrostyHostMC/MADHOUSE/raw/main/madhouse.elf
   ```

2. Copy it over FTP to your payload folder, for example `/data/nexHEN/payloads/`.
3. Start your jailbreak and ShadowMount+, then run `madhouse.elf`.
4. The MADHOUSE icon shows up on your home screen.

Run `madhouse.elf` again after every restart. Next: [add your first mod](docs/GUIDE.md#add-a-mod).

To check the download, compare it with [`madhouse.elf.sha256`](madhouse.elf.sha256).

## Find your way

| Page | What's in it |
|---|---|
| [Guide](docs/GUIDE.md) | Adding, updating and removing mods, and what to do when something goes wrong |
| [What works](docs/FEATURES.md) | Every feature and every kind of mod, with its status |
| [Games](docs/GAMES.md) | Which popular games are likely to work, and why |
| [Test results](docs/TESTED.md) | What was tried on a real PS5, and what was checked on a PC |
| [Changelog](CHANGELOG.md) | Every version, newest first |
| [How it works](docs/TECHNICAL.md) | For developers, and how to build it |

## Help test

Tried a game or a mod? [Tell us how it went](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose), good or bad, and it goes on the [test results](docs/TESTED.md). **Hide your IP address** in any photo or log you post. Or join the [MADHOUSE Discord](https://discord.gg/j3BX7GkHWm).

## Good to know

- Your game files are never edited. Mods go in a separate layer that ShadowMount+ puts over the game.
- Anyone on your home network can open the MADHOUSE page while it runs.
- Whoever has your private link can use your PS5 through MADHOUSE. Don't post it. **Make a new link** in Settings turns the old one off.
- Searching for mods sends the game's name and your search words to that mod site. MADHOUSE collects nothing.
- Don't use mods online. You could get banned.
- MADHOUSE doesn't include games or mods. Use it with games you own.
- You use it at your own risk.

## Credits

- **trumank** for [patternsleuth](https://github.com/trumank/patternsleuth) (MIT OR Apache-2.0), whose list of Unreal search patterns helped build the stand-in
- **The Wine project** for the C++ library (`msvcp140` and its companions, from Wine 9.0, LGPL-2.1 or later, [source](https://gitlab.winehq.org/wine/wine/-/tree/wine-9.0/dlls)), built by [Kron4ek](https://github.com/Kron4ek/Wine-Builds)
- **ItsJokerZz** for [CoD-x](https://github.com/ItsJokerZz/CoD-x) (GPL-3.0), which runs Call of Duty maps, mods and scripts, and which MADHOUSE downloads when you add one.
- **letilav0** for [VISE](https://github.com/letilav0/VISE) (MIT), which runs Luau scripts for GTA VI.
- **Powzix** for [ooz](https://github.com/powzix/ooz) (GPL-3.0), which opens packed textures, and **CUE4Parse** and **AMD's addrlib** for how the PS5 stores them.
- **flashierpeak** for [VIModLoader](https://github.com/flashierpeak/VIModLoader) (GPL-3.0), which MADHOUSE downloads for GTA VI mods, whose source showed how such mods are laid out, and whose exception code the plugin loader is built on
- **elmonomalva0** for [AnyPad PS5](https://codeberg.org/elmonomalva0/Any-Pad-ps5) (GPL-3.0-or-later), which MADDS4 is built on, and **SAD-DAB** for confirming it on 14.23
- **derx05** for the [007 First Light toolbox](https://github.com/derx05/gaming-007FirstLight-toolbox) and **glacier-modding** for RPKG-Tool, which document the format of Glacier's archives and lists
- **Atampy26** for [glacier-bin1](https://github.com/atampy25/glacier-bin1) and [quickentity-rs](https://github.com/atampy25/quickentity-rs), which show how Glacier's scene files are laid out
- **Darkatek7** and contributors for [ProsperoSunshine](https://github.com/Darkatek7/ProsperoSunshine) (GPL-3.0). MADHOUSE uses its code to read the PS5's picture and sound and to add a controller
- **Paul-Louis Ageneau** and contributors for [libdatachannel](https://github.com/paullouisageneau/libdatachannel) and libjuice, the makers of usrsctp, libsrtp, plog and Opus, and [ntfy](https://ntfy.sh) with the people behind ntfy.envs.net, ntfy.adminforge.de and ntfy.hostux.net, which passes the first two notes on when you're away
- **quer3q** for [ampr-emu-ng](https://github.com/quer3q/ampr-emu-ng) (GPL-3.0), which MADHOUSE downloads for games that need it
- **ps4-payload-dev** for the [PS4 SDK](https://github.com/ps4-payload-dev/sdk), and **jocover**, **SiSTR0** and GoldHEN for the [afr plugin](https://github.com/GoldHEN/GoldHEN_Plugins_Repository)
- **drakmor** for [ShadowMount+](https://github.com/drakmor/ShadowMountPlus) and [ampr_emu](https://github.com/drakmor/ampr_emu)
- **ItsJokerZz** for [nexHEN](https://github.com/ItsJokerZz/nexHEN)
- **John Törnblom** and contributors for the [PS5 payload SDK](https://github.com/ps5-payload-dev/sdk)
- **Ekey** for [NFS.BIN.Tool](https://github.com/Ekey/NFS.BIN.Tool), which documents the ZDIR/ZZDATA format
- **HSgod** and contributors for [ViceTuner](https://github.com/HSgod/ViceTuner), which the picture effects build on
- **Hazard** for ScriptHookDotNet and **Aru** for the first GTA IV script hook, which GTA IV scripts are written for
- **Tkachov** for Overstrike, which showed how Spider-Man 2 mods are built
- **ThirteenAG** for [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader), which MADHOUSE adds to Windows games
- **elripalda**, **OZORDI** and **ReXGlue** for the open source of the GTA IV port, which showed how to reach the game's script functions
- **prod80** (Bas Veth) for the [Selective Color](https://github.com/prod80/prod80-ReShade-Repository) effect
- **CeeJay.dk** and others for [SweetFX](https://github.com/CeeJayDK/SweetFX)
- **bt-rs** for [skyrim-ps5-modding](https://github.com/bt-rs/skyrim-ps5-modding), which documents what the PS5 version of Skyrim accepts
- **YTDxDAkeno** for [AKENO PS5 Mod Manager](https://github.com/YTDxDAkeno/AKENO-PS5-MOD-MANAGER), which helped with API notes
- **UE4SS-RE** for [RE-UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) (MIT), whose C++ interface MADHOUSE answers to
- **crosire** for [ReShade](https://github.com/crosire/reshade), and the **OpenGNM** contributors for [opengnm-psbc](https://github.com/PS4-OpenGNM/opengnm-psbc), used in the [effect compiler](src/ue/fxc) being worked on
- **Paulo Victor Villela** for [MafiaFreeRide](https://github.com/pvictorlv/MafiaFreeRide), which first showed how parts of Mafia: The Old Country can be reached from a script
- The makers of Lua, Mbed TLS, libarchive, xz, zlib and the Big Shoulders and Hanken Grotesk fonts

© 2026 StoneByte. Licensed under [GPL-3.0](LICENSE): you may share and change MADHOUSE if you keep the [notice](NOTICE), share your source under the same license, and give a changed version its own name. Licenses for the parts by others are in [`licenses`](licenses).

Not connected to Sony, Nexus Mods, GameBanana or any game studio.
