#pragma once

#include "Common.h"

namespace Toy2
{
	namespace AlsToyBarn
	{
		extern int32_t g_bossState;
		extern int32_t g_unk52FA20;
		extern int32_t g_lastBossPhase;
		extern int32_t g_hitFlashTimer;

		void Initialize();
		void Interactions();
	}
}
