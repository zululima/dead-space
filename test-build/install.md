# Installing the test build

The mod is still being tested. `dead-space-2008-fixes.zip` is the build of commit 271e052 with its
settings, and these are the steps Claude Code follows to install it on a Windows PC.

Install a Dead Space (2008) mod on this Windows PC and check that it works. Start each part only
once the one before it worked; if one fails, stop and name the part that failed.

1. Note the Windows version (Get-CimInstance Win32_OperatingSystem: Caption, Version), the graphics
   card and the screen's current resolution and refresh rate (Get-CimInstance Win32_VideoController:
   Name, CurrentHorizontalResolution, CurrentVerticalResolution, CurrentRefreshRate).
2. Find the folder that holds Dead Space.exe: Steam app 17470, `steamapps\common\Dead Space` in one
   of the Steam libraries that Steam's `steamapps\libraryfolders.vdf` lists. If Steam does not have
   it, stop and say where the game is installed from.
3. Download
   https://raw.githubusercontent.com/zululima/dead-space-2008-fixes/main/test-build/dead-space-2008-fixes.zip
   into a new empty folder. Check that its SHA-256 is
   `5703031bdc1b9ba185d49f2f8ff59cbfa68af9a08a9708ee0c431d2d920ec7b0` and unzip it there. Check that
   `Dead Space\xinput1_3.dll` in it has SHA-256
   `aba5912d70dbf907d2d0ffe3a3cefa4e2591a6da427298d864c48c9b50f45ed2`.
4. In the game folder, rename an existing xinput1_3.dll or DeadSpaceFixes.ini to the same name plus
   .old. Copy `Dead Space\xinput1_3.dll` and `Dead Space\DeadSpaceFixes.ini` from the zip next to
   Dead Space.exe. Copy the empty joypad.txt to Electronic Arts\Dead Space\ in the Documents folder
   that [Environment]::GetFolderPath('MyDocuments') gives, which may be on OneDrive, making the
   folders it needs. Check that the copied DeadSpaceFixes.ini has the lines FixStickDeadzone=0,
   which keeps the game's original stick dead zone, and HideContinue=1, which leaves Continue Game
   out of the main menu.
5. In `%LOCALAPPDATA%\Electronic Arts\Dead Space\settings.txt`, making the folder and file if
   missing, set these keys, one "Key = value" line each with Windows line endings, keeping any other
   lines the file has: Window.Width and Window.Height to the resolution from part 1,
   Window.Fullscreen = false, Window.Borderless = true, Window.VSync = true, Audio.Subtitles = true,
   Control.Shock = true.
6. Ask the person at the PC whether they are ready for the game to start. On their yes, start it
   with `steam://rungameid/17470`. If Steam asks for a launch option, they pick "Play Dead Space
   (2008)". Tell them that the main menu has no Continue Game, so a save is opened with Load Game.
   Ask them to play for about a minute with the controller, from a save through Load Game if the PC
   has one, quit from the game's main menu and tell you once it has closed.
7. Quote from DeadSpaceFixes.log in the game folder: the "release build, built" line, "Controller
   connected", "Switched the screen from", "Capping at", "Removed Continue from the main menu", "Put
   the screen back to its own refresh rate", and every line marked [WRN] or [ERR]. Check that no
   line says "Removed the XInput stick deadzone", since FixStickDeadzone=0 leaves the game's dead
   zone alone. Read the refresh rate again and check that it is back at the value from part 1.
8. Report the facts from part 1, the game folder, the quoted log lines, the refresh rate after the
   game closed and what the person said about how it played: frame rate, aiming with the stick,
   vibration, subtitles and, if a save was loaded, whether Load Game worked.
