#pragma once

#include "Common.h"

namespace Toy2
{
	namespace ConstructionYard
	{
		extern int32_t g_unk4F1CCC[4];
		extern int32_t g_unk4F1CDC[4];
		extern int32_t g_unk4F1CEC[4];
		extern int32_t g_unk4F1CFC[4];
		extern int32_t g_tintBlink;
		extern int32_t g_bossCell;
		extern int32_t g_bossState;
		extern int32_t g_hitFlashTimer;
		extern int32_t g_lastBossPhase;

		void Initialize();
		void Interactions();
	}
}
