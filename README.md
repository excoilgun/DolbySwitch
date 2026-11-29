# DolbySwitch

Switch **Dolby Access** sound profiles (Game, Movie, Music, Voice, Custom 1-3) from the Windows
notification area, with a hotkey, or **automatically** (Game while you play, Music the rest of the
time), without opening Dolby Access.

- **One click**: click the tray icon and pick a profile.
- **Hotkeys**: `Ctrl+Alt+1` to `Ctrl+Alt+7` for the profiles, `Ctrl+Alt+0` toggles Auto mode.
- **Auto mode**: Game as soon as a game is in front, back to Music when you stop playing.
  Movie, Voice and the Custom profiles stay manual.
- **Instant**: the switch takes about 50 ms and Dolby Access stays closed.
- **Stays in sync with Dolby Access**: open Dolby Access afterwards and it shows the profile
  DolbySwitch picked. If Dolby Access is already open, it changes in front of you.
- **Light**: one native C++ executable (~350 KB, no runtime to install), about 4-5 MB of private memory.

> Unofficial tool. Not affiliated with, endorsed by or supported by Dolby Laboratories.
> Dolby, Dolby Atmos and Dolby Access are trademarks of Dolby Laboratories.

## Requirements

- Windows 11 22H2 or later (uses the Windows 11 audio effects settings API).
- [Dolby Access](https://apps.microsoft.com/detail/9n0866fs04w8) with **Dolby Atmos for Headphones**
  (or built-in speakers) set up and enabled on your audio output.

## Install

1. Download `DolbySwitch.exe` from the [Releases](../../releases) page (or [build it](#build)).
2. Run it. On the first launch DolbySwitch asks to **calibrate**: Dolby Access opens for about
   25 seconds and goes through each profile by itself. Don't touch it until it closes.
3. Done. The icon sits in the notification area (look under the `^` arrow, and drag it onto the
   taskbar to keep it visible). Tick **Start with Windows** in its menu if you want.

The icon shows the active profile: purple controller = Game, red = Movie, teal = Music,
blue microphone = Voice, orange 1/2/3 = Custom. A small **A** badge means Auto mode is on.

## Auto mode

Auto mode only uses two profiles: **Game** while a game is in front, **Music** the rest of the time.
Movie, Voice and the Custom profiles are only picked by hand.

The app in front counts as a game when it is in Xbox Game Bar's list of detected games, installed
in a game library folder (Steam, Epic, Riot, Xbox, GOG, Ubisoft, EA, Battle.net, Rockstar...), in
your `Games=` list, or a fullscreen app that is not a browser, player or known tool. A game you
left less than a minute ago and that is still running keeps Game, so a quick Alt+Tab to Discord
does not change your sound.

DolbySwitch checks every 2 seconds and switches once the situation has lasted 4 seconds. Picking a
profile by hand turns Auto mode off; turn it back on from the menu or with `Ctrl+Alt+0`.

To see what Auto mode sees, run from a terminal:

```powershell
.\DolbySwitch.exe --detect 15
```

```
[ 1] Jeu          fragpunk.exe             foreground=fragpunk.exe (game) (fullscreen)
[ 2] Musique                               foreground=discord.exe
```

## Settings

`%LOCALAPPDATA%\DolbySwitch\config.ini` (created on first launch). Restart DolbySwitch after editing.

```ini
[General]
AutoMode=1
Notifications=1
PollMs=2000          ; how often Auto mode checks
StableMs=4000        ; how long a game (or its absence) must last before switching

[Apps]               ; comma-separated .exe names
Games=mygame.exe              ; always treated as a game
NotGames=someFullscreenTool.exe ; never treated as a game
```

## How it works

Dolby Access does not offer any command line, protocol or API to change the profile, so this
project looked at what the app does when you click a profile:

1. **The sound itself.** Dolby Access (its `CapxComponent.dll`) uses the Windows 11 audio effects
   settings API: `ActivateAudioInterfaceAsync` on each audio output for
   `IAudioSystemEffectsPropertyStore`, with the Dolby audio processing object
   `{45da5c30-2837-4ac4-b1e2-50acc3865974}` as activation parameter. It writes three values in the
   **user** property store and commits them, which notifies the audio engine:
   - `{1b4dab55-b1fb-4d8c-8317-f2d4a96efbb8},2` and `,5`: the processing parameters (binary blobs,
     specific to each output),
   - `{e36464a1-2f4b-440b-a776-8b32b26a7f01},1`: the profile number (1 = Game ... 7 = Custom 3).

   The parameter blobs are produced by Dolby's own code, so DolbySwitch does not try to compute
   them: **calibration** lets Dolby Access apply each profile once and records the three values for
   every output. Switching then means writing the recorded values back through the same API.

2. **What Dolby Access shows.** When it starts, Dolby Access restores the profile saved in its
   settings hive (`%LOCALAPPDATA%\Packages\DolbyLaboratories.DolbyAccess_*\Settings\settings.dat`,
   value `LocalState\Common\DapProfile`, a JSON copy of that profile's entry in
   `LocalState\UserSettingsService\_profileParameters`). DolbySwitch updates it with
   `RegLoadAppKey`, so the app opens on the right profile. If Dolby Access is already open,
   DolbySwitch also selects the profile in its window through UI Automation.

Nothing is patched or injected, and no administrator rights are needed.

### Limitations

- **New audio output** (a headset you had never plugged in during calibration): the first switch
  goes through Dolby Access if it is open, and DolbySwitch offers to recalibrate. Recalibrate too
  after you change the equalizer of a Custom profile in Dolby Access.
- If a Dolby Access update changes how profiles are stored, recalibrating is the first thing to try;
  please open an issue if it doesn't help.
- Auto detection is heuristic. Use `--detect` and the `[Apps]` lists to tune it.

## Build

Visual Studio 2022 (Build Tools are enough) with the **Desktop development with C++** workload.

```powershell
.\build.ps1                 # Release build -> build\Release\DolbySwitch.exe
.\build.ps1 -Config Debug
```

If the repository sits in a very deep folder, add `-BuildDir C:\temp\dsbuild` to stay under the
Windows path length limit.

Project layout:

| File | Role |
|---|---|
| `src/dolby_store.*` | Audio effects property store access, calibration file |
| `src/dolby_app.*` | Dolby Access settings hive, UI Automation, calibration run |
| `src/auto_detect.*` | Auto mode: game detection |
| `src/main.cpp` | Tray icon, menu, hotkeys, worker and detection threads |
| `src/tray_icon.*` | Draws the tray icon for each profile |
| `src/config.*`, `src/strings.h` | `config.ini`, English/French text |

## License

[MIT](LICENSE)
