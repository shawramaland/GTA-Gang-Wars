# GTA Gang Wars

Gang wars and living gangs for GTA III and Vice City. Version 0.31.

**[Download v0.31 for both games (ZIP)](https://github.com/shawramaland/GTA-Gang-Wars/releases/download/v0.31/GTA-Gang-Wars-v0.31.zip)** · [Install](#install) · [Controls](#keys) · [Troubleshooting](#troubleshooting)

![Vice City: two gangs fighting in the street](Pictures/street-war.gif)

![Crews at work in Vice City and GTA III](Pictures/crews-at-work.gif)

*Recorded in the games.*

- Wars build up before the first shot. Both crews bring more men, call for backup and use cover, and a losing crew can break and run.
- Gangs live on the streets: corners, walking crews, patrol cars, card games, and crews at work in their own places.
- Turf can change hands, and you can take soldiers with you.
- GTA III has respect, like in GTA 2. It follows the story and never changes it.
- Vice City: the crew at the Vercetti mansion guards, patrols, plays cards and eats pizza.

<a name="recommended-setup-for-clean-installations"></a>

## Install

You need **Vice City or GTA III (classic English Windows PC 1.0)** and **one 32-bit ASI loader** per game. Gang fights work with the original characters in both games.

### Set up the game

1. Close the game and back up any files you plan to replace. Right-click the game shortcut and choose **Open file location**. Look for `gta-vc.exe` (Vice City) or `gta3.exe` (GTA III).
2. If ASI mods already work, keep your loader. Otherwise, download [Ultimate ASI Loader for Win32 (x86)](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/Win32-latest/dinput8-Win32.zip), even on 64-bit Windows. Extract `dinput8.dll` beside the game executable. If that file already exists, check the [loader guide](https://github.com/ThirteenAG/Ultimate-ASI-Loader) before replacing it.

### Copy the mod files

1. [Download the mod ZIP](https://github.com/shawramaland/GTA-Gang-Wars/releases/download/v0.31/GTA-Gang-Wars-v0.31.zip) and choose **Extract All** in Windows.
2. Find `Install` inside the extracted files. Open the folder for your game.
3. Copy **everything inside that game folder** beside the executable. Leave the outer `Install` folder outside the game. If you own both games, repeat with the other folder.

| Open in the ZIP | Files to copy | Put beside |
| --- | --- | --- |
| [Install/Vice City](Install/Vice%20City) | `ViceCityWarZones.asi`, `ViceCityWarZones.ini` | `gta-vc.exe` |
| [Install/GTA III](Install/GTA%20III) | `GTAIIIWarZones.asi`, `GTAIIIWarZones.ini` | `gta3.exe` |

For example, in Vice City the same folder should contain `gta-vc.exe`, your loader, `ViceCityWarZones.asi` and `ViceCityWarZones.ini`. Install only one copy of each plugin.

### Check that it works

Go outside in free roam, away from a mission, and press **K** on an open street. Walk a little and look away to give both crews room to arrive. K requests a fight. A blocked or crowded area can delay it.

## Troubleshooting

- **Nothing happens.** Look for `ViceCityWarZones.log` or `GTAIIIWarZones.log` beside the ASI after launching. If the log is missing, check the loader, folder location, write access and logging settings. Enable file name extensions in Explorer to spot duplicate extensions.
- **Unsupported executable.** Check that the game is the original English PC 1.0 build.
- **No fight after pressing K.** Leave interiors, missions and cutscenes. Check `Enabled=1` and try another clear street. **L** toggles the mod for the current session.
- **GTA III crews only stand and talk.** Sitting, drinking and smoking require skinned characters. Gang fights work with the original characters.
- **No guards at a business.** By default, Vice City checks ownership. Approach an owned property and give the crew space to appear out of view.
- **The game closes on launch.** Move just this mod’s ASI outside the game folder, check for duplicate copies, and try the game with only the loader and one mod at a time.

**Updating or removing the mod** — Close the game. Keep backups outside its directory. Preserve your INI when updating. To uninstall, remove only the files you added for this mod and restore your backups. Leave shared dependencies in place for other mods.

[Plain text installation guide](START-HERE.txt)

## Keys

**K** requests a war, **M** asks for one with a drive-by, **L** switches the mod on and off, **G** is for your soldiers. All of them can be changed in the INI.

More: [older installation notes through v0.29](Documentation/INSTALL.txt), [all changes and technical notes](Documentation/README.md).

## Works together with

- [GTA Gore and Ragdolls](https://github.com/shawramaland/GTA-Gore-Ragdolls) adds physical ragdolls, stumbling, wounds and blood.
- [GTA Emotes](https://github.com/shawramaland/GTA-Emotes) adds a dance wheel and party mode.

Each mod also works alone.

## Credits

[MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu (BSD), [licence](Documentation/MinHook-LICENSE.txt).

## Licence

The mod is under the [MIT licence](LICENSE). MinHook keeps its own licence, see [MinHook-LICENSE.txt](Documentation/MinHook-LICENSE.txt).

This is a fan mod and has nothing to do with Rockstar Games.
