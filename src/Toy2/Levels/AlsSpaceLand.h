#pragma once

#include "Common.h"

namespace Toy2
{
	namespace AlsSpaceLand
	{
		extern int32_t g_tintBlink;
		extern int32_t g_lastBossPhase;
		extern int32_t g_hitFlashTimer;
		extern int32_t g_bossState;
		extern int32_t g_unk52FB7C;
		extern int32_t g_unk52FB9C;

		void Initialize();
		void Interactions();
	}
}
