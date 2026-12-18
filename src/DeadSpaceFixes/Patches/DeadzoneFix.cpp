#include "common.h"
#include "Utils.h"
#include "Config.h"
#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace Input
{
	namespace DeadzoneFix
	{
		static constexpr const char* kTag = "[Input/DeadzoneFix]";

		//The game's XInput poll applies XInput's suggested stick deadzones (7849/8689) with a squared curve
		//before the engine's own 20% radial deadzone, so the two stack. We skip the XInput one and apply a
		//small linear one in our XInputGetState, since the cannon and a few other inputs ask the engine for
		//a 0.1% deadzone and rely on the XInput one against stick drift.
		std::atomic<bool> g_Active{ false };

		//Callers of the engine's radial deadzone pass -1 in xmm3 to get the default at inputManager+0x1694.
		//The right stick callers read our value instead when LookDeadzone isn't the game's 0.20.
		float g_LookDeadzone = 0.20f;
		BYTE** g_ppEngineInput = nullptr;
		std::atomic<bool> g_LoggedEngineDeadzone{ false };

		void ApplyXInputDeadzone(HMODULE hExe)
		{
			if (!Config::Fixes::StickDeadzone)
				return;

			//cmp byte ptr [enabled], 0 ; je skip ; mov ecx, [esp+18] ; xor edi, edi ; cmp [ecx+4], edi ; jne skip
			uintptr_t addr = Utils::FindPattern(hExe, "80 3D ? ? ? ? 00 0F 84 ? ? ? ? 8B 4C 24 18 33 FF 39 79 04 0F 85");
			if (!addr)
			{
				LOG_WARN(kTag, "Couldn't find the XInput stick deadzone, leaving it as it is");
				return;
			}

			//je rel32 -> nop ; jmp rel32, same target
			const BYTE alwaysSkip[2] = { 0x90, 0xE9 };
			if (!Utils::WriteBytes(addr + 7, alwaysSkip, sizeof(alwaysSkip)))
				return;

			g_Active = true;
			LOG_INFO(kTag, "Removed the XInput stick deadzone at 0x%X, using a %.1f%% linear one instead",
				static_cast<unsigned>(addr), Config::Fixes::StickDeadzoneSize * 100.0f);
		}

		void ApplyLookDeadzone(HMODULE hExe)
		{
			uintptr_t aimLook = Utils::FindPattern(hExe, "55 8B EC 83 E4 F8 83 EC 08 53 8B 1D ? ? ? ? 57 8B 7E 50");
			if (aimLook)
				g_ppEngineInput = *reinterpret_cast<BYTE***>(aimLook + 0xC);

			g_LookDeadzone = Config::Fixes::LookDeadzoneSize;
			if (std::fabs(g_LookDeadzone - 0.20f) < 0.0005f)
				return;

			//AimLook: movss xmm3, [-1] ; movss [esp+0C], xmm0 ; movss xmm0, [eax+0C] ; push ebx ; ... ; call deadzone
			uintptr_t aimSite = Utils::FindPattern(hExe, "F3 0F 10 1D ? ? ? ? F3 0F 11 44 24 0C F3 0F 10 40 0C 53");
			if (!aimSite)
			{
				LOG_WARN(kTag, "Couldn't find the aiming stick deadzone, leaving LookDeadzone at the game's own");
				return;
			}

			const DWORD minusOne = *reinterpret_cast<DWORD*>(aimSite + 4);
			auto findCall = [](uintptr_t from) -> uintptr_t {
				for (uintptr_t p = from; p < from + 0x30; p++)
				{
					if (*reinterpret_cast<BYTE*>(p) == 0xE8)
						return p;
				}
				return 0;
			};
			uintptr_t aimCall = findCall(aimSite + 8);
			if (!aimCall)
			{
				LOG_WARN(kTag, "Couldn't find the deadzone call after 0x%X, leaving LookDeadzone at the game's own", static_cast<unsigned>(aimSite));
				return;
			}
			const uintptr_t deadzoneFn = aimCall + 5 + *reinterpret_cast<int32_t*>(aimCall + 1);

			auto* pDos = reinterpret_cast<IMAGE_DOS_HEADER*>(hExe);
			auto* pNt = reinterpret_cast<IMAGE_NT_HEADERS*>(reinterpret_cast<BYTE*>(hExe) + pDos->e_lfanew);
			const uintptr_t codeStart = reinterpret_cast<uintptr_t>(hExe) + pNt->OptionalHeader.BaseOfCode;
			const uintptr_t codeEnd = codeStart + pNt->OptionalHeader.SizeOfCode - 0x40;

			//every movss xmm3, [-1] that feeds a deadzone call on a right stick, read as [eax+0Ch]
			//by movss xmm0 (F3 0F 10 40 0C) or fld (D9 40 0C)
			const DWORD newAddress = static_cast<DWORD>(reinterpret_cast<uintptr_t>(&g_LookDeadzone));
			int patched = 0;
			for (uintptr_t p = codeStart; p < codeEnd; p++)
			{
				const BYTE* b = reinterpret_cast<const BYTE*>(p);
				if (b[0] != 0xF3 || b[1] != 0x0F || b[2] != 0x10 || b[3] != 0x1D || *reinterpret_cast<const DWORD*>(b + 4) != minusOne)
					continue;

				uintptr_t call = 0;
				bool rightStick = false;
				for (uintptr_t q = p + 8; q < p + 0x30; q++)
				{
					const BYTE* c = reinterpret_cast<const BYTE*>(q);
					if ((c[0] == 0xD9 && c[1] == 0x40 && c[2] == 0x0C) || (c[0] == 0x10 && c[1] == 0x40 && c[2] == 0x0C && c[-1] == 0x0F && c[-2] == 0xF3))
						rightStick = true;
					if (c[0] == 0xE8 && q + 5 + *reinterpret_cast<const int32_t*>(c + 1) == deadzoneFn)
					{
						call = q;
						break;
					}
				}
				if (!call || !rightStick)
					continue;

				if (Utils::WriteBytes(p + 4, &newAddress, sizeof(newAddress)))
				{
					patched++;
					LOG_INFO(kTag, "Right stick deadzone at 0x%X now reads LookDeadzone", static_cast<unsigned>(p));
				}
			}

			LOG_INFO(kTag, "Set the right stick's own deadzone to %.1f%% at %d places", g_LookDeadzone * 100.0f, patched);
		}

		bool IsReadable(const void* p, size_t size);

		//The pad's per axis mapping (sub_751BE0 in the Steam exe) turns the -1000..1000 stick axis into
		//clamp((axis + 1000) / 2000, 0, 1) * 2 - 1, the Xbox 360 build into clamp((axis + 950) / 1900, 0, 1) * 2 - 1.
		//Both constants are shared with other code, so the two loads read ours instead.
		const float g_StickRangeOffset = -950.0f;
		const float g_StickRangeScale = 1.0f / 1900.0f;

		void ApplyStickRange(HMODULE hExe)
		{
			if (!Config::Fixes::ConsoleStickRange)
				return;

			//cvtsi2ss xmm0, eax ; subss xmm0, [-1000] ; mulss xmm0, [1/2000] ; comiss xmm1, xmm0
			uintptr_t addr = Utils::FindPattern(hExe, "F3 0F 2A C0 F3 0F 5C 05 ? ? ? ? F3 0F 59 05 ? ? ? ? 0F 2F C8");
			if (!addr)
			{
				LOG_WARN(kTag, "Couldn't find the stick axis mapping, leaving the stick range at the PC's");
				return;
			}

			const float* pOffset = *reinterpret_cast<const float* const*>(addr + 8);
			const float* pScale = *reinterpret_cast<const float* const*>(addr + 16);
			if (!IsReadable(pOffset, sizeof(float)) || !IsReadable(pScale, sizeof(float)) || *pOffset != -1000.0f || *pScale != 1.0f / 2000.0f)
			{
				LOG_WARN(kTag, "The stick axis mapping at 0x%X doesn't read -1000 and 1/2000, leaving the stick range at the PC's", static_cast<unsigned>(addr + 4));
				return;
			}

			//both loads in one write, so a failed write can't leave one of them changed
			const DWORD newOffset = static_cast<DWORD>(reinterpret_cast<uintptr_t>(&g_StickRangeOffset));
			const DWORD newScale = static_cast<DWORD>(reinterpret_cast<uintptr_t>(&g_StickRangeScale));
			BYTE loads[12];
			memcpy(loads, reinterpret_cast<const void*>(addr + 8), sizeof(loads));
			memcpy(loads, &newOffset, sizeof(newOffset));
			memcpy(loads + 8, &newScale, sizeof(newScale));
			if (Utils::WriteBytes(addr + 8, loads, sizeof(loads)))
				LOG_INFO(kTag, "Sticks reach full output at 95%% of their range at 0x%X, as on the Xbox 360", static_cast<unsigned>(addr + 4));
		}

		void Apply(HMODULE hExe)
		{
			ApplyXInputDeadzone(hExe);
			ApplyLookDeadzone(hExe);
			ApplyStickRange(hExe);
		}

		void FilterStick(SHORT& x, SHORT& y, float deadzone)
		{
			const float fx = x, fy = y;
			const float magnitude = std::sqrt(fx * fx + fy * fy);
			const float inner = deadzone * 32767.0f;
			if (magnitude <= inner)
			{
				x = y = 0;
				return;
			}

			const float scale = (std::min(magnitude, 32767.0f) - inner) / (32767.0f - inner) * 32767.0f / magnitude;
			x = static_cast<SHORT>(std::clamp(fx * scale, -32767.0f, 32767.0f));
			y = static_cast<SHORT>(std::clamp(fy * scale, -32767.0f, 32767.0f));
		}

		void LogEngineDeadzone()
		{
			if (g_LoggedEngineDeadzone || !g_ppEngineInput || !*g_ppEngineInput)
				return;
			if (g_LoggedEngineDeadzone.exchange(true))
				return;

			float engineDeadzone = *reinterpret_cast<float*>(*g_ppEngineInput + 0x1694);
			LOG_INFO(kTag, "The engine's default stick deadzone is %.1f%%, the right stick uses %.1f%%",
				engineDeadzone * 100.0f, g_LookDeadzone * 100.0f);
		}

		void Filter(XINPUT_GAMEPAD& pad)
		{
			LogEngineDeadzone();

			if (!g_Active)
				return;

			FilterStick(pad.sThumbLX, pad.sThumbLY, Config::Fixes::StickDeadzoneSize);
			FilterStick(pad.sThumbRX, pad.sThumbRY, Config::Fixes::StickDeadzoneSize);
		}

		bool IsReadable(const void* p, size_t size)
		{
			MEMORY_BASIC_INFORMATION mbi{};
			if (!p || !VirtualQuery(p, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
				return false;
			if (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))
				return false;
			return reinterpret_cast<uintptr_t>(p) + size <= reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
		}

		//AimLook turns at a fixed rate up to 0.4 of the stick, past that through four speed ramps
		//(sub_5451E0 in the Steam exe), states at +0x74/+0x84 (when +0x70 is set) and +0x94/+0xA4, each
		//{ output, last input, timer, params* }. The params hold start, middle and top speed at +4/+C/+14
		//and the ramp time at +10, filled in at runtime, so log them once each.
		void LogAimRamps(BYTE* pAimState)
		{
			static const void* s_Logged[4] = {};
			static const int kOffsets[4] = { 0x74, 0x84, 0x94, 0xA4 };
			static const char* kNames[4] = { "X with +0x70 set", "Y with +0x70 set", "X", "Y" };

			if (!IsReadable(pAimState + 0x74, 0x40))
				return;

			for (int i = 0; i < 4; i++)
			{
				const float* pParams = *reinterpret_cast<const float* const*>(pAimState + kOffsets[i] + 0xC);
				if (pParams == s_Logged[i] || !IsReadable(pParams, 0x18))
					continue;
				s_Logged[i] = pParams;

				LOG_INFO(kTag, "Aim ramp %s: start %.3f, middle %.3f, top %.3f, ramp time %.3f s (raw %.3f %.3f %.3f %.3f %.3f %.3f)",
					kNames[i], pParams[1], pParams[3], pParams[5], pParams[4],
					pParams[0], pParams[1], pParams[2], pParams[3], pParams[4], pParams[5]);
			}
		}
	}
}
