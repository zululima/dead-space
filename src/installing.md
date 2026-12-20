# Installing dead-space

What the mod puts where on a Windows PC, what it changes, how to see that it works and how each
part comes out again, for a person or a coding agent such as Claude Code. This page was first run
on Windows 11 (build 26200) on 2026-12-19, with the build of commit c709b66, where the controller
needed what [The controller on Windows](#the-controller-on-windows) says. The settings added here
have been tried on Linux under Proton, as [changes.md](changes.md) says. Dead Space has to be
closed first. A coding agent that installs the
mod on a PC checks it afterwards as [AGENTS.md](AGENTS.md) says.

## The build

There is no release. [src/test-build](test-build) holds the build of commit b2190fe with the
settings below, each file under the folder it goes to. These are the three to install:

| Download | SHA-256 |
|---|---|
| [https://raw.githubusercontent.com/zululima/dead-space/main/src/test-build/Dead%20Space/xinput1_3.dll](https://raw.githubusercontent.com/zululima/dead-space/main/src/test-build/Dead%20Space/xinput1_3.dll) | `2ab74638a759a26878edcbc1980003b86eddc142d77dd5182d4fcba15517395b` |
| [https://raw.githubusercontent.com/zululima/dead-space/main/src/test-build/Dead%20Space/DeadSpaceFixes.ini](https://raw.githubusercontent.com/zululima/dead-space/main/src/test-build/Dead%20Space/DeadSpaceFixes.ini) | `9dbabb59122f284f1fc6839d3736c0577490e2f2b9f4d9fa6726f4ee18f55352` |
| [https://raw.githubusercontent.com/zululima/dead-space/main/src/test-build/Documents/Electronic%20Arts/Dead%20Space/joypad.txt](https://raw.githubusercontent.com/zululima/dead-space/main/src/test-build/Documents/Electronic%20Arts/Dead%20Space/joypad.txt) | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |

`src/build-mingw.sh` builds the DLL on Linux, with Docker and llvm-mingw, into
`src/build/xinput1_3.dll`. That build has another SHA-256, since the DLL holds the time it was
built.

## What goes where

The game folder holds `Dead Space.exe`. In Steam, where the game is app 17470, it is
`steamapps\common\Dead Space` in one of the libraries that Steam's `steamapps\libraryfolders.vdf`
lists. The addresses in [changes.md](changes.md) are those of the Steam build.

| In src/test-build | Goes to | What it is |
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

The build's `DeadSpaceFixes.ini` keeps the mod's defaults, `FixStickDeadzone=0`, `HideContinue=1`
and `SSAAScale=1.0`, no supersampling as on the Xbox 360, among them, apart from these keys:

| Key | Value | Mod's default | Why |
|---|---|---|---|
| `ConsoleFrameRate` | `1` | `0` | 30 FPS, as on the Xbox 360 |
| `ConsoleStickRange` | `1` | `0` | Full stick output at 95% of the stick's range, as on the Xbox 360 |
| `ForceAnisotropicFiltering` | `0` | `1` | Keeps the game's own texture filtering, 4x anisotropic on the textures it marks, as on the Xbox 360 |
| `ConsoleBrightness` | `1` | `0` | The brightness curve the game asks for, as an Xbox 360 showed it on a TV of gamma 2.2 (`ConsoleTVGamma=2.2`, the mod's default), also in a window, where the mod draws it and puts Brightness back under Options |
| `UseFXAA` | `0` | `1` | Keeps the game's own anti-aliasing |
| `SkipIntroToMainMenu` | `0` | `1` | Keeps the intro |
| `RemoveTelemetry` | `1` | `0` in the ini the mod writes, though it reads a missing key as `1` | Removes the game's telemetry |
| `BlackOutOtherScreens` | `1` | `0` | Covers every other screen in black while the game runs, and uncovers them while it is minimized. With one screen it does nothing |

### The game's settings

The game keeps its settings in `%LOCALAPPDATA%\Electronic Arts\Dead Space\settings.txt`, one
`Key = value` line each, with Windows line endings. The install sets these keys there, keeps the
file's other lines, and makes the folder and the file when they are missing:

| Key | Value | What it is |
|---|---|---|
| `Window.Width`, `Window.Height` | `1280`, `720` | The game's resolution, the Xbox 360's, which the screen scales up |
| `Window.Fullscreen` | `true` | Exclusive fullscreen, the only mode that draws at a resolution other than the screen's |
| `Window.Hz` | `120` when Windows lists 1280x720 at 120 Hz for the main screen, otherwise `60` | The refresh rate the game sets in exclusive fullscreen, a multiple of 30 |
| `Window.Borderless` | `false` | The mod's own key, read with `BorderlessWindowed=1` as in the build's settings. That setting also adds a Borderless entry at the screen's size to Resolution, under Options then Visuals, which goes back to a window that covers the screen |
| `Window.VSync` | `true` | The game's vertical sync |
| `Audio.Subtitles` | `true` | Subtitles, which start turned off |
| `Control.Shock` | `true` | Vibration, which starts turned off |

### The screen's refresh rate

With `ConsoleFrameRate=1` the mod caps at the main screen's refresh rate divided by a whole number:
30 at 60 and 120 Hz. When no such fraction lands within 0.5 FPS of 30, such as at 144 Hz, it
switches the main screen, at the same size, to the mode whose refresh rate is the multiple of 30
closest to 120 while the game runs, and back when the game quits. That check runs at the start,
before the game makes its window. In exclusive fullscreen, as installed, the game then sets the
rate from `Window.Hz`, and the mod caps at a fraction of that rate within a second. The rate saved
in Windows' display settings stays as it was. Nothing else on the PC changes.

## The controller on Windows

On Windows 11 on 2026-12-19, with the build of commit c709b66, Steam's overlay took the mod's
XInput functions over, as [changes.md](changes.md#the-xinput-functions-and-steams-overlay) says,
and the game saw no controller. With builds from before the fix there, the DualSense works on
Windows only with `PatchOutDInput8=0` in `DeadSpaceFixes.ini`: the game then reads it through its
own DirectInput, past the mod's XInput code, so the mod's stick filter, `FixStickDeadzone=1`, does
not reach it. The run that worked also had Steam Input off for Dead Space alone, the separate Dead
Space Complete Input Fix mod off and no `joypad.txt`. Whether the empty `joypad.txt` stops the
controller there is untested.

The build in [src/test-build](test-build) has the fix, so its `DeadSpaceFixes.ini` keeps
`PatchOutDInput8=1`. That build has not been run on Windows yet.

## Checking it

The main menu shows "DeadSpaceFixes Installed!" in its bottom right corner, and with
`HideContinue=1` it has no Continue Game, so a save opens with Load Game.

`DeadSpaceFixes.log` in the game folder says what the mod did at the last start. After about a
minute of play with the controller, these lines show that it works:

| Line | When it shows |
|---|---|
| `DeadSpaceFixes release build, built` | At each start, with the date and time of the build |
| `Controller connected:` | When the mod sees the controller, with its name |
| `Pointed the game's import of` | At each start, once each for `XInputGetState`, `XInputSetState` and `XInputGetCapabilities` |
| `Capping at` | With `ConsoleFrameRate=1`, such as "Capping at 30.000 FPS, one frame per 4 refreshes of the screen's 120.000 Hz" |
| `Switched the screen from` | Only when the screen's rate has no whole fraction near 30, such as 144 Hz |
| `Put the screen back to its own refresh rate` | When the game quits after such a switch |
| `Removed Continue from the main menu` | With `HideContinue=1` |
| `Sticks reach full output at 95% of their range` | With `ConsoleStickRange=1` |
| `Kept the game's own texture filtering` | With `ForceAnisotropicFiltering=0` |
| `Added Brightness to the Options menus in a window too` | With `ConsoleBrightness=1` |
| `Exclusive fullscreen, handed the game's brightness curve` | With `ConsoleBrightness=1` in exclusive fullscreen, such as "Exclusive fullscreen, handed the game's brightness curve, exponent 0.740, for a TV of gamma 2.20, to Direct3D for the screen: 0.2, 0.4, 0.6 and 0.8 become 0.235, 0.461, 0.656 and 0.834" |
| `Drawing the game's brightness curve` | With `ConsoleBrightness=1` in a window, such as "Drawing the game's brightness curve, exponent 0.740, for a TV of gamma 2.20, over the 1280x720 window: 0.2, 0.4, 0.6 and 0.8 become 0.235, 0.461, 0.656 and 0.834", or "with no TV gamma" in its place at `ConsoleTVGamma=0` |
| `in black, the game's window is on` | With `BlackOutOtherScreens=1` and more than one screen, such as "Covered 2 other screens in black, the game's window is on \\.\DISPLAY1 and has the focus". With one screen: `Only the game's screen` |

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
