#pragma once

#include "Common.h"

namespace Toy2
{
	namespace TarmacTrouble
	{
		extern int32_t g_tintBlink;
		extern int32_t g_lastBossPhase;
		extern int32_t g_hitFlashTimer;
		extern int32_t g_bossState;
		extern int32_t g_unk52FFE8;

		void Initialize();
		void Interactions();
	}
}
