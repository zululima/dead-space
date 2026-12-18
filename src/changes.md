# What this mod changes

Six settings on top of DeadSpace2008Fixes 1.8.1. Four were tested on Linux under Proton, the first
three with a DualSense on 2026-12-15 and 2026-12-16, while `ConsoleStickRange` and
`ForceAnisotropicFiltering` have only been seen to apply at a start of the game there, not played.
Nothing has been tested on Windows yet. The addresses below are in the Steam build of
`Dead Space.exe`.

## `ConsoleFrameRate`: 30 FPS

- The Xbox 360 version runs at 30 FPS [1]. The game scales each frame's stick turn by the frame
  time, capped at one 60 Hz frame (the comment in the mod's `MouseLook.cpp`), so above 30 FPS a
  held stick turns faster. PCGamingWiki also says controller sensitivity is higher above 30 FPS
  [2]. The mod's own `SafeFPSCap` is fixed at 60.
- Before the game makes its window, the mod reads the main screen's refresh rate and caps at that
  rate divided by the largest whole number that keeps the cap at or above 30: 30 at 60 and 120 Hz,
  29.97 at 59.94 and 119.88 Hz.
- When no whole fraction lands within 0.5 FPS of 30, such as at 144 Hz, it switches the screen at
  the same size to the mode whose refresh rate is the multiple of 30 closest to 120, and back when
  the game quits, from its hooks on `ExitProcess` and `TerminateProcess`. The switch leaves the
  rate saved in Windows' settings alone [3]. If the switch fails, it caps at the fraction alone,
  such as 36 at 144 Hz.
- In exclusive fullscreen the game sets its own refresh rate, so the mod checks the rate once a
  second and caps at its fraction, with no switch.
- The wait between frames runs with Windows' timer at 1 ms (`timeBeginPeriod(1)`), since its
  default 15.6 ms step is about half a frame at 30 FPS.
- Tested off screen in a headless gamescope: at 60 Hz, no switch and 30.000 FPS over 449 frames,
  frame times 29.9 to 36.9 ms; at 144 Hz, a switch to 60 Hz, the only multiple of 30 Wine offered
  there, and 30.000 FPS over 450 frames. In a 7.7-minute play on a 120 Hz screen, with DXVK's own
  cap at 30 beside it: 29.98 FPS on average, 2 frames over 40 ms. A headless screen is no real
  display, so the switch to 120 Hz and the switch back at quit have not run yet.

## `FixStickDeadzone` and `StickDeadzone`

- The game's XInput poll (0x8f6b90) puts XInput's suggested dead zones on the sticks, 7849 of 32767
  left (24%) and 8689 right (26.5%), with a squared curve. The engine then applies its own 20%
  round dead zone with a straight rescale (0x6d6720) to the sticks used for moving and aiming.
  Stacked, aiming needs about 54% of the right stick's travel before the view moves, calculated
  from those constants.
- The Xbox 360 build has the same two layers, read from the disc's `default.xex`: 7849 and 8689 with
  the same curve in its controller poll (0x826b07e8), then the engine's 20% (0x824b6140). Its turn
  rates and speed ramp are the PC's too (0x822c7570). So `FixStickDeadzone=0`, the default
  since 1.8.1-test.2, is how the game shipped on the Xbox 360, and the fix goes past the original.
  The PlayStation 3 build was not read.
- `FixStickDeadzone=1` skips the XInput layer's dead zone and curve and applies a small round dead
  zone with a straight rescale in its place, `StickDeadzone=0.08`, so a resting stick does not
  drift the asteroid cannon in chapter 4, which asks the engine for a 1% or smaller dead zone. The
  engine's 20% stays. Aiming then starts at about 26% of the travel, calculated.
- The mod's own `DeadzoneFix.cpp` is empty in 1.8.1. Its author wrote in November 2026 that a dead
  zone patch would come with the next update [4]; 1.8.1 does not have it.

## `LookDeadzone`

- Sets the engine's own dead zone for the right stick, from 0.0 to 0.5. At 0.20, the game's own
  value, the mod leaves the game's code alone. Any other value points the four right stick calls
  that use the engine's default (0x435e07, 0x43f561, 0x54495c for aiming and 0x552f37) at the
  mod's value. The left stick and the cannon keep theirs.
- Past 0.4 of the stick after the engine's dead zone, the aiming code (0x544990 on) switches from a
  fixed turn rate to a speed ramp (0x5451e0) that builds while the stick is held. With
  `StickDeadzone=0.08`, calculated: at 0.20 the view moves from 26.4% of the travel and the ramp
  takes over from 55.8%; at 0.10 from 17.2% and 50.3%.
- The mod writes the engine's default dead zone and the ramp's speeds and time to
  `DeadSpaceFixes.log` once, the first time it reads them in play.
- The default is 0.20. In a blind comparison of 0.20 and 0.10 in play on 17 December 2026, the
  tester felt no difference between them.

## `ConsoleStickRange`

- Both builds scale each stick axis to a range of -1000 to 1000 after the XInput layer's dead zone
  (PC 0x8f7192 to 0x8f7243), then map it to -1 to 1 for the engine.
- The Xbox 360 build maps it as clamp((axis + 950) / 1900, 0, 1) * 2 - 1 (0x824b4098), read from
  the disc's `default.xex`, so a stick gives full output at 95% of that range. The PC maps it as
  clamp((axis + 1000) / 2000, 0, 1) * 2 - 1 (0x751be0), full output only at 100%. So below full
  output the PC gives 95% of the 360's value: the engine's 20% dead zone ends at 19% of the range
  on the 360 and at 20% on the PC, and a stick that tops out a little short of its range still
  reaches full speed on the 360 but not on the PC.
- `ConsoleStickRange=1` points the two loads of -1000 and 1/2000 (0x751c14 and 0x751c1c) at the
  mod's own -950 and 1/1900, the 360's values, and leaves the game's constants alone, since other
  code reads them too. When the code there is not what the mod expects, it changes nothing and
  writes a warning to the log. `0`, the default, keeps the PC's mapping.
- The function maps the four stick axes alone. The game reads the triggers as buttons, which do not
  pass through it. With `FixStickDeadzone=1` the two settings stack, since that one changes the
  XInput layer before the scaling and this one the mapping after it.
- Read from the code of both programs. Not measured in play.

## `HideContinue`

- PCGamingWiki lists a bug where the difficulty changes by itself when several saves are present and
  one made at the end of a chapter is continued. Its way around it is Load Game in place of Continue
  Game [2]. The bug was not reproduced here.
- The Xbox 360 build's `default.xex` has no `Continue` menu entry, while the PC's main menu has one,
  so it looks like an addition of the PC version.
- The game leaves Continue Game out when there is no save to continue from (0x613715). The mod makes
  that check always take that branch, by one byte. New Game stays the selected entry, as the game
  sets it. `HideContinue=0` leaves the menu as it ships.
- Tested off screen on 2026-12-17 with two saves present: the menu shows Continue Game, New Game,
  Load Game, Options and Exit to Windows at `0`, and the same without Continue Game at `1`. Loading
  a save from that menu has not been tested.

## `ForceAnisotropicFiltering`

- Both builds take a filter for each texture from its data, by the same words: "linear", "point",
  "aniso" or "ignore" (read on the Xbox 360 at 0x825dba30).
- The PC turns them into sampler states in the function at 0x7d0390: "point" gives point filtering
  and a max anisotropy of 1, "aniso" an anisotropic min filter, linear mag and mip filters and a
  max anisotropy of 4 (0x7d03ce), and the rest linear filtering and 1. A texture whose flag bit 0
  is clear gets no mip filter. 0x7c1da0 hands these to `SetSamplerState`.
- The Xbox 360 build does the same at 0x825d94ec to 0x825d9558, read from the disc's
  `default.xex`: "aniso" gives a max anisotropy of 4 and the rest 1, and 0x823e6370 writes that
  level to the texture fetch state when a filter is anisotropic. So both builds filter at 4x, and
  only the textures tagged "aniso". How many textures carry that tag was not counted. Reading the
  360's filter values as point, linear and anisotropic rests on its Direct3D's numbering, which was
  not checked.
- `1`, the default, keeps what 1.8.1 does: its hook on `IDirect3DDevice9::SetSamplerState` turns
  every mag, min and mip filter into anisotropic and sets a max anisotropy of 16 on every sampler.
  Besides 16x in place of 4x, this filters the textures the game marks as point sampled and gives a
  mip filter to those it marks as having none. What that does to the picture was not looked at.
- `0` installs no hook, so the game's own filtering stands, as on the Xbox 360. The log says which
  of the two is on.
- Read from the code of both programs. Not measured in play.

## Sources

1. [https://gamerheadquarters.com/articles/dead-space-xbox-series-x-vs-xbox-360-comparison.html](https://gamerheadquarters.com/articles/dead-space-xbox-series-x-vs-xbox-360-comparison.html)
2. [https://www.pcgamingwiki.com/wiki/Dead_Space](https://www.pcgamingwiki.com/wiki/Dead_Space)
3. [https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-changedisplaysettingsa](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-changedisplaysettingsa)
4. [https://github.com/seamusduncmcgrath/DeadSpace2008Fixes/issues/31](https://github.com/seamusduncmcgrath/DeadSpace2008Fixes/issues/31)
