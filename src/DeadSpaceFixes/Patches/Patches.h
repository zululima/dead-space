#pragma once

#include <Windows.h>

namespace Patches {

	namespace Gameplay {
		namespace IntroCutscene {
			void Apply(HMODULE hExe);
		}
		namespace SkipVideos {
			void Apply(HMODULE hExe);
		}
		namespace UnlockImpossible {
			void Apply(HMODULE hExe);
		}
	}

	namespace UI {
		namespace HideContinue {
			void Apply(HMODULE hExe);
		}
		namespace MainIntro {
			void Apply(HMODULE hExe);
		}
		namespace VersionString {
			void Apply(HMODULE hExe);
		}
	}

	namespace System {
		namespace BorderlessWindow {
			void Apply();
		}
		namespace LegacyBorderlessWindow {
			void Apply();
		}
		namespace Telemetry {
			void Apply();
		}
	}

}

namespace Features {

	namespace Input {
		namespace SdlGamepad {
			void StartThread();
			void RedirectImports(HMODULE hExe);
			void Shutdown();
		}
	}

	namespace Graphics {
		namespace AnisotropicFiltering {
			void Apply(IDirect3DDevice9* pDummyDevice);
		}
		namespace ConsoleBrightness {
			void Apply(IDirect3DDevice9* pDummyDevice, bool hookPresent);
			bool TakeGameRamp(IDirect3DDevice9* pDevice, const D3DGAMMARAMP& ramp, float exponent);
			void BeforePresent(IDirect3DDevice9* pDevice);
		}
		namespace FrameRateCap {
			void ApplyStartup(bool canSwitchMode);
			void Apply(IDirect3DDevice9* pDummyDevice);
		}
		namespace D3D9 {
			void InstallDeviceHooks();
		}
		namespace BlackOutScreens {
			void Apply(IDirect3DDevice9* pGameDevice);
		}
		namespace FXAA {
			void ApplyStartup();
			void Apply(HMODULE hExe);
		}
		namespace Supersampling {
			void ApplyStartup(float scale);
			void Apply(HMODULE hExe);
		}
		namespace D3D9On12 {
			void Apply(HMODULE hExe);
		}
	}

	namespace Modding {
		namespace ScriptLoader {
			void Apply(HMODULE hExe);
		}
		namespace SimGroupLoader {
			void Apply(HMODULE hExe);
		}
	}

}

namespace Input {
	namespace LegacyDirectInput {
		void Apply(HMODULE hExe);
	}
	namespace RemoveWindowsHooks {
		void Apply(HMODULE hExe);
	}
	namespace MouseLook {
		void Apply(HMODULE hExe);
	}
	namespace MenuCamera {
		void Apply(HMODULE hExe);
	}
	namespace DeadzoneFix {
		void Apply(HMODULE hExe);
		void Filter(XINPUT_GAMEPAD& pad);
		void LogAimRamps(BYTE* pAimState);
	}
}

namespace Fixes {

	namespace System {
		namespace CPUFix {
			void Apply(HMODULE hExe);
		}
	}

	namespace Physics {
		namespace Timer {
			void Apply(HMODULE hExe);
		}
		namespace SolverDeactivation {
			void Apply(HMODULE hExe);
		}
	}

	namespace Graphics {
		namespace VSync {
			void ApplyStartup();
			void Apply(HMODULE hExe);
		}
		namespace SubtitleScale {
			void Apply(HMODULE hExe);
		}
		namespace FixFullscreenBrightness {
			void Apply(IDirect3DDevice9* pDummyDevice);
			void SetDeviceRamp(IDirect3DDevice9* pDevice, const D3DGAMMARAMP& ramp);
		}
	}

	namespace UI {
		namespace LoadingScreen {
			void Apply(HMODULE hExe);
		}
	}

	namespace Save {
		namespace SafeStringHandling {
			void Apply(HMODULE hExe);
		}
	}

}
