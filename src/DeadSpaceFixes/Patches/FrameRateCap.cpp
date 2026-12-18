#include "common.h"
#include "Utils.h"
#include "Config.h"
#include "Patches/Patches.h"
#include <mmsystem.h>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace Features {

	namespace Graphics {

		namespace FrameRateCap {

			//Caps the framerate to keep physics/scripts stable at high FPS. Optional,
			//enabled via the SafeFPSCap config option (60), or ConsoleFrameRate for the console's 30.

			const char* const kTag = "[Features/Graphics/FrameRateCap]";

			typedef VOID(WINAPI* ExitProcess_t)(UINT);
			typedef BOOL(WINAPI* TerminateProcess_t)(HANDLE, UINT);

			LARGE_INTEGER g_TimerFrequency;
			LARGE_INTEGER g_LastFrameTime;
			LARGE_INTEGER g_LastModeCheck;
			Present_t oPresent = nullptr;
			ExitProcess_t oExitProcess = nullptr;
			TerminateProcess_t oTerminateProcess = nullptr;

			double g_TargetFPS = 60.0;
			DWORD g_LastRefreshHz = 0;
			WCHAR g_Device[CCHDEVICENAME] = {};
			volatile LONG g_ModeSwitched = 0;

			const WCHAR* PrimaryDevice()
			{
				return g_Device[0] ? g_Device : nullptr;
			}

			void FindPrimaryDevice()
			{
				MONITORINFOEXW monitor = {};
				monitor.cbSize = sizeof(monitor);
				POINT origin = { 0, 0 };
				if (GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY), &monitor))
					wcscpy_s(g_Device, monitor.szDevice);
			}

			//QueryDisplayConfig has the exact rate (such as 119.880), DEVMODE only a rounded one
			double GetRefreshRate()
			{
				UINT32 pathCount = 0, modeCount = 0;
				if (g_Device[0] && GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &pathCount, &modeCount) == ERROR_SUCCESS && pathCount)
				{
					std::vector<DISPLAYCONFIG_PATH_INFO> paths(pathCount);
					std::vector<DISPLAYCONFIG_MODE_INFO> modes(modeCount);
					if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &pathCount, paths.data(), &modeCount, modes.data(), nullptr) == ERROR_SUCCESS)
					{
						for (UINT32 i = 0; i < pathCount; i++)
						{
							DISPLAYCONFIG_SOURCE_DEVICE_NAME source = {};
							source.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
							source.header.size = sizeof(source);
							source.header.adapterId = paths[i].sourceInfo.adapterId;
							source.header.id = paths[i].sourceInfo.id;
							const DISPLAYCONFIG_RATIONAL& rate = paths[i].targetInfo.refreshRate;
							if (DisplayConfigGetDeviceInfo(&source.header) == ERROR_SUCCESS
								&& wcscmp(source.viewGdiDeviceName, g_Device) == 0 && rate.Denominator && rate.Numerator)
								return static_cast<double>(rate.Numerator) / rate.Denominator;
						}
					}
				}

				DEVMODEW mode = {};
				mode.dmSize = sizeof(mode);
				if (!EnumDisplaySettingsW(PrimaryDevice(), ENUM_CURRENT_SETTINGS, &mode) || mode.dmDisplayFrequency <= 1)
					return 60.0;

				//59 and 119 are 59.94 and 119.88 rounded down
				if ((mode.dmDisplayFrequency + 1) % 30 == 0)
					return (mode.dmDisplayFrequency + 1) * 1000.0 / 1001.0;
				return mode.dmDisplayFrequency;
			}

			//the whole fraction of the refresh rate at or above 30, with 0.5 Hz of slack so 59.94 Hz gives 29.97
			int GetDivider(double refreshRate)
			{
				int divider = static_cast<int>((refreshRate + 0.5) / 30.0);
				return divider < 1 ? 1 : divider;
			}

			bool HasConsoleFraction(double refreshRate)
			{
				return std::fabs(refreshRate / GetDivider(refreshRate) - 30.0) <= 0.5;
			}

			void UpdateTarget()
			{
				DEVMODEW mode = {};
				mode.dmSize = sizeof(mode);
				g_LastRefreshHz = EnumDisplaySettingsW(PrimaryDevice(), ENUM_CURRENT_SETTINGS, &mode) ? mode.dmDisplayFrequency : 0;

				double rate = GetRefreshRate();
				int divider = GetDivider(rate);
				g_TargetFPS = rate / divider;
				LOG_INFO(kTag, "Capping at %.3f FPS, one frame per %d refreshes of the screen's %.3f Hz", g_TargetFPS, divider, rate);
			}

			//the game going exclusive fullscreen sets its own refresh rate
			void CheckRefreshRate()
			{
				LARGE_INTEGER now;
				QueryPerformanceCounter(&now);
				if (now.QuadPart - g_LastModeCheck.QuadPart < g_TimerFrequency.QuadPart)
					return;
				g_LastModeCheck = now;

				DEVMODEW mode = {};
				mode.dmSize = sizeof(mode);
				if (EnumDisplaySettingsW(PrimaryDevice(), ENUM_CURRENT_SETTINGS, &mode) && mode.dmDisplayFrequency != g_LastRefreshHz)
					UpdateTarget();
			}

			//a temporary mode change is the program's to undo, Windows keeps it after the game is gone
			void RestoreMode()
			{
				if (!InterlockedExchange(&g_ModeSwitched, 0))
					return;

				LONG result = ChangeDisplaySettingsExW(PrimaryDevice(), nullptr, nullptr, 0, nullptr);
				LOG_INFO(kTag, "Put the screen back to its own refresh rate (%ld)", result);
			}

			VOID WINAPI hkExitProcess(UINT exitCode)
			{
				RestoreMode();
				oExitProcess(exitCode);
			}

			BOOL WINAPI hkTerminateProcess(HANDLE hProcess, UINT exitCode)
			{
				if (hProcess == GetCurrentProcess() || GetProcessId(hProcess) == GetCurrentProcessId())
					RestoreMode();
				return oTerminateProcess(hProcess, exitCode);
			}

			void HookExit(const char* name, void* pDetour, void** ppOriginal)
			{
				void* pTarget = reinterpret_cast<void*>(GetProcAddress(GetModuleHandleA("kernel32.dll"), name));
				if (!pTarget || MH_CreateHook(pTarget, pDetour, ppOriginal) != MH_OK || MH_EnableHook(pTarget) != MH_OK)
					LOG_WARN(kTag, "Couldn't hook %s, the screen may stay at the switched rate after the game closes", name);
			}

			//the same size at a multiple of 30 Hz (or the 59/119 that mean 59.94/119.88), the closest to 120
			bool SwitchToConsoleRate(double currentRate)
			{
				DEVMODEW current = {};
				current.dmSize = sizeof(current);
				if (!EnumDisplaySettingsW(PrimaryDevice(), ENUM_CURRENT_SETTINGS, &current))
					return false;

				DEVMODEW best = {};
				int bestScore = INT_MAX;
				DEVMODEW mode = {};
				mode.dmSize = sizeof(mode);
				for (DWORD i = 0; EnumDisplaySettingsW(PrimaryDevice(), i, &mode); i++)
				{
					DWORD hz = mode.dmDisplayFrequency;
					bool exact = hz % 30 == 0;
					if (mode.dmPelsWidth != current.dmPelsWidth || mode.dmPelsHeight != current.dmPelsHeight
						|| mode.dmBitsPerPel != current.dmBitsPerPel || mode.dmDisplayFlags != current.dmDisplayFlags
						|| hz < 59 || (!exact && (hz + 1) % 30 != 0))
						continue;

					int score = std::abs(static_cast<int>(hz) - 120) * 2 + (exact ? 0 : 1);
					if (score < bestScore)
					{
						bestScore = score;
						best = mode;
					}
				}

				if (bestScore == INT_MAX)
				{
					LOG_WARN(kTag, "The screen has no mode at %lux%lu with a multiple of 30 Hz", current.dmPelsWidth, current.dmPelsHeight);
					return false;
				}

				best.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFLAGS | DM_DISPLAYFREQUENCY;
				LONG result = ChangeDisplaySettingsExW(PrimaryDevice(), &best, nullptr, CDS_FULLSCREEN, nullptr);
				if (result != DISP_CHANGE_SUCCESSFUL)
				{
					LOG_WARN(kTag, "Couldn't switch the screen to %lu Hz (%ld)", best.dmDisplayFrequency, result);
					return false;
				}

				InterlockedExchange(&g_ModeSwitched, 1);
				HookExit("ExitProcess", reinterpret_cast<void*>(&hkExitProcess), reinterpret_cast<void**>(&oExitProcess));
				HookExit("TerminateProcess", reinterpret_cast<void*>(&hkTerminateProcess), reinterpret_cast<void**>(&oTerminateProcess));
				LOG_INFO(kTag, "Switched the screen from %.3f Hz to %lu Hz while the game runs", currentRate, best.dmDisplayFrequency);
				return true;
			}

			//runs before the game makes its window and device, a mode switch after that would lose the device
			void ApplyStartup(bool canSwitchMode)
			{
				if (!Config::Features::ConsoleFrameRate)
					return;

				QueryPerformanceFrequency(&g_TimerFrequency);
				FindPrimaryDevice();

				double rate = GetRefreshRate();
				if (!HasConsoleFraction(rate))
				{
					if (!canSwitchMode)
						LOG_WARN(kTag, "%.3f Hz has no whole fraction at 30 and the game has already started, so no switch", rate);
					else if (!SwitchToConsoleRate(rate))
						LOG_WARN(kTag, "Staying at %.3f Hz", rate);
				}

				UpdateTarget();
			}

			HRESULT APIENTRY hkPresent(LPDIRECT3DDEVICE9 pDevice, const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion)
			{
				ConsoleBrightness::BeforePresent(pDevice);

				if (g_TargetFPS > 0)
				{
					LARGE_INTEGER currentTime;
					LONGLONG targetTicksPerFrame = static_cast<LONGLONG>(g_TimerFrequency.QuadPart / g_TargetFPS + 0.5);

					while (true)
					{
						QueryPerformanceCounter(&currentTime);

						LONGLONG elapsed = currentTime.QuadPart - g_LastFrameTime.QuadPart;
						if (elapsed >= targetTicksPerFrame)
							break;

						//if were still far away sleep a bit, Sleep(1) can take up to 2 ms even with a 1 ms timer
						if (targetTicksPerFrame - elapsed > g_TimerFrequency.QuadPart / 500) //>2ms
						{
							Sleep(1);
						}
						else
						{
							YieldProcessor(); //proper fine grain wait, never knew about this till today lol
						}
					}

					g_LastFrameTime.QuadPart += targetTicksPerFrame;

					if (currentTime.QuadPart - g_LastFrameTime.QuadPart > targetTicksPerFrame)
					{
						g_LastFrameTime = currentTime;
					}
				}

				HRESULT result = oPresent(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);

				if (Config::Features::ConsoleFrameRate)
					CheckRefreshRate();

				return result;
			}

			void Apply(IDirect3DDevice9* pDummyDevice)
			{
				QueryPerformanceFrequency(&g_TimerFrequency);
				QueryPerformanceCounter(&g_LastFrameTime);
				g_LastModeCheck = g_LastFrameTime;

				//Sleep's default granularity is 15.6 ms, about a whole frame at 60
				timeBeginPeriod(1);

				void** pVTable = *reinterpret_cast<void***>(pDummyDevice);
				void* pPresentTarget = pVTable[17];

				MH_CreateHook(pPresentTarget, &hkPresent, reinterpret_cast<LPVOID*>(&oPresent));
				MH_EnableHook(pPresentTarget);

				LOG_INFO(kTag, "Hooked Present, capping at %.3f FPS", g_TargetFPS);
			}
		}
	}
}
