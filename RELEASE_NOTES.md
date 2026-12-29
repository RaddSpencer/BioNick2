# Bio Nick 2 release notes

## 1.2.2

Better speed on laptops, and on 16:10 and ultrawide screens.

### Fixed

- **Laptops with two graphics chips:** the game now asks for the fast graphics card. Before, it could run on the slower one built into the processor.
- **16:10 and ultrawide screens:** with *Internal Resolution* on Auto, the game no longer draws more pixels than the picture needs. At 2560x1600 it now draws at 1440p instead of 4K.

### Good to know

- The log now lists your graphics cards and which one the game uses. To record one, start `bcr2.exe --log`; it's saved in the `_debug_logs` folder.
- If the game is still slow, set *Internal Resolution* to 720p and restart.
- **Updating:** copy the new files over the old ones. Your unpacked game, saves and `bcr2.ini` stay.

### Download

`BioNick2-v1.2.2-Windows-x64.zip`: unzip anywhere and run `bcr2.exe`, or install it from RecompLauncher.

## 1.2.1

A sharp picture on displays that use Windows scaling, such as most 4K TVs and laptops.

### Fixed

- **Blurry or 720p picture on scaled displays:** full screen now uses all of your display's pixels. Before, Windows gave the game a smaller screen size and stretched the picture. At 300% scaling, a 4K screen was only 720p.
- **Window size:** the default window grows with your Windows scaling, so it isn't tiny on a 4K screen. It also adjusts when you move it to a display with other scaling. A size you pick yourself, such as 1440p, is now in real pixels, so it can look smaller than before on a scaled display.

### Good to know

- If you set *Override high DPI scaling behavior* on `bcr2.exe` to get around this, you no longer need it.
- **Updating:** copy the new files over the old ones. Your unpacked game, saves and `bcr2.ini` stay.
- If the game runs slowly on an older graphics card, set *Internal Resolution* to 720p and restart.

### Download

`BioNick2-v1.2.1-Windows-x64.zip`: unzip anywhere and run `bcr2.exe`, or install it from RecompLauncher.

## 1.2

RecompLauncher support with easy setup, and the game's own achievements.

### New

- **RecompLauncher:** [RecompLauncher](https://recomplauncher.com) can install the game and set it up from your own copy of the game file, with no separate setup window.
  - Your settings show on the game's page.
  - Your saves are backed up.
  - There are buttons for the saves, screenshots and logs folders.
- **Achievements** through RecompLauncher: the Xbox 360 game's own 12. They count as Casual instead of Ranked once God Mode has been on.
- **Where files are kept:** started from RecompLauncher, everything the game writes is in the `recompdata` folder of its install. Started on its own, it uses its own folder, as before.
- **Icon and version details** on `bcr2.exe`, and a list of checksums (`SHA256SUMS.txt`) in the download.

### Good to know

- Earlier versions didn't record achievements, so ones you earned in them have to be earned again.
- **Updating from 1.0 or 1.1:** copy the new files over the old ones. Your unpacked game, saves and `bcr2.ini` stay.
- `bcr2.exe` isn't digitally signed, so Windows or your antivirus may warn about it the first time. See *Windows or antivirus warnings* in the README.

### Known issues

- Two-player co-op has had little testing so far. Please report anything that goes wrong when the second player joins or plays.
- On the Robot Factory level, boxes on the background conveyor belt sometimes pop in or out. The cause is not found yet.

### Download

`BioNick2-v1.2-Windows-x64.zip`: unzip anywhere and run `bcr2.exe`, or install it from RecompLauncher.
