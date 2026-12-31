#include "Toy2/Weather.h"
#include "Toy2/Toy2.h"
#include "Toy2/Levels.h"
#include "Toy2/Collision.h"
#include "Nu3D/Camera.h"
#include "Renderer/Renderer.h"
#include "Random.h"

namespace Toy2
{
	namespace Weather
	{
		// GLOBAL: TOY2 0x00557708
		int32_t g_spawnAccumulator;

		// GLOBAL: TOY2 0x0054F08C
		Drop* g_drops;

		// GLOBAL: TOY2 0x00557AA4
		int32_t g_weatherSpriteSheet;

		// FUNCTION: TOY2 0x0044ED60 [MATCHED]
		void Init()
		{
			g_drops = (Drop*)Levels::g_levelLoadArena;
			Levels::g_levelLoadArena += 64 * sizeof(Drop);

			for (int32_t i = 0; i < 64; i++)
				g_drops[i].floorY = 0;
		}

		// FUNCTION: TOY2 0x0044ED90 [MATCHED]
		void StepPrecipitation(int32_t spawnRate, int32_t fallSpeed, int32_t particleType)
		{
			if (g_drops)
			{
				if (g_buzzActor.gravityVel > 1024)
					fallSpeed += 2 * g_buzzActor.gravityVel;

				// the drops that are not used are collected in the scratch memory, 8 at most
				uint32_t* freeDrops = Collision::g_mathScratch.weather.freeDrops;
				int32_t freeCount = 0;

				for (int32_t i = 0; i < 64; i++)
				{
					if (g_drops[i].floorY)
					{
						g_drops[i].pos.y += fallSpeed * (int32_t)Renderer::g_frameDelta;

						// the drop hit the floor
						if (g_drops[i].pos.y > g_drops[i].floorY)
							g_drops[i].floorY = 0;
					}
					else if (freeCount < 8)
					{
						freeDrops[freeCount] = i;
						++freeCount;
					}
				}

				g_weatherSpriteSheet = particleType;
				g_spawnAccumulator += spawnRate * (int32_t)Renderer::g_frameDelta;

				while (g_spawnAccumulator > 255)
				{
					if (freeCount <= 0)
						return;

					--freeCount;

					int32_t angle = 8 * *g_randDatBufferPtr++ - 1024;
					int32_t radius = *g_randDatBufferPtr++ + Numerics::g_sinCosLUT[(3 * Nu3D::Camera::g_cameraAngles.x + 1024) & 0xFFF] / 512;

					// the drop is spawned in a ring around the camera, above it
					g_drops[freeDrops[freeCount]].pos.x = Collision::g_mathScratch.cameraPos.x + 32 * (*g_randDatBufferPtr++ - 128)
						- ((radius * Numerics::g_sinCosLUT[(angle + Nu3D::Camera::g_cameraAngles.y) & 0xFFF]) >> 5);
					g_drops[freeDrops[freeCount]].pos.y = Collision::g_mathScratch.cameraPos.y - 81920;
					g_drops[freeDrops[freeCount]].pos.z = Collision::g_mathScratch.cameraPos.z + 32 * (*g_randDatBufferPtr++ - 128)
						+ ((radius * Numerics::g_sinCosLUT[(angle + Nu3D::Camera::g_cameraAngles.y + 1024) & 0xFFF]) >> 5);

					// the sector 3 has a floor for the drops
					if (g_curSectorCopy1 != 3)
						g_drops[freeDrops[freeCount]].floorY = 0;
					else
						g_drops[freeDrops[freeCount]].floorY = 63500;

					if (g_drops[freeDrops[freeCount]].floorY > g_drops[freeDrops[freeCount]].pos.y + 147456)
						g_drops[freeDrops[freeCount]].floorY = g_drops[freeDrops[freeCount]].pos.y + 147456;

					if (g_drops[freeDrops[freeCount]].floorY == 0)
						--g_drops[freeDrops[freeCount]].floorY;
					else if (g_drops[freeDrops[freeCount]].floorY == 0x80000000)
						g_drops[freeDrops[freeCount]].floorY = 0;

					g_spawnAccumulator -= 256;
				}
			}
		}
	}
}