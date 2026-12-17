# Installing

There is no release. The zip in [test-build](../test-build/install.md) holds these files, and
`build-mingw.sh` builds the DLL on Linux, into `build/`. Nothing else on the PC changes, apart from
the refresh rate switch that `ConsoleFrameRate=1` makes while the game runs.

| File | Goes to | What it is |
|---|---|---|
| `xinput1_3.dll` | The game folder, next to `Dead Space.exe` | The mod. It needs the Universal C Runtime, which Windows 10 and 11 include |
| `DeadSpaceFixes.ini` | The game folder | The mod's settings, below. The mod writes it at the first start |
| `joypad.txt` | `Documents\Electronic Arts\Dead Space\` in the Windows user folder | An empty file: [PCGamingWiki's fix](https://www.pcgamingwiki.com/wiki/Dead_Space) for the chapter 4 asteroid cannon getting stuck |

Values for playing the game close to how it shipped, where they differ from the mod's defaults:

| Key | Value | Mod's default | Why |
|---|---|---|---|
| `ConsoleFrameRate` | `1` | `0` | 30 FPS, as on the Xbox 360 |
| `UseFXAA` | `0` | `1` | Keeps the game's own anti-aliasing |
| `SSAAScale` | `2.0` | `1.0` | Renders at twice the width and height, then scales down. Lower it on a weak graphics card |
| `SkipIntroToMainMenu` | `0` | `1` | Keeps the intro |
| `RemoveTelemetry` | `1` | `0` in the ini the mod writes, though it reads a missing key as `1` | Removes the game's telemetry |

## After the first start

- The main menu shows "DeadSpaceFixes Installed!" in its bottom right corner.
- `BorderlessWindowed=1` adds borderless entries, such as "1920 x 1080 , Borderless", to Resolution
  under Options then Visuals. Pick one with Full Screen set to Off, since `ConsoleFrameRate`
  switches the screen only outside exclusive fullscreen.
- Subtitles and vibration start turned off. Turn both on in the game's options.
- `DeadSpaceFixes.log` in the game folder shows what the mod did, such as "Switched the screen from
  144.000 Hz to 120 Hz while the game runs" and "Capping at 30.000 FPS, one frame per 4 refreshes
  of the screen's 120.000 Hz".

## Removing it

Delete `xinput1_3.dll`, `DeadSpaceFixes.ini` and `DeadSpaceFixes.log` from the game folder, and
`joypad.txt`. The mod puts the screen back to its own refresh rate when the game quits. After a
hard crash the screen can stay at the switched rate until it is set again in Windows' display
settings.
