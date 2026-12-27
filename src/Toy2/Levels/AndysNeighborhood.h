#pragma once

#include "Common.h"

namespace Toy2
{
	namespace AndysNeighborhood
	{
		extern int32_t g_zKiteFlash;
		extern int32_t g_unk52F65C;
		extern int32_t g_zKiteState;
		extern int32_t g_zKiteFlashTimer;
		extern int32_t g_zKitePhase;
		extern int32_t g_zKiteYawPhase;
		extern int32_t g_zKiteRollPhase;

		void Initialize();
		void Interactions();
	}
}
