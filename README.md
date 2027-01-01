# Kyūyaku Shin Megami Tensei for the Nintendo 3DS

DISCLAIMER!!! This Project was created with Caulde AI!!!
>*Shin Megami Tensei* and *Shin Megami Tensei II* (Super Famicom) in one native 3DS app, in English. Beat the first game and it leads straight into the second, like *Kyūyaku Megami Tensei* did for the first two.

> **No game is included.** You build the app on your own PC from ROM dumps you made yourself. This is a free fan project, not connected to or approved by ATLUS, SEGA or Nintendo.

> **Build 11.18.** Play tested on a PC, in an emulator and in parts on a New 3DS XL. On the original 3DS, 3DS XL and 2DS this is a test build: it is made to run there, but its speed has not been measured yet. Please send your log.

**On this page:** Features · What you need · Step 1: Build it · Step 2: Put it on your 3DS (.3dsx or .cia) · How to play · If something goes wrong · Credits

## Features

### Two games, one story
- Pick SMT I or SMT II on the title screen. Any ending of SMT I goes on into SMT II's opening and a new game.
- A new animated title screen and opening, with its own text.
- Each game keeps its own look, fonts and menus.
- The games' own code is translated to run natively on the 3DS.

### Picture
- Stereoscopic 3D in both games. It is never needed: everything works on a 2DS.
- Real 3D dungeons: smooth steps and turns through the games' own walls, in place of the flat picture. Can be turned off.
- Increase draw distance: see seven squares ahead instead of four.
- Sharper picture: text, windows and menus laid out for the full 400x240 screen.
- Full screen, 4:3 or the original size.

### Bottom screen
- Your current objective with a hint, and side objectives.
- Recent memories: read again who said what, and where.
- Battle info: what the enemies resist, once you have met them.
- Quick save and quick load, apart from the games' own saves.
- Show speed.

### Demons
- Demon Compendium at the Cathedral of Shadows: see and call back every demon you have had.
- Fusion helper: what your demons can make, and how to make the one you want.
- Fusion names the result before you choose.
- Choose which skills a new demon inherits.
- Demons that only the GBA version of SMT II has, with a Repair Garage for memory chips.
- Demons that only *Shin Megami Tensei if...* has, in both games.

### Comfort
- Hold a button to go faster.
- Auto-battle: repeat everybody's last commands.
- Heal the party with one button, and open the map with another.
- Choose your own buttons. C-stick, ZL and ZR are never needed.
- Difficulty: Easy, Normal, Hard or Custom. Encounters, EXP, money and Magnetite each on their own.
- Features: Original, Enhanced or Custom.
- 3DS Play Coins: trade them for casino coins in SMT II.
- Saves go through a second file, and the previous save is kept.

### Wild Wasteland
- Off at the start. Jokes, hidden places, people and special items that nod to *Persona*, *Devil Summoner*, *Raidou Kuzunoha*, *Soul Hackers*, *Digital Devil Saga*, *Nocturne*, *SMT IV*, *SMT V*, *SMT NINE*, *Strange Journey* and more.

### Repairs
- Long English lines wrap inside their boxes, and cut-off or run-together messages were put right.
- Bugs of the original games that could harm your save or stop the story are fixed. Harmless tricks still work.

## What you need

- A 3DS, 3DS XL, 2DS, New 3DS or New 2DS with **custom firmware (Luma3DS)**. Guide: [3ds.hacks.guide](https://3ds.hacks.guide)
- Sound needs `dspfirm.cdc` from your own console. The homebrew app **DSP1** makes it: start it once.
- A PC with Windows 10 or 11, and [devkitPro](https://devkitpro.org/wiki/Getting_Started) with **3DS Development** ticked, installed in `C:\devkitPro`.
- **Only for the .cia:** [makerom](https://github.com/3DSGuy/Project_CTR/releases) (`makerom-v0.19.0-win_x86_64.zip`) and [bannertool](https://github.com/carstene1ns/3ds-bannertool/releases) (`bannertool-1.2.3-windows.zip`).
- Your own ROM dumps, in exactly these versions. File names do not matter, contents do. Please don't ask for ROMs here.

**SMT I and II alone are enough to play, but not for the full experience.** Without *Shin Megami Tensei if...* and the GBA version of *Shin Megami Tensei II* you miss out on their demons and part of "Wild Wasteland". The main menu reminds you as long as one is missing. Without *Kyūyaku Megami Tensei* the title screen and the HOME Menu banner are plain and silent.

| Game | | Translation | Size | SHA-1 |
|---|---|---|---|---|
| Shin Megami Tensei | **needed** | Aeon Genesis 1.0 + Orden's Bugfix 1.0 | 2097152 | `3581a9a51354ad68662dca6a6856da2963f62562` |
| Shin Megami Tensei II | **needed** | Aeon Genesis 1.0 | 2621440 | `6dc67c659f36bea861f0fbfd251e06c5557ba855` |
| Kyūyaku Megami Tensei | optional: only for the animated opening and title screen | English 1.1 | 2359296 | `4511d09b9e55a148a9aae8b081ff7caca0ae1c4a` |
| Shin Megami Tensei II (GBA) | optional: its demons | Japanese original | 8388608 | `8a4a52eb5538d52762337ca045e5c85e00f19ff0` |
| Shin Megami Tensei if... | optional: its demons, and some of "Wild Wasteland" | Aeon Genesis 1.0 | 2621440 | `069dfb12d312d114a83e6b27c4c7d1f01f3d4e02` |

## Step 1: Build it on your PC

1. Click **Code**, then **Download ZIP**, and unpack it, for example to `C:\smt3ds`.
2. Put your ROMs into the folder `roms`. Unpack them first; their names don't matter.
3. If you want the .cia, put the two zip files of makerom and bannertool into the folder `ciatools`. You don't need to unpack them.
4. Double-click `setup.cmd` and wait a few minutes. It tells you what it found and what is missing.
5. When it says **DONE**, open the folder `sdcard`. It holds the folder `3ds`, and `cias` if you wanted the .cia.

**Do not share `sdcard`, `build`, `generated`, `twinrun.3dsx` or `KyuyakuSMT.cia`.** They hold the games or parts of them. Share this project instead.

## Step 2: Put it on your 3DS

Turn the console off and put its SD card into your PC. Copy the folder **`3ds`** onto the card, whichever way you choose. If there is a `3ds` folder already, let them merge. The card now has `3ds/twinrun/twinrun.3dsx`, with `game1.sfc` and `game2.sfc` beside it.

### 2A: the .3dsx (Homebrew Launcher)

1. Put the card back and turn the console on.
2. Open the **Homebrew Launcher**.
3. Choose **Kyuyaku Shin Megami Tensei** and press A.

### 2B: the .cia (icon on the HOME Menu)

1. Copy the folder `cias` onto the card too. **The folder `3ds` is still needed**, as the app reads your games and saves from there.
2. Put the card back and turn the console on.
3. Open **FBI**. Choose **SD**, then **cias**, then `KyuyakuSMT.cia`.
4. Choose **Install and delete CIA** and confirm with A.
5. Press HOME, open the new present and start the app.

Both use the same saves, so you can change from one to the other.

## How to play

| Button | |
|---|---|
| D-pad | walk, choose |
| A | menu, talk, confirm |
| B | back |
| L | map |
| X | heal the party |
| Y | in battle: repeat the last commands |
| R (hold) | faster |
| Touch screen | Save, Load, Demons, Options, Title |

- **Buttons** and every extra are under **Options** on the bottom screen.
- Save at the games' own terminals. Quick save is an extra, one for each game.
- **Update:** run the setup again and copy the folders again; install the .cia again too, if you use it. Your saves (`game1.sav`, `game2.sav`) stay.
- Once a GBA or *if...* demon has joined you, keep `gba.bin` and `if.bin` on the card.

## If something goes wrong

- **It is silent:** `3ds/dspfirm.cdc` is missing. Run DSP1.
- **"game1.sfc not found":** the folder `3ds` was not copied completely.
- **No .cia:** the setup says why in step 7. Usually makerom or bannertool is not in `ciatools`.
- **Setup stopped:** the line after STOPPED says why. Details are in the `.log` files in `build`. Don't post whole folders, only the log.
- **Windows Defender:** it takes the small program that reads the demons of *Shin Megami Tensei if...* for a trojan ("AgentTesla") and blocks it. The program is built on your PC from the source in `tools/smtif`, reads the ROMs and writes `if.bin`; it has no network code. Look for yourself before you decide anything. You don't need it: the setup goes on, and only those demons and part of "Wild Wasteland" are missing.
- **The app crashed or froze:** wait ten seconds, then switch off. Open an issue with your console model, what you were doing, and the file `3ds/twinrun/twinrun.log` from the SD card.
- **It is slow:** the same file helps most. Play for a few minutes where it is slow, go back to the title, press SELECT to quit, and send the log.

The log holds the console model, system version, speed, memory, settings, places in the game and buttons held. It holds no names and no save contents, and the app never sends anything by itself.

## Known limits

- The Visionary Items of the GBA versions are not part of this release; their switch does nothing.
- Some faults of the original games are left as they were, among them the shop trick of SMT I and the Sort trick of SMT II.

## How it is made

| Folder | |
|---|---|
| `tools/recomp` | finds the program in a ROM and translates it to C; also programs to run and check it on the PC |
| `core` | video, sound and bus of the console, and what the app adds to the games. Valid as C and as C# |
| `runtime/source` | the 3DS app |
| `tools/cia` | makes the .cia, with a banner and icon from your ROMs |
| `tools/demons`, `gba`, `smtif`, `title`, `wild` | make pictures and sounds from your ROMs |

## Credits

- **DXstarman**: idea, direction, design, play testing
- **CLAUDE AI** (Anthropic): programming, tools and testing
- **AEON GENESIS**: the English translations of *Shin Megami Tensei*, *Shin Megami Tensei II* and *Shin Megami Tensei if...*, without which this would not exist in English. Shin Megami Tensei bugfix by **Orden**.
- **ATLUS**: the games. All rights to them are theirs.
- **devkitPro**, libctru, citro2d and citro3d: the tools the app is built with. **makerom** (3DSGuy) and **bannertool** (Steveice10, kept up by carstene1ns) make the .cia.

Aeon Genesis and ATLUS had no part in this project. Their work is not included here.
