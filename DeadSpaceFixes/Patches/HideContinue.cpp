#include "common.h"
#include "Utils.h"
#include "Config.h"

namespace Patches {

	namespace UI {

		namespace HideContinue {

			//The game leaves Continue out of the main menu when there is no save to continue from.
			void Apply(HMODULE hExe)
			{
				if (!Config::Patches::HideContinue)
					return;

				const char* sig = "85 C0 74 ? 83 FE FF 74 ? 85 F6 7C ? 8B 17 8B 42 14 56 8B CF FF D0 84 C0 75";
				uintptr_t saveCheck = Utils::FindPattern(hExe, sig);
				if (saveCheck == 0) {
					LOG_WARN("[Patches/UI/HideContinue]", "Main menu save check not found, Continue stays");
					return;
				}

				const BYTE jmp = 0xEB;
				if (Utils::WriteBytes(saveCheck + 2, &jmp, sizeof(jmp)))
					LOG_INFO("[Patches/UI/HideContinue]", "Removed Continue from the main menu");
			}
		}
	}
}
