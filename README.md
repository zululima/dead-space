# dead-space-2008-fixes

[DeadSpace2008Fixes](https://github.com/seamusduncmcgrath/DeadSpace2008Fixes) 1.8.1, Seamus
McGrath's mod for Dead Space (2008), with three settings added for playing on a controller at the
console's 30 frames per second (FPS). The rest is the mod's own, as
[its README](https://github.com/seamusduncmcgrath/DeadSpace2008Fixes/blob/1.8.1/README.md) says.

| Setting in `DeadSpaceFixes.ini` | Default | What it does |
|---|---|---|
| `ConsoleFrameRate` | `0` | Caps at 30 FPS: the screen's refresh rate divided by a whole number, or 120 Hz while the game runs on a 144 Hz screen |
| `FixStickDeadzone`, `StickDeadzone` | `0`, `0.08` | At `1`, removes the XInput dead zone the game stacks on its own, leaving a small one. `0` keeps both, as on the Xbox 360 |
| `LookDeadzone` | `0.20` | The game's own right stick dead zone, 0.20 as it ships |

Install the [test release](https://github.com/zululima/dead-space-2008-fixes/releases) as
[Docs/installing.md](Docs/installing.md) says. [Docs/changes.md](Docs/changes.md) says how each
setting works and what has been tested. `build-mingw.sh` builds the DLL on Linux.

Code: AGPL-3.0-or-later ([LICENSE](LICENSE)) on top of the mod's MIT ([LICENSE-MIT](LICENSE-MIT)).
This README and the docs added here: CC BY-SA 4.0 ([LICENSE-PROSE](LICENSE-PROSE)), apart from the
screenshots of EA's game in `Assets/Images`.
