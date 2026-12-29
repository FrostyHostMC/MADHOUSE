<div align="center">

<img src="docs/images/icon.png" width="140" alt="MADHOUSE icon">

# MADHOUSE

**A mod manager that runs on the PS5 itself.**<br>
Pick a game, add a PC mod, play. Your real game files are never changed.

![Version](https://img.shields.io/badge/version-0.9.11_beta-7434ff) ![Firmware](https://img.shields.io/badge/tested_on-14.42-5a21c4) ![License](https://img.shields.io/badge/license-GPL--3.0-0b0713) [![Discord](https://img.shields.io/badge/Discord-join_us-5865F2?logo=discord&logoColor=white)](https://discord.gg/j3BX7GkHWm)

[**Download madhouse.elf**](https://github.com/FrostyHostMC/MADHOUSE/raw/main/madhouse.elf) · [What works](#what-works-right-now) · [Tested games](docs/TESTED.md) · [Changelog](CHANGELOG.md) · [**Discord**](https://discord.gg/j3BX7GkHWm)

</div>

> [!CAUTION]
> **Always check that you have the newest version.** Updates come out often.
>
> 1. Open MADHOUSE on your PS5, go to **Settings** and look at **Version**.
> 2. If it says a new version is out, press **Update** and wait for it to finish.
> 3. **On 0.7.0 or older there is no Update button.** [Download madhouse.elf](https://github.com/FrostyHostMC/MADHOUSE/raw/main/madhouse.elf) one more time, copy it over the old one and run it. The version badge at the top of this page is always the newest one.
>
> Please do this before you report a problem. It may already be fixed.

![MADHOUSE home screen](docs/images/home.jpg)

> **This is an early beta, tested on one console so far.** File mods, ReShade looks, Lua script mods and their controller buttons have all worked on a real PS5, in one game. Script mods and picture settings start locked for each game, because a version before 0.6.1 once turned the console off. See [what works](#what-works-right-now) before you install.

## What it does

- Finds your native PS5 games, on the console and on USB or external drives. PS4 games and apps are left out.
- Takes a PC mod as a zip, 7z or rar and works out where each file goes.
- Opens the game's own packed files when a mod needs to go inside them, and mods that arrive as such a pack.
- **Merges** mods that change the same settings file, so both keep working. If they set the same value, the lower one in the list wins.
- Recognises installers and options that come with a mod. You pick them with your controller.
- Runs Lua and C# script mods in its own engine, and lets you put any PC key on a controller button, with what each key does spelled out.
- Turns mods on and off with a switch, and changes their order when two of them touch the same file.
- Uninstalls cleanly: the mod leaves the game, the app and your inbox.
- Searches Nexus Mods and GameBanana for mods made for the exact game you picked.
- Saves your setup as a small modlist file you can share.
- Puts its own icon on the home screen, and opens on your phone or PC too.

| | |
|---|---|
| ![Library](docs/images/library.jpg) | ![Mods](docs/images/mods.jpg) |

<sub>Screenshots use made-up games.</sub>

## What works right now

✅ works on a real PS5 · 🧪 passes on the test setup, not tried on a PS5 yet · ⚠️ partly · ❌ not yet

### The app

| Feature | Status | Notes |
|---|---|---|
| Finding games, covers, interface | ✅ | |
| Adding a mod from the inbox | ✅ | |
| Turning a mod off and on | ✅ | |
| Controller buttons for a mod's keys | ✅ | Confirmed with a script mod's menu. Per game and per mod |
| What each key does | 🧪 | Read from the mod's own files and its web page. Tested on a PC |
| Uninstall and Back to original | 🧪 | |
| Merging mods, OpenIV packages, FOMOD installers | 🧪 | |
| Nexus Mods and GameBanana search, mod updates | 🧪 | |
| Updating MADHOUSE from inside the app | ✅ | From 0.9.2 on, also where the DNS blocks GitHub |
| Save a report | 🧪 | |
| App sounds | ⚠️ | Silent on the console they were tried on. Since 0.9.11 MADHOUSE plays them itself instead of the browser. Not confirmed yet |

### Mods, by type

| Mod | Games | Status | Notes |
|---|---|---|---|
| `.pak` `.ucas` `.utoc` | Unreal | ✅ | One game so far. PC-only textures or models may look wrong |
| Lua scripts (UE4SS) | Unreal | ⚠️ | Scripts, menus and buttons work. One big mod still crashed the game |
| ReShade presets | Native PS5 games | ✅ | One game so far |
| FPS limit, 120 Hz, graphics settings | Native PS5 games | ⚠️ | The frame counter works. Going above a game's own limit isn't confirmed |
| C# scripts (BepInEx, MelonLoader, Unity Mod Manager) | Unity | 🧪 | |
| Plugins and scripts (`.esp` `.esm` `.esl` `.pex`) | Skyrim | 🧪 | |
| PC textures and animations | Skyrim | ❌ | They need converting to the PS5's own kind. MADHOUSE says so when you add one |
| SKSE plugins | Skyrim | ❌ | Windows machine code |
| Files inside packed game files | RPF, IMG, BSA, BA2, FAT/DAT, PSARC, PAK, ZDIR, ZIP | 🧪 | Checked on copies of real game files. Not BA2 texture packs |
| .NET scripts (`.net.dll`) and Lua scripts | GTA IV, the port made from the Xbox 360 game | 🧪 | Run in MADHOUSE's own engine. `.cs` source files don't |
| ScriptHookVDotNet scripts | GTA V | ❌ | Recognised, but the PS5 version's functions are unknown |
| `.asi`, `.dll` and loose files | Windows games run through Wine on the PS5 | 🧪 | Placed in the game's own folder. The mod loader and script hook are added for you |
| .NET scripts (`.cs`, `.net.dll`) | Windows games run through Wine on the PS5 | 🧪 | Placed with their script hook. The port must have .NET for them to start, and that isn't confirmed |
| Windows machine code (native `.dll`, `.asi`) | Native PS5 games | ❌ | It needs a stand-in for Windows and for each game's script hook |

Every result from a real console is on the [tested list](docs/TESTED.md). Ideas for what to try next are in [games worth trying](docs/GAMES.md). A PC mod isn't guaranteed to load on PS5. Mods that change textures, models or materials are the riskiest, because they are often built only for PC.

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

Run `madhouse.elf` again after every restart.

To check the download, compare it with [`madhouse.elf.sha256`](madhouse.elf.sha256).

## Update

MADHOUSE looks here for a new version when it starts and every six hours. When there is one, Home and **Settings** show an **Update** button.

1. Close your game.
2. Press **Update**, then **Update now**.
3. Wait on the loading screen. MADHOUSE downloads the new version, checks it, replaces the old file and starts it.

<img src="docs/images/update.jpg" width="640" alt="The update screen">

If the download is damaged or stops early, nothing is changed. If MADHOUSE says it couldn't start by itself, load `madhouse.elf` again the way you always do.

**By hand**, or if you have 0.7.0 or older: download the new `madhouse.elf`, copy it over the old one and run it. The old version closes by itself.

That's all. **Don't delete the icon or `/data/madhouse`.** That folder holds your mods, settings and covers. Read the [changelog](CHANGELOG.md) to see what's new.

## Add a mod

1. Put the mod in `/data/madhouse/inbox/` **still zipped**. A folder called `madhouse` on a USB drive works too, or send it from your phone at the address shown in Settings.
2. Close the game.
3. In MADHOUSE, open the game, go to **Add a file** and press **Add**.
4. Start the game.

MADHOUSE reads the game's files by itself. If it can't yet, it saves your mod and asks you to start the game once. Close the game again and the mod goes on by itself.

## Mods that ask you to choose

Some mods come with options, such as a size or a colour. MADHOUSE installs the usual choice right away. To change it, open the mod's details and pick another. It takes effect the next time the game starts.

<img src="docs/images/choices.jpg" width="640" alt="A mod with options to pick">

## Update your mods

MADHOUSE looks for newer versions of your mods on Nexus Mods and GameBanana, soon after you add one and then twice a day. When there is one, you get a message on the PS5, and the mod shows an **Update** button.

- **GameBanana:** press **Update** and MADHOUSE does the rest. Turn on **Update mods by itself** in Settings and you don't have to press anything. It waits until the game is closed.
- **Nexus Mods:** you have to sign in there to download, so MADHOUSE shows a code to scan with your phone. Add the new zip like any mod. It takes the old one's place and keeps your settings.
- **Go back:** the version before is kept. Open the mod and press **Go back**.

It knows where a mod is from by its download, by the zip itself, or by the name Nexus gave the zip. If it can't tell, open the mod and press **Add its page**.

<img src="docs/images/mod-updates.jpg" width="640" alt="Mods with an update">

## Remove mods

- **One mod:** open its details and press **Uninstall**. Its settings, saves and inbox zip go too. Zips on a USB drive are left alone.
- **All mods:** press **Back to original**, then choose **Turn everything off** to keep them in the list, or **Delete everything** to erase them.


Mods turn themselves off after the PS5 restarts, so a bad one can't follow you. You can change that for each game.

## Uninstall MADHOUSE

1. For each game with mods, press **Back to original** and choose **Delete everything**.
2. In **Settings**, press **Close MADHOUSE**.
3. Delete the MADHOUSE icon from the home screen, like any other app.
4. Over FTP, delete `madhouse.elf` from your payload folder.
5. Delete the folder `/data/madhouse`.

Your games stay as they are. If you deleted the folder while mods were still on, run `madhouse.elf` once more. It finds the leftovers and takes them off.

## If something goes wrong

| Problem | Try this |
|---|---|
| The mod doesn't show in the game | Check that ShadowMount+ is running, then fully close the game and start it again |
| The game crashes or won't start | Press **Back to original** and choose **Turn everything off** |
| A game is missing | Press **Scan** in Settings. Only native PS5 games are listed |
| The mod sites don't load | Check the PS5's internet and DNS. A DNS that blocks Sony may block other sites too |
| The update says it can't reach the site | Your DNS blocks GitHub. From 0.9.2 MADHOUSE goes around that. On an older version, load the newest `madhouse.elf` once by hand |
| The app has no sound | In **Settings**, press **Test** next to **Sounds**. It tries every way and keeps the one you can hear |
| A game crashed with script mods on | Open the game, press **Save** next to **Save a report**, and attach the zip to an [issue](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose) |
| The PS5 turned off | Open the game's **Picture** tab, then **What happened**, and [report it](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose) |

## Help test

Tried a game or a mod? [Tell us how it went](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose), good or bad, and it goes on the [tested list](docs/TESTED.md). **Hide your IP address** in any photo or log you post.

Want to talk about it, share a modlist or get help? Join the [MADHOUSE Discord](https://discord.gg/j3BX7GkHWm).

## Good to know

- Your game files are never edited. Mods go in a separate layer that ShadowMount+ puts over the game.
- Anyone on your home network can open the MADHOUSE page while it runs.
- Searching for mods sends the game's name and your search words to that mod site. MADHOUSE collects nothing.
- Don't use mods online. You could get banned.
- MADHOUSE doesn't include games or mods. Use it with games you own.
- You use it at your own risk.

## More

- [Changelog](CHANGELOG.md)
- [Tested games and mods](docs/TESTED.md)
- [How it works, and how to build it](docs/TECHNICAL.md)

## Credits

- **drakmor** for [ShadowMount+](https://github.com/drakmor/ShadowMountPlus) and [ampr_emu](https://github.com/drakmor/ampr_emu)
- **ItsJokerZz** for [nexHEN](https://github.com/ItsJokerZz/nexHEN)
- **John Törnblom** and contributors for the [PS5 payload SDK](https://github.com/ps5-payload-dev/sdk)
- **Ekey** for [NFS.BIN.Tool](https://github.com/Ekey/NFS.BIN.Tool), which documents the ZDIR/ZZDATA format
- **HSgod** and contributors for [ViceTuner](https://github.com/HSgod/ViceTuner), which the picture effects build on
- **Hazard** for ScriptHookDotNet and **Aru** for the first GTA IV script hook, which GTA IV scripts are written for
- **elripalda**, **OZORDI** and **ReXGlue** for the open source of the GTA IV port, which showed how to reach the game's script functions
- **CeeJay.dk** and others for [SweetFX](https://github.com/CeeJayDK/SweetFX)
- **bt-rs** for [skyrim-ps5-modding](https://github.com/bt-rs/skyrim-ps5-modding), which documents what the PS5 version of Skyrim accepts
- **YTDxDAkeno** for [AKENO PS5 Mod Manager](https://github.com/YTDxDAkeno/AKENO-PS5-MOD-MANAGER), which helped with API notes
- **crosire** for [ReShade](https://github.com/crosire/reshade), and the **OpenGNM** contributors for [opengnm-psbc](https://github.com/PS4-OpenGNM/opengnm-psbc), used in the [effect compiler](src/ue/fxc) being worked on
- The makers of Lua, Mbed TLS, libarchive, xz, zlib and the Big Shoulders and Hanken Grotesk fonts

© 2026 StoneByte. Licensed under [GPL-3.0](LICENSE): you may share and change MADHOUSE if you keep the [notice](NOTICE), share your source under the same license, and give a changed version its own name. Licenses for the parts by others are in [`licenses`](licenses).

Not connected to Sony, Nexus Mods, GameBanana or any game studio.
