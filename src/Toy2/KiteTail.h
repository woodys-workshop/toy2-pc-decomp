#pragma once

#include "Common.h"
#include "Numerics.h"

namespace Toy2
{
	namespace KiteTail
	{
		void Draw();
		void Init(Vector3I* anchor, int32_t pointCount, int32_t spacing, int32_t slot, int32_t gravity);
		void Activate(int32_t slot);
		void Deactivate(int32_t slot);
		void Simulate(Vector3I* anchor, int32_t slot);
	}
}
