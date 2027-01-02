# How to use MADHOUSE

[Back to the front page](../README.md)

- [Add a mod](#add-a-mod)
- [Mods that ask you to choose](#mods-that-ask-you-to-choose)
- [Update your mods](#update-your-mods)
- [Remove mods](#remove-mods)
- [Update MADHOUSE](#update-madhouse)
- [Your own app sounds](#your-own-app-sounds)
- [Uninstall MADHOUSE](#uninstall-madhouse)
- [If something goes wrong](#if-something-goes-wrong)

## Add a mod

1. Put the mod in `/data/madhouse/inbox/` **still zipped**. A folder called `madhouse` on a USB drive works too, or send it from your phone at the address shown in Settings.
2. Close the game.
3. In MADHOUSE, open the game, go to **Add a file** and press **Add**.
4. Start the game.

MADHOUSE reads the game's files by itself. If it can't yet, it saves your mod and asks you to start the game once. Close the game again and the mod goes on by itself.

## Mods that ask you to choose

Some mods come with options, such as a size or a colour. MADHOUSE installs the usual choice right away. To change it, open the mod's details and pick another. It takes effect the next time the game starts.

<img src="images/choices.jpg" width="640" alt="A mod with options to pick">

## Update your mods

MADHOUSE looks for newer versions of your mods on Nexus Mods and GameBanana, soon after you add one and then twice a day. When there is one, you get a message on the PS5, and the mod shows an **Update** button.

- **GameBanana:** press **Update** and MADHOUSE does the rest. Turn on **Update mods by itself** in Settings and you don't have to press anything. It waits until the game is closed.
- **Nexus Mods:** you have to sign in there to download, so MADHOUSE shows a code to scan with your phone. Add the new zip like any mod. It takes the old one's place and keeps your settings.
- **Go back:** the version before is kept. Open the mod and press **Go back**.

It knows where a mod is from by its download, by the zip itself, or by the name Nexus gave the zip. If it can't tell, open the mod and press **Add its page**.

<img src="images/mod-updates.jpg" width="640" alt="Mods with an update">

## Remove mods

- **One mod:** open its details and press **Uninstall**. Its settings, saves and inbox zip go too. Zips on a USB drive are left alone.
- **All mods:** press **Back to original**, then choose **Turn everything off** to keep them in the list, or **Delete everything** to erase them.


Mods stay on when the PS5 restarts. Start MADHOUSE before the game, so script mods and picture settings can join. If the PS5 goes down while a game runs with mods, they turn off for that game: switch them on one at a time to find the one that did it. To turn them off at every restart, open the game and go to **Options**.

## Update MADHOUSE

MADHOUSE looks here for a new version when it starts and every six hours. When there is one, Home and **Settings** show an **Update** button.

1. Close your game.
2. Press **Update**, then **Update now**.
3. Wait on the loading screen. MADHOUSE downloads the new version, checks it, replaces the old file and starts it.

<img src="images/update.jpg" width="640" alt="The update screen">

If the download is damaged or stops early, nothing is changed. If MADHOUSE says it couldn't start by itself, load `madhouse.elf` again the way you always do.

**By hand**, or if you have 0.7.0 or older: download the new `madhouse.elf`, copy it over the old one and run it. The old version closes by itself.

That's all. **Don't delete the icon or `/data/madhouse`.** That folder holds your mods, settings and covers. Read the [changelog](../CHANGELOG.md) to see what's new.

## Your own app sounds

Put `click.wav` and `intro.wav` in `/data/madhouse/sounds`. They have to be 16-bit and 48 kHz. `click.wav` is used for buttons, `intro.wav` when the app opens. Delete them to get the built-in sounds back.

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
| A game is missing | Press **Scan** in Settings. PS5 and PS4 games are listed, apps and homebrew are not |
| The mod sites don't load | Check the PS5's internet and DNS. A DNS that blocks Sony may block other sites too |
| The update says it can't reach the site | Your DNS blocks GitHub. From 0.9.2 MADHOUSE goes around that. On an older version, load the newest `madhouse.elf` once by hand |
| The app has no sound | In **Settings**, press **Test** next to **Sounds**. It tries every way and keeps the one you can hear |
| A mod doesn't do anything | Open **Logs**, pick the game and look under **Problems** |
| A game crashed with mods on | Open **Logs**, pick the game and press **Download** (or **Open on my phone**). Attach it to an [issue](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose) |
| The PS5 turned off | Open the game's **Picture** tab, then **What happened**, and [report it](https://github.com/FrostyHostMC/MADHOUSE/issues/new/choose) |

## GTA VI mods

1. Close the game. Add the mod's zip as you downloaded it.
2. MADHOUSE gets VIModLoader and starts it. Wait for its message on the PS5.
3. Open the game. A message says which mods are in.

Some mods need a second one. SuperGTA and VI Emotes need [VISE](https://github.com/letilav0/VISE/releases): add that zip too. The buttons for each mod are on [VIModLoader's page](https://github.com/flashierpeak/VIModLoader#readme). It supports game versions 01.002.001 and 01.003.001.

It's a beta by another author. The game can crash and the console can restart, so save first and don't go online with mods.

## Play on your phone or PC

Open `http://` and your PS5's address with `:6660` on the phone or PC, pick a game and press **Play on this iPhone** (the name fits your device). Hold the phone sideways for the bigger picture.

- The first time, the PS5 may ask who is using the new controller. Pick your user with the buttons on the phone.
- Touch the controller on the screen, or connect a Bluetooth controller to the phone or PC. The buttons on the glass then disappear.
- No sound? Tap the picture once. Browsers wait for that.
- **Clear**, **Smooth** and **Save data** change the picture quality.
- **Close** ends the picture, not the game. It goes on running on the PS5.
- Remote Play, Share Play or a broadcast can hold the PS5's picture. Close them first.

## Use it away from home

1. On your phone or PC, at home, open MADHOUSE and go to **Settings**. Switch on **Use it away from home**.
2. Press **Open my link**. On the PS5's own screen there is a code to scan instead.
3. Add the page to your Home Screen or bookmarks. It works at home and away.

Free, no account, nothing to install. The PS5 has to be on, with MADHOUSE running. It can't be woken from rest mode.

**Keep the link to yourself.** Whoever has it can use your PS5 through MADHOUSE. **Make a new link** turns the old one off on every device.

If it says your networks don't let the two connect: switch between Wi-Fi and mobile data, or turn on UPnP in your router. MADHOUSE then asks the router for the one port it needs (UDP 47660). A few networks block direct connections completely, and there is no server in between that could help out.

## PS4

This is a first test version. Nobody has confirmed it on a real PS4 yet.

You need a jailbroken PS4 with [GoldHEN](https://github.com/GoldHEN/GoldHEN), an ELF loader such as [ps4-payload-dev/elfldr](https://github.com/ps4-payload-dev/elfldr), and GoldHEN's [`afr.prx`](https://github.com/GoldHEN/GoldHEN_Plugins_Repository/releases).

1. Copy `afr.prx` to `/data/GoldHEN/plugins/`.
2. Turn on plugins in GoldHEN's menu.
3. Send `madhouse-ps4.elf` to the ELF loader (port 9021).
4. Open the address it shows, on your phone or in the PS4's browser.
5. Pick a game, start it once so MADHOUSE can read its files, close it, and add a mod.

MADHOUSE adds one line for the game to GoldHEN's `plugins.ini` and keeps a copy of the old list. Script mods, ReShade and picture settings don't work on PS4 games yet.

## Windows plugins

For `.asi` and 64-bit `.dll` mods in PS5 games. New in 0.9.26 and not confirmed on a PS5 yet, so save first and stay offline. (GTA VI and GTA IV mods go their own way: just add them.)

1. Add the mod to its game like any other. MADHOUSE leaves out PC loaders such as `dinput8.dll`, because it does that job.
2. Unreal games need nothing more. For other games, look at **Windows plugins** below the mod list. If it asks for a map, send the `.exe` of your own PC copy of the game, the same way you add a mod. It takes a minute or two, and the `.exe` stays on your PS5.
3. Load nexHEN, then start the game from MADHOUSE.
4. Afterwards the same box says which plugins ran and what they took over. The buttons their keys got are in the **Keys** tab, where you can change them.
5. If the plugin has a menu, hold a finger on the touchpad and press the button the **Keys** tab shows for its key (often Insert, F1 or Home). In the menu, your finger on the touchpad moves the pointer, and pressing the touchpad clicks.

The PC version and the PS5 version should be close to each other. If the game updates, make the map again. With **Save map** you can share it: it holds places only. Maps for others go in [maps](../maps).

## Keep MADHOUSE running

Once started, MADHOUSE runs until the PS5 turns off or restarts. Leaving its page or nexHEN's menu doesn't stop it: if `http://<your PS5's address>:6660` opens, it's running. Pressing it again in nexHEN's payload list stops it.

To start it by itself, open **Settings** in MADHOUSE and switch on **Start with the console**. Switch it on in one autoloader only.

## The menu inside a game

Hold **L3 and R3** for half a second while you play. L1 and R1 change the page. Move with the D-pad, change with left and right, close with Circle.

Other buttons, or no menu at all: open the game in MADHOUSE, then **Picture > Menu in the game**.

- Picture and frame rate change right away.
- Mods change when you close the game.

It needs nexHEN and a PS5 game. It comes along when a picture setting or script mod is on. To always have it, open the game in MADHOUSE, then **Picture > Menu in the game > Show the menu > Always on**, and start the game again.

You can also keep MADHOUSE open on your phone or PC while the game runs. The same changes work there.

## More than one ReShade preset

Add them all. Then pick one under **Picture > Preset**, or on the ReShade page of the menu in the game. The others switch off by themselves.

## Call of Duty

PS4 versions of Black Ops III (1.33), Ghosts (1.21), Advanced Warfare (1.24) and Modern Warfare Remastered (1.15). You need nexHEN or GoldHEN.

1. Open the game in MADHOUSE and add the mod or map.
2. Start the game. [CoD-x](https://github.com/ItsJokerZz/CoD-x) starts with it, and its version shows at the top left.
3. Black Ops III: maps are in the map list, mods under **MODS**. Scripts run in every match.

If you have `BO3-Customs.sprx`, turn it off in the plugin list first. CoD-x takes its place and can read its maps.

**Black Ops III maps and mods made for PC** also need files from your own PC copy of the game. CoD-x lists them under [Zone files](https://github.com/ItsJokerZz/CoD-x/blob/main/docs/T7.md#zone-files). Put them in one zip and add it in MADHOUSE like a mod. This is needed once. MADHOUSE doesn't include or download game files.

On PS5, turn on **Extra Memory for PS4 Games** in nexHEN for Black Ops III. Stay away from official servers with mods.

## PS2 games

1. Put your `.iso` in `/data/PCSX2/games`, or on a USB or extended drive.
2. In MADHOUSE, press **Settings > Find games again**.
3. Open the game and add the mod.
4. In PS5SX2, start the image with "(MADHOUSE)" in its name.

Cheats (`.pnach`) and texture packs go to PS5SX2's own folders. Switch on cheats or texture replacement in PS5SX2 to see them. The second image needs as much free space as the game.

## Installed games MADHOUSE can't see into

Installed games can only be read while they're open. Open the game in MADHOUSE and press **Read it now**. It opens the game, reads it and closes it again, in about a minute.

## Split screen

An experiment, for games built on Unreal Engine.

1. Save your game. Connect a second controller and sign in a second user on it.
2. Open the game in MADHOUSE, go to **Picture > Split screen** and choose side by side or one above the other.
3. Start the game and load a save. Player 2 joins once you're playing.

The tab says what happened last time if player 2 didn't join.

## Use a PS4 controller in PS5 games

1. In the PS5's **Settings**, under **System**, **Power Saving**, set controllers to never turn off. Leave your DualSense on.
2. In MADHOUSE, open **Settings**, then **PS4 controllers**, and press **Start**.
3. Press **Add a controller**. On the DualShock 4, hold **Share** and the **PS** button until its light flashes quickly.
4. When the PS5 asks who is using it, choose **Quick Play** or **Guest**, or yourself to play your own saves.

Pair it again after each start. Stop PoorDS4 or AnyPad first, since only one can use the Bluetooth. If your DualSense stays blinking blue, restart the PS5.
