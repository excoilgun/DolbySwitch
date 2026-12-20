<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/title-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="docs/images/title-light.png">
    <img width="55%" alt="DolbySwitch" src="docs/images/title-light.png">
  </picture>
</p>

<p align="center">
  <a href="../../releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/FireWall-code/DolbySwitch?color=7c3aed"></a>
  <img alt="Windows 11" src="https://img.shields.io/badge/Windows-11%2022H2%2B-0078D4">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-00599C">
  <img alt="English and French" src="https://img.shields.io/badge/languages-EN%20%7C%20FR-06b6d4">
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-GPL--3.0-blue"></a>
</p>

<p align="center">
  <strong>English</strong> | <a href="README.fr.md">Français</a>
</p>

---

**Switch your Dolby Access sound profile in one click, without opening Dolby Access.** Pick Game, Movie, Music,
Voice or a custom profile from the notification area or with a keyboard shortcut, or let Auto mode put Game on
while you play and Music the rest of the time.

Tired of opening Dolby Access, going to Settings and clicking a profile every time you go from a game to a movie
or to music? Dolby offers no shortcut for that. DolbySwitch does it for you, in about 50 ms.

<p align="center">
  <a href="../../releases/latest"><img alt="Download for Windows" src="https://img.shields.io/badge/Download_for_Windows-7c3aed?style=for-the-badge"></a>
</p>

<img alt="DolbySwitch's menu next to Dolby Access, which shows the profile DolbySwitch picked" src="docs/images/hero.png">

## Features ✨

- 🖱️ **One click**: click the icon in the notification area and pick a profile
- ⌨️ **Global keyboard shortcuts**: `Ctrl+Alt+1` to `Ctrl+Alt+7` for the profiles, `Ctrl+Alt+0` for Auto mode
- 🎮 **Auto mode**: Game as soon as a game is in front, Music when you stop playing
- ⚡ **Instant**: the sound changes in about 50 ms and Dolby Access stays closed
- 🔄 **Always in sync with Dolby Access**: open it afterwards and it shows the profile you picked; if it is already open, it changes in front of you
- 🎨 **An icon that shows the current profile**, with an **A** badge when Auto mode is on
- 🪶 **Featherweight**: one native C++ executable of about 300 KB, around 5 MB of memory, nothing to install
- 🌍 **English and French**, start with Windows, notifications you can turn off

## A closer look 🖼️

<table>
  <tr>
    <td align="center"><b>Auto mode</b></td>
    <td align="center"><b>Manual choice</b></td>
    <td align="center"><b>Dolby Access follows</b></td>
  </tr>
  <tr>
    <td><img alt="Menu with Auto mode on" src="docs/images/menu-auto.png"></td>
    <td><img alt="Menu after picking Game by hand" src="docs/images/menu-manual.png"></td>
    <td><img alt="Dolby Access showing the profile picked by DolbySwitch" src="docs/images/dolby-sync.png"></td>
  </tr>
</table>

The icon shows the active profile at a glance:

<table>
  <tr>
    <td align="center"><img width="40" alt="Game" src="docs/images/icons/game.png"><br>Game</td>
    <td align="center"><img width="40" alt="Movie" src="docs/images/icons/movie.png"><br>Movie</td>
    <td align="center"><img width="40" alt="Music" src="docs/images/icons/music.png"><br>Music</td>
    <td align="center"><img width="40" alt="Voice" src="docs/images/icons/voice.png"><br>Voice</td>
    <td align="center"><img width="40" alt="Custom 1" src="docs/images/icons/custom1.png"><br>Custom 1-3</td>
    <td align="center"><img width="40" alt="Game, Auto mode" src="docs/images/icons/game-auto.png"><br>Auto mode</td>
  </tr>
</table>

## How to install 📥

1. Install [Dolby Access](https://apps.microsoft.com/detail/9n0866fs04w8) and set up **Dolby Atmos for Headphones**
   (or for built-in speakers) on your audio output.
2. Download `DolbySwitch.exe` from the [latest release](../../releases/latest) and put it anywhere.
3. Run it. The first time, DolbySwitch reads your 7 profiles once: Dolby Access opens for about 25 seconds and
   goes through each profile by itself. Don't touch it until it closes.

There is nothing else to install. The app is not code-signed yet, so Windows SmartScreen may ask you to confirm
the first launch (**More info → Run anyway**).

DolbySwitch then lives in the notification area (look under the `^` arrow and drag the icon onto the taskbar to keep
it in view). Left or right click opens the menu. Tick **Start with Windows** there if you want it every day.

## Good to know 💡

<details>
<summary><b>How Auto mode decides</b></summary>

<br>

Auto mode only uses two profiles: **Game** while a game is in front, **Music** the rest of the time. Movie, Voice and
the Custom profiles are only picked by hand.

The app in front counts as a game when it is in Xbox Game Bar's list of detected games, installed in a game library
folder (Steam, Epic, Riot, Xbox, GOG, Ubisoft, EA, Battle.net, Rockstar...), in your own list, or a fullscreen app that
is not a browser, player or known tool. A game you left less than a minute ago and that is still running keeps Game,
so a quick Alt+Tab to Discord does not change your sound.

DolbySwitch checks every 2 seconds and switches once the situation has lasted 4 seconds. Picking a profile by hand
turns Auto mode off; turn it back on from the menu or with `Ctrl+Alt+0`.

</details>

<details>
<summary><b>Keyboard shortcuts</b></summary>

<br>

| Shortcut | Profile |
|---|---|
| `Ctrl+Alt+1` | Game |
| `Ctrl+Alt+2` | Movie |
| `Ctrl+Alt+3` | Music |
| `Ctrl+Alt+4` | Voice |
| `Ctrl+Alt+5` / `6` / `7` | Custom 1 / 2 / 3 |
| `Ctrl+Alt+0` | Auto mode on / off |

They work in every app. If another app already uses one of them, DolbySwitch tells you when it starts.

</details>

<details>
<summary><b>Settings file</b></summary>

<br>

`%LOCALAPPDATA%\DolbySwitch\config.ini` is created on the first launch. Restart DolbySwitch after editing it.

```ini
[General]
AutoMode=1
Notifications=1
Language=auto        ; auto (Windows language), en or fr
PollMs=2000          ; how often Auto mode checks
StableMs=4000        ; how long a game (or its absence) must last before switching

[Apps]               ; comma-separated .exe names
Games=mygame.exe              ; always treated as a game
NotGames=someFullscreenTool.exe ; never treated as a game
```

</details>

<details>
<summary><b>New headset or changed equalizer</b></summary>

<br>

DolbySwitch replays what Dolby Access wrote for each audio output during the first launch. When you plug in an output
it has never seen, the first switch goes through Dolby Access and DolbySwitch offers to **Recalibrate**. Recalibrate
too after changing the equalizer of a Custom profile in Dolby Access.

</details>

<details>
<summary><b>Command line</b></summary>

<br>

```powershell
.\DolbySwitch.exe --detect 15     # show what Auto mode sees, once per second
```

```text
[ 1] Game         fragpunk.exe             foreground=fragpunk.exe (game) (fullscreen)
[ 2] Music                                 foreground=discord.exe
```

Handy to tune the `[Apps]` lists, or to attach to a bug report.

</details>

<details>
<summary><b>How it works</b></summary>

<br>

Dolby Access has no command line, link or API to change the profile, so this project looked at what it does when you
click one.

1. **The sound.** Dolby Access (its `CapxComponent.dll`) uses the Windows 11 audio effects settings API: it activates
   `IAudioSystemEffectsPropertyStore` on each audio output with the Dolby audio processing object
   `{45da5c30-2837-4ac4-b1e2-50acc3865974}`, writes three values in its **user** store and commits them, which
   notifies the audio engine:
   - `{1b4dab55-b1fb-4d8c-8317-f2d4a96efbb8},2` and `,5`: the processing parameters (binary, specific to each output),
   - `{e36464a1-2f4b-440b-a776-8b32b26a7f01},1`: the profile number (1 = Game ... 7 = Custom 3).

   The parameters come from Dolby's own code, so DolbySwitch does not compute them: the first launch lets Dolby Access
   apply each profile once and records the three values for every output. Switching then means writing them back
   through the same API.
2. **What Dolby Access shows.** At startup Dolby Access restores the profile saved in its settings
   (`settings.dat`, value `LocalState\Common\DapProfile`). DolbySwitch updates it with `RegLoadAppKey`, so the app opens
   on the right profile, and selects the profile in its window through UI Automation when it is already open.

Nothing is patched or injected, and no administrator rights are needed.

</details>

<details>
<summary><b>For developers</b></summary>

<br>

Requires Visual Studio 2022 (Build Tools are enough) with the **Desktop development with C++** workload.

```powershell
.\build.ps1                  # Release build -> build\Release\DolbySwitch.exe
.\build.ps1 -Config Debug
```

| File | Role |
|---|---|
| `src/dolby_store.*` | Audio effects property store, calibration file |
| `src/dolby_app.*` | Dolby Access settings, UI Automation, calibration run |
| `src/auto_detect.*` | Game detection for Auto mode |
| `src/main.cpp` | Notification area icon, menu, shortcuts, background threads |
| `src/tray_icon.*` | Draws the icon of each profile |
| `src/config.*`, `src/strings.h` | `config.ini`, English and French text |

Pushing a `v*` tag builds the executable on GitHub Actions and publishes the release.

</details>

## Frequently asked questions ❓

**Can I change the Dolby Access profile without opening the app?**
Not with Dolby Access alone: you have to open it, go to Settings and click a profile. DolbySwitch adds a notification
area menu, keyboard shortcuts and an Auto mode on top of it, and changes the sound without opening it.

**Does it replace Dolby Access?**
No. Dolby Access and its Dolby Atmos licence are still needed: DolbySwitch only drives the profiles you already have.

**Does it work with Dolby Atmos for built-in speakers or Dolby Audio laptops?**
It works with the Dolby Atmos processing installed by Dolby Access (headphones and built-in speakers). Laptops whose
Dolby comes with the audio driver (Dolby Audio / DAX) use another system and are not supported yet.

**Why Windows 11 only?**
The audio effects settings API it relies on appeared in Windows 11 22H2.

**Will it slow my games down?**
No. It looks at the app in front every 2 seconds, which costs next to nothing, and uses around 5 MB of memory.

**Is it free?**
Yes. This fork is open source under the GPL-3.0 License; the upstream code it is based on remains MIT (see [LICENSE-MIT](LICENSE-MIT)).

## Contributing 🤝

Bug reports, translations and ideas are very welcome: open an [issue](../../issues). If a game is not detected,
the output of `DolbySwitch.exe --detect` helps a lot.

## Disclaimer ⚠️

DolbySwitch is an independent project. It is not affiliated with, endorsed by or sponsored by Dolby Laboratories.
Dolby, Dolby Atmos and Dolby Access are trademarks of Dolby Laboratories. No Dolby code or assets are included.
Use at your own risk.

## License 📜

This fork is released under the [GNU General Public License v3.0](LICENSE). It is based on
[FireWall-code/DolbySwitch](https://github.com/FireWall-code/DolbySwitch), which is MIT licensed; the original
MIT notice is kept in [LICENSE-MIT](LICENSE-MIT).

---

## Changes in this fork

This fork adds a few quality-of-life changes on top of upstream v1.0.0:

- **Left-click on the tray icon** switches between the last two profiles picked by hand (for example Music and Movie),
  including across restarts. Right-click still opens the original menu. Switches made by Auto mode are not counted.
- **Portable settings**: `config.ini` and `calibration.txt` live next to `DolbySwitch.exe` when `config.ini` is
  already there (or can be created); otherwise the app falls back to `%LOCALAPPDATA%\DolbySwitch`. Settings saved by
  older versions are migrated on the first portable start.
- **Minimal disk writes**: `config.ini` is only rewritten for the keys that actually changed.

This fork is released under GPL-3.0 (upstream portions remain MIT, see `LICENSE-MIT`).
The release package of this fork is named `DolbySwitch-vX.Y.Z.zip`.
