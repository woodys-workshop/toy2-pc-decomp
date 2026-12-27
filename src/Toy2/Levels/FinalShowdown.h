#pragma once

#include "Common.h"

namespace Toy2
{
	namespace FinalShowdown
	{
		extern int32_t g_lastDefeatedBoss;
		extern int32_t g_unk52FFFC;
		extern int32_t g_gunslingerState;
		extern int32_t g_blacksmithState;
		extern int32_t g_prospectorState;
		extern int32_t g_blacksmithFlashTimer;
		extern int32_t g_prospectorFlashTimer;
		extern int32_t g_gunslingerFlashTimer;
		extern int32_t g_blacksmithLastPhase;
		extern int32_t g_prospectorLastPhase;
		extern int32_t g_gunslingerLastPhase;
		extern int32_t g_prospectorFlash;
		extern int32_t g_gunslingerFlash;
		extern int32_t g_blacksmithFlash;
		extern int32_t g_unk53005C;
		extern int32_t g_unk530060;
		extern int32_t g_fightProgress;

		void Initialize();
		void Interactions();
	}
}
