# Installing dead-space-2008-fixes

What the mod puts where on a Windows PC, what it changes, how to see that it works and how each
part comes out again, for a person or a coding agent such as Claude Code. Nothing on this page has
been run on Windows yet: the settings added here have been tried only on Linux under Proton, as
[changes.md](changes.md) says. Dead Space has to be closed first. A coding agent that installs the
mod on a PC checks it afterwards as [AGENTS.md](AGENTS.md) says.

## The build

There is no release.
[src/test-build/dead-space-2008-fixes.zip](test-build/dead-space-2008-fixes.zip) is the build of
commit 040d157 with the settings below, and downloads from
[https://raw.githubusercontent.com/zululima/dead-space-2008-fixes/main/src/test-build/dead-space-2008-fixes.zip](https://raw.githubusercontent.com/zululima/dead-space-2008-fixes/main/src/test-build/dead-space-2008-fixes.zip).

| File | SHA-256 |
|---|---|
| `dead-space-2008-fixes.zip` | `a3376d208d42c707f2f71f4a551fa407b31dac15c7660175234fda64145d2814` |
| `Dead Space/xinput1_3.dll` in the zip | `d78987bd2c3c7a91feadd866e4ad76d2413674531fcd060fbab5dae80b29518b` |

`src/build-mingw.sh` builds the DLL on Linux, with Docker and llvm-mingw, into
`src/build/xinput1_3.dll`. That build has another SHA-256, since the DLL holds the time it was
built.

## What goes where

The game folder holds `Dead Space.exe`. In Steam, where the game is app 17470, it is
`steamapps\common\Dead Space` in one of the libraries that Steam's `steamapps\libraryfolders.vdf`
lists. The addresses in [changes.md](changes.md) are those of the Steam build.

| In the zip | Goes to | What it is |
|---|---|---|
| `Dead Space/xinput1_3.dll` | The game folder, next to `Dead Space.exe` | The mod. It needs the Universal C Runtime, which Windows 10 and 11 include |
| `Dead Space/DeadSpaceFixes.ini` | The game folder | The mod's settings, below. Without it the mod writes one with its own defaults at the first start |
| `Documents/Electronic Arts/Dead Space/joypad.txt` | `Electronic Arts\Dead Space\` in the Documents folder that PowerShell's `[Environment]::GetFolderPath('MyDocuments')` gives, which can be on OneDrive | An empty file: [PCGamingWiki's fix](https://www.pcgamingwiki.com/wiki/Dead_Space) for the chapter 4 asteroid cannon getting stuck |
| `LICENSE.txt`, `THIRD-PARTY-NOTICES.txt` | Nowhere | The licences of the mod and of the code it holds |

An `xinput1_3.dll` or `DeadSpaceFixes.ini` already in the game folder, such as from another build
of the mod, is kept under the same name plus `.old`. The mod writes `DeadSpaceFixes.log` next to
`Dead Space.exe` at each start.

## What it changes

### The mod's settings

The zip's `DeadSpaceFixes.ini` keeps the mod's defaults, `FixStickDeadzone=0` and `HideContinue=1`
among them, apart from these keys:

| Key | Value | Mod's default | Why |
|---|---|---|---|
| `ConsoleFrameRate` | `1` | `0` | 30 FPS, as on the Xbox 360 |
| `ConsoleStickRange` | `1` | `0` | Full stick output at 95% of the stick's range, as on the Xbox 360 |
| `ForceAnisotropicFiltering` | `0` | `1` | Keeps the game's own texture filtering, 4x anisotropic on the textures it marks, as on the Xbox 360 |
| `ConsoleBrightness` | `1` | `0` | The brightness curve the game asks for, as on the Xbox 360, also in a window, where the mod draws it and puts Brightness back under Options |
| `UseFXAA` | `0` | `1` | Keeps the game's own anti-aliasing |
| `SSAAScale` | `2.0` | `1.0` | Renders at twice the width and height, then scales down. Lower it on a weak graphics card |
| `SkipIntroToMainMenu` | `0` | `1` | Keeps the intro |
| `RemoveTelemetry` | `1` | `0` in the ini the mod writes, though it reads a missing key as `1` | Removes the game's telemetry |

### The game's settings

The game keeps its settings in `%LOCALAPPDATA%\Electronic Arts\Dead Space\settings.txt`, one
`Key = value` line each, with Windows line endings. The install sets these keys there, keeps the
file's other lines, and makes the folder and the file when they are missing:

| Key | Value | What it is |
|---|---|---|
| `Window.Width`, `Window.Height` | The screen's current resolution | The game's resolution |
| `Window.Fullscreen` | `false` | A window in place of exclusive fullscreen, where the game sets its own refresh rate and the mod switches none |
| `Window.Borderless` | `true` | The mod's own key, read with `BorderlessWindowed=1` as in the zip: the window covers the screen with no border. That setting also adds a Borderless entry at the screen's size to Resolution, under Options then Visuals |
| `Window.VSync` | `true` | The game's vertical sync |
| `Audio.Subtitles` | `true` | Subtitles, which start turned off |
| `Control.Shock` | `true` | Vibration, which starts turned off |

### The screen's refresh rate

With `ConsoleFrameRate=1` the mod caps at the main screen's refresh rate divided by a whole number:
30 at 60 and 120 Hz. When no such fraction lands within 0.5 FPS of 30, such as at 144 Hz, it
switches the main screen, at the same size, to the mode whose refresh rate is the multiple of 30
closest to 120 while the game runs, and back when the game quits. The rate saved in Windows'
display settings stays as it was. Nothing else on the PC changes.

## Checking it

The main menu shows "DeadSpaceFixes Installed!" in its bottom right corner, and with
`HideContinue=1` it has no Continue Game, so a save opens with Load Game.

`DeadSpaceFixes.log` in the game folder says what the mod did at the last start. After about a
minute of play with the controller, these lines show that it works:

| Line | When it shows |
|---|---|
| `DeadSpaceFixes release build, built` | At each start, with the date and time of the build |
| `Controller connected:` | When the mod sees the controller, with its name |
| `Capping at` | With `ConsoleFrameRate=1`, such as "Capping at 30.000 FPS, one frame per 4 refreshes of the screen's 120.000 Hz" |
| `Switched the screen from` | Only when the screen's rate has no whole fraction near 30, such as 144 Hz |
| `Put the screen back to its own refresh rate` | When the game quits after such a switch |
| `Removed Continue from the main menu` | With `HideContinue=1` |
| `Sticks reach full output at 95% of their range` | With `ConsoleStickRange=1` |
| `Kept the game's own texture filtering` | With `ForceAnisotropicFiltering=0` |
| `Added Brightness to the Options menus in a window too` | With `ConsoleBrightness=1` |
| `Drawing the game's brightness curve` | With `ConsoleBrightness=1` in a window, such as "Drawing the game's brightness curve, exponent 0.740, over the 1920x1080 window" |

With `FixStickDeadzone=0` no line says `Removed the XInput stick deadzone`. A line marked `[WRN]` or
`[ERR]` says what did not work. Once the game has quit, the screen's refresh rate is back at what it
was before the start. None of these lines has been seen on Windows yet.

## Removing it

- Delete `xinput1_3.dll`, `DeadSpaceFixes.ini` and `DeadSpaceFixes.log` from the game folder, and
  rename any `.old` file there back.
- Delete `joypad.txt` from `Electronic Arts\Dead Space\` in the Documents folder.
- In `settings.txt`, the line `Window.Borderless` is the mod's and can go. The other keys are the
  game's own settings, which its options menu changes.
- The mod puts the screen back to its own refresh rate when the game quits. After a hard crash the
  screen can stay at the switched rate until it is set again in Windows' display settings.
