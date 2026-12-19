#include "common.h"
#include "Utils.h"
#include "Config.h"
#include <vector>

namespace Features {

	namespace Graphics {

		namespace BlackOutScreens {

			//Covers every screen but the game's with a black window of the mod's own, the Windows side of the
			//repo's game-blackout script. The windows never take the focus: a click that activated one, or
			//went through to the desktop, would drop the game out of exclusive fullscreen.

			const char* const kTag = "[Features/Graphics/BlackOutScreens]";
			const wchar_t* const kClass = L"DeadSpaceFixesBlackOut";

			//all of these belong to the black windows' thread
			HWND g_GameWindow = nullptr;
			HMONITOR g_GameMonitor = nullptr;
			std::vector<HWND> g_Windows;
			size_t g_Covered = 0;
			int g_Screens = 0;
			bool g_Hidden = false;
			bool g_DisplayChanged = false;

			LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
			{
				switch (msg)
				{
				case WM_MOUSEACTIVATE:
					return MA_NOACTIVATE;
				case WM_SETCURSOR:
					SetCursor(nullptr);
					return TRUE;
				case WM_DISPLAYCHANGE:
					//every window gets one, the next tick lays them all out once
					g_DisplayChanged = true;
					return 0;
				}
				return DefWindowProcW(hWnd, msg, wParam, lParam);
			}

			BOOL CALLBACK AddOtherScreen(HMONITOR hMonitor, HDC, LPRECT pRect, LPARAM pRects)
			{
				if (hMonitor != g_GameMonitor)
					reinterpret_cast<std::vector<RECT>*>(pRects)->push_back(*pRect);
				return TRUE;
			}

			void Show(bool show)
			{
				for (size_t i = 0; i < g_Covered; i++)
					ShowWindow(g_Windows[i], show ? SW_SHOWNOACTIVATE : SW_HIDE);
			}

			//the game going exclusive fullscreen changes its screen's mode, which can move the other screens
			void LayOut()
			{
				g_GameMonitor = MonitorFromWindow(g_GameWindow, MONITOR_DEFAULTTONEAREST);
				g_Screens = GetSystemMetrics(SM_CMONITORS);
				std::vector<RECT> screens;
				EnumDisplayMonitors(nullptr, nullptr, AddOtherScreen, reinterpret_cast<LPARAM>(&screens));

				while (g_Windows.size() < screens.size())
				{
					HWND hWnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClass, L"DeadSpaceFixes black out",
						WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
					if (!hWnd)
					{
						LOG_WARN(kTag, "Couldn't make a black window (%lu)", GetLastError());
						screens.resize(g_Windows.size());
						break;
					}
					g_Windows.push_back(hWnd);
				}

				for (size_t i = screens.size(); i < g_Covered; i++)
					ShowWindow(g_Windows[i], SW_HIDE);
				g_Covered = screens.size();
				for (size_t i = 0; i < g_Covered; i++)
				{
					const RECT& r = screens[i];
					SetWindowPos(g_Windows[i], HWND_TOPMOST, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOACTIVATE);
				}
				if (!g_Hidden)
					Show(true);

				MONITORINFOEXW game = {};
				game.cbSize = sizeof(game);
				GetMonitorInfoW(g_GameMonitor, &game);
				const char* focus = GetForegroundWindow() == g_GameWindow ? "has" : "doesn't have";
				if (g_Covered)
					LOG_INFO(kTag, "Covered %d other screen%s in black, the game's window is on %ls and %s the focus", static_cast<int>(g_Covered), g_Covered == 1 ? "" : "s", game.szDevice, focus);
				else
					LOG_INFO(kTag, "Only the game's screen %ls is on, nothing to black out", game.szDevice);
			}

			void Tick()
			{
				if (!IsWindow(g_GameWindow))
				{
					LOG_INFO(kTag, "The game's window is gone, so are the black windows");
					PostQuitMessage(0);
					return;
				}

				//Proton sends no WM_DISPLAYCHANGE when a screen is turned on or off
				if (g_DisplayChanged || GetSystemMetrics(SM_CMONITORS) != g_Screens
					|| MonitorFromWindow(g_GameWindow, MONITOR_DEFAULTTONEAREST) != g_GameMonitor)
				{
					g_DisplayChanged = false;
					LayOut();
				}

				//an alt-tab out of exclusive fullscreen minimizes the game, the other screens are for use then
				bool hidden = IsIconic(g_GameWindow) != 0;
				if (hidden != g_Hidden)
				{
					g_Hidden = hidden;
					Show(!hidden);
					LOG_INFO(kTag, hidden ? "The game is minimized, uncovered the other screens" : "The game is back, covered the other screens again");
				}
			}

			DWORD WINAPI BlackOutThread(LPVOID)
			{
				WNDCLASSW wc = {};
				wc.lpfnWndProc = WndProc;
				wc.hInstance = GetModuleHandleW(nullptr);
				wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
				wc.lpszClassName = kClass;
				RegisterClassW(&wc);

				LayOut();
				if (!g_Covered)
					return 0;

				SetTimer(nullptr, 0, 500, nullptr);
				MSG msg;
				while (GetMessageW(&msg, nullptr, 0, 0) > 0)
				{
					if (msg.message == WM_TIMER && !msg.hwnd)
						Tick();
					DispatchMessageW(&msg);
				}
				return 0;
			}

			void Apply(IDirect3DDevice9* pGameDevice)
			{
				if (!Config::Features::BlackOutOtherScreens)
					return;

				D3DDEVICE_CREATION_PARAMETERS params = {};
				if (!pGameDevice || FAILED(pGameDevice->GetCreationParameters(&params)) || !params.hFocusWindow)
				{
					LOG_WARN(kTag, "Couldn't find the game's window, the other screens aren't blacked out");
					return;
				}

				g_GameWindow = params.hFocusWindow;
				CreateThread(nullptr, 0, BlackOutThread, nullptr, 0, nullptr);
			}
		}
	}
}
