#pragma once

#include "Common.h"

namespace Toy2
{
	namespace AlleysAndGullies
	{
		extern int32_t g_hitFlashTimer;
		extern int32_t g_lastBossPhase;
		extern int32_t g_bossState;
		extern int32_t g_tintBlink;

		void Initialize();
		void Interactions();
	}
}
