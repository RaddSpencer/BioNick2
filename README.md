# Bio Nick 2

<p align="center"><img src="docs/images/bionick2-logo.png" alt="Bio Nick 2" width="520"></p>

<p align="center"><a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a></p>

Bio Nick 2 is a native Windows port of *Bionic Commando Rearmed 2* (XBLA, "World" release). The game's Xbox 360 code is statically recompiled to x64 Windows code. It runs on a Direct3D 11 renderer with the original game's assets, which you supply yourself.

## Requirements

- Windows 10 or 11, 64-bit, with a Direct3D 11 capable GPU. No Visual C++ redistributable is needed.
- Your own copy of the game file: the XBLA "World" release of Bionic Commando Rearmed 2. It is usually named `52F33688A9A36ABD078C31F43611F166352655B958`, has no extension, and is about 1.41 GB. Its checksums are:

  | Hash | Value |
  |---|---|
  | SHA-256 | `22fdb63f0fef1aa948d15db130868113f59c43bd9fc35515fe74d65613b44fbe` |
  | SHA-1 | `162c25adea84fdc8534808ee0e2560bb0f7f2bcd` |
  | MD5 | `24a9cfc28ff5546e202aa07e40fd3923` |
  | CRC32 | `37bf87ce` |
  | Size | 1,518,120,960 bytes |

- A controller is optional; keyboard and mouse are supported. Xbox-style (XInput) controllers work, and through DirectInput so do most others: PlayStation and Switch controllers, arcade sticks, and USB adapters for older pads. Each controller becomes the next player as it connects.

## What's new in 1.2.2

- **Laptops with two graphics chips:** the game asks for the fast graphics card.
- **16:10 and ultrawide screens:** *Auto* no longer draws more pixels than the picture needs.

## What's new in 1.2.1

- **Displays with Windows scaling:** full screen uses all of your display's pixels, so the picture is sharp on scaled 4K screens.

## What's new in 1.2

- **Achievements** through RecompLauncher: the Xbox 360 game's own 12.
- **RecompLauncher:** installs the game and sets it up from your own copy of the game file, with your settings on the game's page.

Everything is listed in [RELEASE_NOTES.md](RELEASE_NOTES.md).

## What's new in 1.1

- **Language:** play in English, French, German, Spanish or Italian (Help & Options > Language). *Auto* follows your Windows display language.
- **Co-op:** Cooperative Game is back on the level start screen, and the level records show co-op completion.
- **A controller for each player:** the first controller is player 1, the next player 2, with rumble on each player's own Xbox-style controller.
- **More controllers:** non-Xbox controllers and adapters work through DirectInput. No extra files are needed.

## First run

Run `bcr2.exe`. If the game has not been unpacked yet, you will be asked to browse for the file above. It is checked against the SHA-256, unpacked into a `game` folder beside the exe (about 1.5 GB), and you are then offered to start the game. The first start compiles the game's shaders, which takes a short while. Later runs go straight to the game, and the original file is no longer needed.

### Windows or antivirus warnings

`bcr2.exe` isn't digitally signed, so Windows may say "Windows protected your PC" the first time: choose *More info*, then *Run anyway*. Some antivirus programs hold or flag new unsigned programs too. Download Bio Nick 2 only from [its releases page](https://github.com/RaddSpencer/BioNick2/releases) or through RecompLauncher. `SHA256SUMS.txt` in the zip lists the checksum of every file, and the release notes give the zip's own. If your antivirus still flags it, please report it to them as a false positive.

### Files created next to `bcr2.exe`

| Path | Contents |
|---|---|
| `game\` | The unpacked game (`basefile.bin`, `extracted_out\`) |
| `saves\` | Your save data |
| `bcr2.ini` | Settings, written by the in-game menus |
| `shadercache\` | Compiled shaders |
| `screenshots\` | F12 screenshots (PNG) |
| `achievements\` | The achievements you've earned |
| `_debug_logs\`, `_debug_capture\` | Only with `--log` |

Keep `assets\` and `shader_manifest.txt` beside the exe.

### Playing through RecompLauncher

[RecompLauncher](https://recomplauncher.com) can install Bio Nick 2 and set it up for you: pick your copy of the game file, and it is checked and unpacked for you (with the `--prepare` step below), and your settings show on the game's page. When the launcher starts the game, everything it writes goes in the launcher's `recompdata` folder inside the game's folder instead of beside the exe: `game\`, `saves\`, `bcr2.ini`, `screenshots\`, the logs, and the compiled shaders (in `cache\shadercache\`). Saves from a copy you already play outside the launcher aren't moved there: to keep playing them in the launcher, copy your `saves` folder (and `bcr2.ini`) into `recompdata` once.

From the launcher's big-picture mode the game always starts full screen. If the game crashes, a report is saved in `_debug_logs\`, which the launcher can open.

### Achievements

Started from RecompLauncher, Bio Nick 2 has the Xbox 360 game's own 12 achievements: the launcher shows each one as you earn it. They count as Casual instead of Ranked once God Mode has been on, until you restart the game, and when they come from what a loaded save already holds.

What you've earned is also kept in `achievements\584109DE.toml`. Without the launcher the game keeps that file too, but shows nothing when you earn one. Earlier versions didn't record achievements, so ones you earned in them have to be earned again.

## Keys

| Key | Action |
|---|---|
| F12 | Save a screenshot to `screenshots\` |
| F11 or Alt+Enter | Toggle windowed and borderless fullscreen |
| F9 | Only with `--log`: save the last 3 seconds of frames and draw lists to `_debug_capture\f9_<frame>\` |

Keyboard defaults for the actions: Jump `Right Shift`, Extend Arm `Space`, Fire `Numpad 0`, Upgrade `E`, Next/Previous weapon `Page Down` / `Page Up`, Cycle Active upgrade `Delete`, Biovision `Numpad 1`, Cycle Passive upgrade `End`. In menus: arrow keys or W/A/S/D, Enter to confirm, Esc or Backspace to go back. All of these can be rebound under Help & Options > Controls.

## In-game options (Help & Options > Settings)

Graphics Settings (display mode, internal resolution, render resolution, vsync, texture filtering, antialiasing, FPS display, gamma), Controls (press-to-assign pad buttons and keys), button labels (Xbox, PlayStation or Switch), Disable Jump, God Mode, Skip Splash Screens, Swap Confirm & Cancel, and a Music Test. Changes to internal or render resolution need a restart, which the game offers to do. Leaderboards aren't available in this port, and achievements show in RecompLauncher (see *Achievements*), so the menu entries for both are hidden.

**Language** is in Help & Options itself, between Settings and Credits, in the main menu only: *Auto (Windows)*, English, French, German, Spanish or Italian. *Auto* uses your Windows display language if the game has it, and English otherwise. A change needs a restart, which the game offers when you go back to the main menu.

## Controllers

- **Xbox-style (XInput) controllers** work as on the console, with rumble.
- **Other controllers** (PlayStation, Switch, arcade sticks, USB adapters) work through DirectInput, without rumble. Their buttons are read by position: bottom face button A, right B, left X, top Y, then the shoulders, triggers, Back/Start and stick clicks. The d-pad (hat) and both sticks work too. If a controller numbers its buttons differently, rebind the actions under Help & Options > Controls.
- **Players:** Xbox-style controllers come first, then the others in the order they were connected. The first is player 1 and the second player 2 (for co-op). A controller keeps its player until it is unplugged.
- **One controller showing as two:** tools that make a virtual Xbox controller from a PlayStation controller (Steam Input, DS4Windows) leave the real controller visible too. Hide it (for example with HidHide) or turn the tool off.

## Command line

```
bcr2.exe [--log]
bcr2.exe --extract <package file> <output folder>
bcr2.exe --prepare [--game=<package file>]
bcr2.exe [--log] <basefile.bin> <game content folder>
```

| Option | Meaning |
|---|---|
| *(no arguments)* | Normal start. Uses the `game` folder next to the exe, running the first-run setup if it is missing. |
| `--log` | Turn on logging. The log is written to `_debug_logs\bcr2_<date>_<time>.log` beside the exe. Also enables shader recording into `shader_manifest.txt` and the F9 capture. Off by default; without it nothing is logged. May be placed anywhere on the command line. |
| `--extract <package> <outdir>` | Unpack the game from the package without starting it. Writes `<outdir>\basefile.bin` and `<outdir>\extracted_out\`. Exit code 0 on success, 1 on failure, 2 for bad usage, 3 if the unpacked program image is not the one this build was made for. |
| `--prepare [--game=<package>]` | RecompLauncher's setup step, with no window: checks the package and unpacks it into the `game` folder, printing `progress <0..1> <text>` lines, or `wrong-input game <reason>` for a file that isn't the right one. Prints `progress 1 Already built` and exits with 0 when the game is already unpacked, so it doesn't need the package again. Exit code 0 on success. |
| `<basefile.bin> <content folder>` | Advanced: start with files in other locations, such as an unpacked game kept elsewhere. |
| `RECOMPLAUNCHER_DATA` | Environment variable set by RecompLauncher: where the game writes everything (see *Playing through RecompLauncher*). Without it, nothing changes. |

Started by RecompLauncher, the game exits with code 3 after a crash and 4 when its files aren't set up, with no message boxes.

### `bcr2.ini`

Normally edited through the in-game menus; you can also edit it by hand while the game is closed.

| Key | Values (default first) |
|---|---|
| `display` | `window`, `borderless` (an old `fullscreen` value is treated as `borderless`) |
| `scale` | `auto`, `1`, `2`, `3`, `4` |
| `outres` | `auto`, `720`, `1080`, `1440`, `2160` |
| `vsync` | `on`, `off` |
| `filter` | `default`, `bilinear`, `trilinear`, `aniso2`, `aniso4`, `aniso8`, `aniso16` |
| `aa` | `off`, `fxaa`, `fxaahigh` |
| `fps` | `off`, `on` |
| `gamma` | `100` (50 to 150, percent) |
| `buttons` | `xbox`, `playstation`, `switch` |
| `nojump`, `god`, `skipsplash`, `swapconfirm` | `off`, `on` |
| `language` | `auto`, `english`, `french`, `german`, `spanish`, `italian` |
| `b_<action>` | The pad input for an action: `a b x y lb rb lt rt l3 r3` |
| `k_<action>` | The key or mouse button for an action, such as `key_space` or `mouse_left` |

Actions are `jump`, `arm`, `fire`, `upgrade`, `next`, `prev`, `cycleact`, `biovision` and `cyclepas`.

## Known issues

- On the Robot Factory level, boxes on the background conveyor belt sometimes pop in or out. The cause is not found yet.
- Two-player co-op has had little testing so far. Please report anything that goes wrong when the second player joins or plays.

## Third-party software

[Recomp Achievements](https://github.com/elripalda/RecompAchievements) (Recomp Achievements License 1.0) by Ripalda: the connection to RecompLauncher for achievements, with [rcheevos](https://github.com/RetroAchievements/rcheevos) and [cJSON](https://github.com/DaveGamble/cJSON) (both MIT). The licenses are in `licenses\`.

## AI Disclosure

AI coding tools were used in developing and debugging this port. My focus has been on matching the original game as closely as possible while comparing builds with hardware and emulated references, identifying discrepancies, testing gameplay and prioritizing fixes.

The project uses the original game assets from the player's own Xbox 360 copy. No original game files are included, and the game’s code is not distributed in its original form.
