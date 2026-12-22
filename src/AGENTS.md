# AGENTS.md

## Building

`src/build-mingw.sh` builds `xinput1_3.dll` on Linux with Docker and llvm-mingw into
`src/build/xinput1_3.dll`, prints its SHA-256 and exits 0. A rebuilt DLL differs from the one in
`src/test-build/Dead Space/xinput1_3.dll` by its build time, so that file changes only with a new
test build, together with the hashes and the commit named in [installing.md](installing.md) and the
commit and source link at the top of `src/test-build/THIRD-PARTY-NOTICES.txt`.

## Installing

`game-blackout` and [game-blackout.md](game-blackout.md) are for Linux and no part of the mod: an
install on Windows leaves them out. On Windows the mod's `BlackOutOtherScreens` covers the other
screens in black, with no lights.

To install the mod on someone's PC, read [installing.md](installing.md) whole: it says what goes
where, what changes, which log lines show that the mod works and how it comes out again. It was
first run on Windows 11 (build 26200) on 2026-12-19, and its section on the controller on Windows
gives the result. With Dead Space closed, fetch the three files it names, check each
one's SHA-256, and put the files and settings in place as it describes. Then:

1. Note the screen's refresh rate, then ask the person at the PC before starting the game, and on
   their yes start it with `steam://rungameid/17470`.
2. Tell them the main menu has no Continue Game, so a save opens with Load Game. Have them play for
   about a minute with the controller. Then ask them to open Options, then Brightness, move the
   slider from one end to the other, say whether the picture changes, which it should with
   `ConsoleBrightness=1`, and put it back. Have them quit and say when the game has closed.
3. Read `DeadSpaceFixes.log` in the game folder for the lines installing.md names and every `[WRN]`
   or `[ERR]` line. Check that the screen's refresh rate is back at what it was.
4. Report the Windows version, the game folder, those lines, and what the person said about the
   frame rate, the 1280x720 picture, aiming with the stick, vibration, subtitles and the brightness
   slider.
