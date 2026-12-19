#pragma once

namespace Config {

	namespace Fixes {
		extern bool VSync;              // FixVSync
		extern bool SubtitleScale;      // FixSubtitleScale
		extern bool LegacyDirectInput;  // PatchOutDInput8
		extern bool LoadingScreenDelay; // SkipLoadingScreenDelay
		extern bool FixMouseSensitivty;
		extern bool HavokSolverFix;
		extern bool GameTimerFix;
		extern bool StickDeadzone;      // FixStickDeadzone
		extern float StickDeadzoneSize; // StickDeadzone
		extern float LookDeadzoneSize;  // LookDeadzone
		extern bool ConsoleStickRange;
	}

	namespace Patches {
		extern bool BorderlessWindow;  // BorderlessWindowed
		extern bool Telemetry;         // RemoveTelemetry
		extern bool IntroCutscene;     // SkipIshimuraLandingCutscene
		extern bool MainIntro;         // SkipIntroToMainMenu
		extern bool SkipVideos;        // SkipLoreVideos
		extern bool LegacyBorderlessWindow;
		extern bool UnlockImpossible;
		extern bool HideContinue;
	}
	
	namespace Features {
		extern bool FrameRateCap;      // SafeFPSCap
		extern bool ConsoleFrameRate;  // ConsoleFrameRate
		extern bool MainMenuCamera;
		extern float ADSMouseSensitivity;
		extern bool D3D9On12;
		extern bool UseFXAA;
		extern float SSAAScale;
		extern bool ForceAnisotropicFiltering;
		extern bool ConsoleBrightness;
		extern float ConsoleTVGamma;
		extern bool BlackOutOtherScreens;
	}

	void Load();
}
