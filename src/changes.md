# What this mod changes

Eight settings on top of DeadSpace2008Fixes 1.8.1. Five were tested on Linux under Proton, the
first three with a DualSense on 2026-12-15 and 2026-12-16 and `ConsoleBrightness` off screen on
2026-12-18, while `ConsoleStickRange` was measured off screen on 2026-12-19 with a scripted stick,
not played, and `ForceAnisotropicFiltering` has only been seen to apply at a start of the game
there. `BlackOutOtherScreens` was tested off screen there on 2026-12-19, on virtual screens.
On Windows, the build of commit c709b66 ran on 2026-12-19, where Steam's overlay kept the
controller from the mod, as [The XInput functions and Steam's
overlay](#the-xinput-functions-and-steams-overlay) says. The addresses below are in the Steam build
of `Dead Space.exe`.

## `ConsoleFrameRate`: 30 FPS

![The same 0.65 seconds of a turn with the right stick held fully right, slowed to 5/12 of the speed: the stock game draws 39 frames at 60 FPS, this build 20 frames at 30 FPS](assets/compare/frame-rate-30fps-in-game.gif)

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
- Measured off screen on 2026-12-19 on a headless 120 Hz screen, with a test build of the mod that
  gives the game the same stick values from a script in place of a controller and reads the
  camera's angle each frame. The stock game, with no part of the mod running and its own vsync on,
  drew 60.00 FPS, half the refresh rate, and this build 30.00. With the right stick held fully
  right for 2 seconds while walking, the view turned 665.9 degrees in the stock game and 348.2 in
  this build, so the stock game at 60 FPS turned 1.91 times as far. At 70% and 80% of the stick's
  travel, against this build with `ConsoleStickRange=0`, it was 1.92 times: 39.1 against 20.4
  degrees and 160.6 against 83.8. The game's frame time was 16 ms at 60 FPS, where a frame turns
  0.959 of the step of a full 60 Hz frame, and 33.3 ms at 30 FPS, where it turns one such step.
  The stock game with vsync off was not run.
- The picture above is from those runs: every frame each drew in the same 0.65 seconds of the full
  tilt hold, 39 and 20, at 5/12 of the speed, so a frame of the stock game stays up for 4
  hundredths of a second and one of this build for 8. Both halves are the game's back buffer
  scaled to 400x225, copied before any brightness curve.

## `FixStickDeadzone` and `StickDeadzone`

- The game's XInput poll (0x8f6b90) puts XInput's suggested dead zones on the sticks, 7849 of 32767
  left (24%) and 8689 right (26.5%), with a curve: the output is the input times (distance minus
  dead zone) / (full travel minus dead zone), which the turning runs of `ConsoleStickRange` fit.
  The engine then applies its own 20% round dead zone with a straight rescale (0x6d6720) to the
  sticks used for moving and aiming.
  Stacked, aiming needs about 54% of the right stick's travel before the view moves, calculated
  from those constants.
- The Xbox 360 build has the same two layers, read from the disc's `default.xex`: 7849 and 8689 with
  the same curve in its controller poll (0x826b07e8), then the engine's 20% (0x824b6140). Its turn
  rates and speed ramp are the PC's too (0x822c7570). So `FixStickDeadzone=0`, the default since
  commit 893edc5, is how the game shipped on the Xbox 360, and the fix goes past the original. The
  PlayStation 3 build was not read.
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

![The right stick held at 80% to the right for 2 seconds while walking: the view turns 161 degrees in the stock game at 60 FPS and 95 degrees in this build at 30 FPS](assets/compare/stick-turn-in-game.gif)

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
- Read from the code of both programs, and measured off screen on 2026-12-19 with the scripted
  stick of the `ConsoleFrameRate` test above: this build at 30 FPS, walking, the right stick held
  to the right for 2 seconds. At 60%, 70% and 80% of the stick's travel the engine got 0.273, 0.414
  and 0.582 at `0`, as in the stock game, and 0.287, 0.436 and 0.613 at `1`, 1/0.95 times as much.
  The view turned 20.4 degrees at 70% and 83.8 at 80% at `0`, and 28.6 and 95.3 at `1`: 40% and
  14% further, since the dead zones take the same amount off either value. At full tilt it turned
  348.2 degrees at both.
- At 60% the view did not turn at either setting, nor in the stock game. The walking camera puts a
  dead zone of 0.2 of its own (the camera's value at +0x128) on what the engine's 20% leaves, so
  the view starts to turn at about 66% of the travel at `0` and 65% at `1`, calculated from the
  values above. Aiming was not measured.
- The picture above is the 80% hold in the stock game and in this build as installed, so it shows
  this setting and `ConsoleFrameRate` together: 160.6 degrees at 60 FPS against 95.3 at 30 FPS.
  Not played with a real controller.

## `HideContinue`

![The main menu of the stock game, with Continue Game above New Game, wiped over to this build's menu without it](assets/compare/hide-continue-main-menu.gif)

- PCGamingWiki lists a bug where the difficulty changes by itself when several saves are present and
  one made at the end of a chapter is continued. Its way around it is Load Game in place of Continue
  Game [2]. The bug was not reproduced here.
- The Xbox 360 build's `default.xex` has no `Continue` menu entry, while the PC's main menu has one,
  so it looks like an addition of the PC version.
- The game leaves Continue Game out when there is no save to continue from (0x613715). The mod makes
  that check always take that branch, by one byte. New Game stays the selected entry, as the game
  sets it. `HideContinue=0` leaves the menu as it ships.
- Tested off screen on 2026-12-17 with two saves present: the menu shows Continue Game, New Game,
  Load Game, Options and Exit to Windows at `0`, and the same without Continue Game at `1`. On
  2026-12-19, also off screen, Load Game at `1` loaded each of the two saves, by keyboard.
- The picture above is from that day: the stock game's main menu, with no mod file in the game
  folder, then this build's as [installing.md](installing.md) sets it up, so it is also darker, by
  the brightness settings below, and drawn at 1280x720.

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

## `ConsoleBrightness` and `ConsoleTVGamma`

![Two dark rooms of chapter 1, each first as the stock game shows it in exclusive fullscreen, then wiped over to this build's darker picture](assets/compare/console-brightness-in-game.gif)

- Both builds turn the brightness slider into a gamma ramp the same way: an exponent of
  0.94 - 0.4 * slider (PC 0x62b100 with 0.94 at 0xc59428 and 0.4 at 0xc8bf94, Xbox 360 0x823c6cb0
  with 0x820d7af4 and 0x8211f1d0), then 256 entries of pow(i / 255, exponent) handed to the device
  (PC 0x7c1140, which calls `IDirect3DDevice9::SetGammaRamp`, Xbox 360 0x825c8148). The slider
  starts at 0.5 on both, an exponent of 0.74, which brightens the midtones. Read from the code of
  both programs.
- On the PC that ramp reaches the screen only in exclusive fullscreen. Microsoft says of Direct3D
  9's gamma ramp that "you can only set gamma when the app is full screen" [5], and DXVK, which
  draws the game under Proton, applies a ramp only when the swap chain is not windowed [6]. The
  game itself leaves Brightness out of its two Options menus unless it runs in exclusive
  fullscreen (0x6118e0 for the main menu and 0x4e1740 for the pause menu, both by the flag at
  0xf445c7). So in a window, the mod's borderless one too, the picture has no curve whatever the
  saved slider value.
- 1.8.1 hooks `SetGammaRamp` and divides the exponent by 0.74, so that exclusive fullscreen at the
  default slider shows a straight ramp as a window does.
- `0`, the default, keeps that: no curve in a window, and the divided one in exclusive fullscreen.
- `1` gives the picture the ramp the game asks for, which `ConsoleTVGamma` below then turns into
  what a TV showed. In exclusive fullscreen the mod passes the ramp to Direct3D with no division
  and draws nothing. In a window, borderless or not, it
  draws the ramp itself: right before each `Present` it copies the back buffer and draws the copy
  back through a pixel shader that looks each colour channel up in a 256 entry texture made from
  the ramp the game last handed to `SetGammaRamp`. That is after everything the game and the mod
  draw, the supersampling downscale and FXAA included. Direct3D gets a straight ramp meanwhile, so
  that a system that does apply a ramp in a window cannot apply the curve twice. `1` also puts
  Brightness back in both Options menus in a window (the two checks above are skipped), where its
  slider then changes the picture as it moves.
- Measured off screen on 2026-12-18 under Proton, before `ConsoleTVGamma` existed, so as
  `ConsoleTVGamma=0` gives it now, on pictures of the main menu on a 1280x720 screen, by fitting
  an exponent between a picture at `1` and one at `0`. In the borderless window
  with `SSAAScale=2.0`, a saved slider value of 0.0, 0.5 and 1.0 gave 0.94, 0.74 and 0.54 on the
  mod's own label in the corner, which stands still, and 0.93, 0.73 and 0.53 on the menu's panel,
  which is animated and differs by a level or two between two starts at `0` as well. In each of
  the three pictures every pixel holds a level that the 8 bit table for that exponent can give.
  `SSAAScale=1.0` at the default slider gave 0.74 on the label. So did exclusive fullscreen, and
  its picture fits the borderless one at 1.00, so the curve is not applied twice there. At `0` the
  main menu fits that of the build before this setting at 1.00.
- Also seen there, in the borderless window: Brightness shows under the main menu's Options, the
  picture follows the slider as it moves, Accept saves the value, and leaving with Escape puts the
  saved curve back. The curve held across a switch to exclusive fullscreen and back.
- The Xbox 360 does not send the game's ramp to the TV as it is. Its Direct3D, linked into the
  game, runs the ramp through a table in its `SetGammaRamp` (0x823e7b70, the table from
  0x823fabf0) that decodes each value as sRGB and encodes it again for the display type that the
  kernel's `VdGetCurrentDisplayGamma` reports: back to sRGB for type 1, a power for type 3, and
  BT.709, the TV broadcast curve, for type 2 and any other. Read from the 360's code. The Xenia
  emulator names type 2 "TV (BT.709)" and has made it its default, as "the closest to the Xbox 360
  connected to an HDTV" [7][8]. Which type a console reports for which cable was not found. The
  TV then shows that signal at its own gamma: 2.0 to 2.2 on TVs of 2008 and 2009 that reviews
  measured [9][10][11], and 2.4 in the later reference, BT.1886 [12].
- `ConsoleTVGamma` sets that TV's gamma. Above 0 the mod turns each entry of the game's ramp into
  sRGBencode(BT709encode(sRGBdecode(ramp)) ^ gamma), the light such a TV gave, encoded for an sRGB
  monitor, and uses that ramp in exclusive fullscreen and in the window alike. `2.2`, the default,
  is the middle of the range above, and `0` gives the game's ramp as it is. At the default slider
  and `2.2` the picture has 0.87 times the light of `0` at mid grey (0.5), 0.60 times at 0.2 and
  0.34 times at 0.1, so it is darker, most of all in the shadows, and levels 0 to 4 of 255 come
  out black in 8 bits. Computed from the formula. The log line that names the curve gives the TV
  gamma and what the ramp makes of 0.2, 0.4, 0.6 and 0.8, so exclusive fullscreen can be checked
  from the log on Windows too, where the ramp goes to the display's own tables and a screenshot
  does not show it.
- `ConsoleTVGamma` measured off screen on 2026-12-18 under Proton, on the same main menu
  pictures, at a saved slider value of 0.0, 0.5 and 1.0 with `2.2` and with `0`, in the
  borderless window and in exclusive fullscreen. Counted were the panel and label pixels that
  stood still between two starts at `ConsoleBrightness=0`. The median output at nine levels from
  26 to 230 was within 1 level of the formula at slider 0.0 and within 3.4 at 0.5 and 1.0, where
  the same pixels at `0` stray as far from the game's own curve, since the panel is animated. At
  the default slider, levels 26, 51 and 128 had 0.34, 0.60 and 0.88 times the light of `0`, where
  the formula gives 0.35, 0.60 and 0.87. Exclusive fullscreen fits the window at 1.00 to 1.03, so
  the curve is not applied twice, and its log line gives 0.235, 0.461, 0.656 and 0.834 for 0.2,
  0.4, 0.6 and 0.8 at the default slider, as the formula does. At `0` the picture matches the
  build before this setting to within 2 levels, the noise between two starts.
- The picture above was captured off screen on 2026-12-19 under Proton, in a headless gamescope
  at 2560x1440, from two saves in chapter 1, each loaded from the main menu and left standing at
  the save station. Before is the stock game: no mod file in the game folder, 2560x1440 in
  exclusive fullscreen, the slider at its default, so the game's own ramp, as `ConsoleTVGamma=0`
  gives it. After is this build as [installing.md](installing.md) sets it up, at 1280x720 in
  exclusive fullscreen with `ConsoleTVGamma=2.2`. Both are scaled to 960x540, and a GIF holds 256
  colours. The character sways while standing, so the two halves differ a little in pose.
- Measured on those captures, with this build at 2560x1440 as a third run: on the flat areas that
  stood still through 16 pictures of each run, this build's level was on average within 0.4 of
  what the formula makes of the stock game's level, in each of four bands of stock level from 6 to
  60 and in both saves. Around the save station of the brighter room, the stock picture's levels
  76, 99, 124 and 166, its 50th, 75th, 90th and 95th percentile there, stood against 58, 84, 112
  and 160 in this build's, where the formula gives 58, 84, 111 and 158. Pixel by pixel the
  brighter areas of that room could not be compared: its view sat 2 of 1280 pixels to the side
  between the stock run and this build's, which was not looked into.
- Not tested: anything on Windows, where the pixel shader, the pass on the game's device and the
  straight ramp in a window have never run. The pause menu's Brightness entry in a window was not
  opened, and play past the opening was not tried. `ConsoleTVGamma` rests on the 360's code and
  on what reviews measured of TVs: no console or TV of 2008 showing the game was measured, and the
  360's piecewise-linear sRGB inside its rendering, which some games use, is not part of it.

## `BlackOutOtherScreens`

- The Windows counterpart of the screen part of [game-blackout](game-blackout.md), the repo's
  Linux script, which also turns Hue lights off. The mod has no lights part. `0`, the default,
  leaves the other screens as they are.
- At `1`, once the game has made its Direct3D 9 device, a thread of the mod's own puts a black,
  borderless, topmost window on every screen but the one the game's window is on. The windows
  never take the focus, a click on one included: a click that activated one, or went through to
  the desktop, would take the game out of exclusive fullscreen. With one screen it does nothing.
  The log says how many screens it covered and whether the game has the focus.
- Twice a second it checks the game's window. While the window is minimized, as an alt-tab out of
  exclusive fullscreen leaves it, the black windows are hidden so the other screens can be used,
  and they come back with the game. It lays them out again on `WM_DISPLAYCHANGE`, which a change of
  a screen's mode sends, and when the number of screens changes, for which Proton sends none.
  Nothing is put back at quit: the windows end with the game.
- Tested off screen on 2026-12-19 under Proton, in a headless KWin with virtual screens of
  1600x900 and the game in exclusive fullscreen at 1280x720 on the first. At `1` the other two of
  three screens were black and the game had the focus, as was the other one of two. An alt-tab to
  another window uncovered them, and going back to the game covered them again. A mode change of
  the second screen, made by another Wine program, laid the windows out again, and so did turning
  the third screen off and on: 1 screen covered, then 2. At `0`, and with the key absent, the
  other screens stayed as they were, and on one screen the log said there was nothing to black
  out. The log had no warning or error.
- Not tested: anything on Windows, a screen plugged in or out there, and a click on a black
  screen, since the headless runs had no mouse.

## 1280x720

![A close cut of the character's back and the save station, first at 2560x1440, then wiped over to the softer 1280x720 picture](assets/compare/resolution-1280x720-in-game.gif)

- Not a setting of the mod: [installing.md](installing.md) sets the game's own resolution to
  1280x720 in exclusive fullscreen, the Xbox 360's, and the screen scales it up.
- The picture above is a cut of 800x450 pixels of a 2560x1440 screen, from the captures of
  2026-12-19 described under `ConsoleBrightness` above: this build at 2560x1440, then at 1280x720.
  The capture holds the game's picture before any scaling, so the 1280x720 one is scaled up 2x
  here with a bilinear filter. What a screen or a graphics driver makes of 1280x720 was not
  captured, and can be sharper or softer than this.

## The XInput functions and Steam's overlay

- Not a setting: the mod does this at every start. Steam loads its overlay,
  `gameoverlayrenderer.dll`, into every game it starts, with the overlay turned on or off. On
  Windows 11 on 2026-12-19, with the build of commit c709b66, the overlay overwrote the first bytes
  of `XInputGetState`, `XInputSetState` and `XInputGetCapabilities` in every loaded module named
  `xinput1_3.dll`, the mod's included, with a jump to code of its own. That code answered
  `ERROR_DEVICE_NOT_CONNECTED` for slot 0 and never ran the mod's, while the mod's SDL held the
  DualSense (`SDL_GamepadConnected` returned 1), so the game had no controller.
- `Dead Space.exe` imports the three functions from `XINPUT1_3.dll` by ordinal. The mod keeps
  their code in functions of its own, which the exports call, and once SteamStub has decrypted the
  game's code it points the game's three import slots at those functions, past the overlay's
  jumps. The log says `Pointed the game's import of XInputGetState past the export, at the mod's
  own code`, and the same for the other two, or a warning for a slot it could not change.
- Before this fix the DualSense worked on Windows only with `PatchOutDInput8=0`, through the game's
  own DirectInput, as [installing.md](installing.md#the-controller-on-windows) says.
- Tested off screen on 2026-12-20 under Proton with a DualSense: the log had the three lines,
  `Controller connected: DualSense Wireless Controller` and no warning or error.
- Not tested: anything on Windows, where the overlay's jumps were seen, so whether the game now
  gets the controller there is still open.

## Sources

1. [https://gamerheadquarters.com/articles/dead-space-xbox-series-x-vs-xbox-360-comparison.html](https://gamerheadquarters.com/articles/dead-space-xbox-series-x-vs-xbox-360-comparison.html)
2. [https://www.pcgamingwiki.com/wiki/Dead_Space](https://www.pcgamingwiki.com/wiki/Dead_Space)
3. [https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-changedisplaysettingsa](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-changedisplaysettingsa)
4. [https://github.com/seamusduncmcgrath/DeadSpace2008Fixes/issues/31](https://github.com/seamusduncmcgrath/DeadSpace2008Fixes/issues/31)
5. [https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/using-gamma-correction](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/using-gamma-correction)
6. [https://github.com/ValveSoftware/dxvk/blob/4e89ac3885be2362e8a4b5721487e63050b15d38/src/d3d9/d3d9_swapchain.cpp#L737-L773](https://github.com/ValveSoftware/dxvk/blob/4e89ac3885be2362e8a4b5721487e63050b15d38/src/d3d9/d3d9_swapchain.cpp#L737-L773)
7. [https://github.com/xenia-canary/xenia-canary/blob/912a64747d8935cb9c0ce5aa53c54f1295b3a2de/src/xenia/kernel/xboxkrnl/xboxkrnl_video.cc](https://github.com/xenia-canary/xenia-canary/blob/912a64747d8935cb9c0ce5aa53c54f1295b3a2de/src/xenia/kernel/xboxkrnl/xboxkrnl_video.cc)
8. [https://github.com/xenia-project/xenia/commit/ea9ee0d4ba2c586450c7e36b37424c4dffb147ec](https://github.com/xenia-project/xenia/commit/ea9ee0d4ba2c586450c7e36b37424c4dffb147ec)
9. [https://www.displaymate.com/LCD_Plasma_ShootOut.htm](https://www.displaymate.com/LCD_Plasma_ShootOut.htm)
10. [https://www.soundandvision.com/node/105568](https://www.soundandvision.com/node/105568)
11. [https://www.soundandvision.com/node/106576](https://www.soundandvision.com/node/106576)
12. [https://en.wikipedia.org/wiki/ITU-R_BT.1886](https://en.wikipedia.org/wiki/ITU-R_BT.1886)
