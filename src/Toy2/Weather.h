#pragma once

#include "Common.h"
#include "Numerics.h"

namespace Toy2
{
	namespace Weather
	{
		struct Drop
		{
			Vector3I pos;
			int32_t floorY; // 0 when the drop is not used
		};

		void Init();
		void StepPrecipitation(int32_t spawnRate, int32_t fallSpeed, int32_t particleType);

		extern int32_t g_spawnAccumulator;
		extern Drop* g_drops;
		extern int32_t g_weatherSpriteSheet;

		STATIC_ASSERT(sizeof(Drop) == 0x10);
	}
}