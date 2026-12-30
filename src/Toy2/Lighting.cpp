#include "Toy2/Lighting.h"
#include "Toy2/Toy2.h"
#include "Renderer/Renderer.h"

#include <string.h>

namespace Toy2
{
	namespace Lighting
	{
		// GLOBAL: TOY2 0x00830D60
		DynamicLight g_dynamicLights[8];

		// GLOBAL: TOY2 0x00830D54
		int32_t g_lightLerpProgress;

		// GLOBAL: TOY2 0x00830D3C
		int32_t g_activeLightIdx;

		// GLOBAL: TOY2 0x00503890
		LevelLightDef g_levelLightDefs[15] = {
			{ { 0x400, -0x400, 0x400 }, 0x960, 0x908060 }, { { 0x400, -0x400, 0x400 }, 0x960, 0xA02000 }, { { 0x0, -0x400, 0x0 }, 0x960, 0xC0C000 },
			{ { 0x200, -0x400, 0x200 }, 0x960, 0x204080 }, { { 0x200, -0x400, 0x200 }, 0x960, 0x204060 }, { { 0x400, -0x400, 0x400 }, 0x960, 0xA02000 },
			{ { 0x400, -0x400, 0x400 }, 0x960, 0x608090 }, { { 0x400, -0x400, 0x400 }, 0x960, 0x608090 }, { { 0x400, -0x400, 0x400 }, 0x960, 0x608090 },
			{ { 0x400, -0x400, 0x400 }, 0x960, 0x204080 }, { { 0x0, -0x400, -0x400 }, 0x960, 0x204080 },  { { 0x400, -0x400, 0x400 }, 0x960, 0x204080 },
			{ { 0x400, -0x400, 0x400 }, 0x960, 0x908060 }, { { 0x200, -0x400, 0x200 }, 0x960, 0x204080 }, { { 0x400, -0x400, 0x400 }, 0x960, 0x406080 },
		};

		// FUNCTION: TOY2 0x0049EE50
		void SpawnLight(int32_t x, int32_t y, int32_t z, int32_t color, int32_t lifetime, int32_t groupId)
		{
			// never set when no light has a lifetime below the maximum, the original then indexes with whatever is in x's stack slot
			int32_t nextId;
			int32_t minLifetime = 0x7FFFFFFF;

			for (int32_t idx = 2; idx < 6; idx++)
			{
				if (g_dynamicLights[idx].lifetime < minLifetime)
				{
					minLifetime = g_dynamicLights[idx].lifetime;
					nextId = idx;
				}
			}

			g_dynamicLights[nextId].pos.x = x;
			g_dynamicLights[nextId].pos.y = y;
			g_dynamicLights[nextId].pos.z = z;
			g_dynamicLights[nextId].colorB = (uint8_t)color;
			g_dynamicLights[nextId].colorG = (uint8_t)(color >> 8);
			g_dynamicLights[nextId].colorR = (uint8_t)(color >> 16);
			g_dynamicLights[nextId].groupId = groupId;
			g_dynamicLights[nextId].lifetime = lifetime;
		}

		// FUNCTION: TOY2 0x0049EEE0
		void UpdateBuzzLight()
		{
			int32_t buzzX = g_buzzActor.transform.pos.x;
			int32_t buzzLightY = g_buzzActor.transform.pos.y - 0x2000;
			int32_t buzzZ = g_buzzActor.transform.pos.z;

			g_dynamicLights[0].pos.x = buzzX + 16 * LEVEL_LIGHTS[g_levelFileIndex].offset.x;
			g_dynamicLights[0].pos.y = buzzLightY + 16 * LEVEL_LIGHTS[g_levelFileIndex].offset.y;
			g_dynamicLights[0].pos.z = buzzZ + 16 * LEVEL_LIGHTS[g_levelFileIndex].offset.z;

			int32_t closestDistance;
			int32_t closestIdx;

			// light 1 is the persistent one, the others are timed lights, find the one closest to Buzz
			if (g_dynamicLights[1].lifetime)
			{
				int32_t dx = (g_dynamicLights[1].pos.x - buzzX) >> 8;
				int32_t dy = (g_dynamicLights[1].pos.y - buzzLightY) >> 8;
				int32_t dz = (g_dynamicLights[1].pos.z - buzzZ) >> 8;

				closestIdx = 1;
				closestDistance = dx * dx + dy * dy + dz * dz;
			}
			else
			{
				closestDistance = 0x7FFFFFFF;
				closestIdx = 0;
			}

			for (int32_t lightIdx = 2; lightIdx < 6; lightIdx++)
			{
				if (g_dynamicLights[lightIdx].lifetime > 0)
				{
					g_dynamicLights[lightIdx].lifetime -= Renderer::g_frameDelta;

					if (g_dynamicLights[lightIdx].lifetime <= 0)
					{
						g_dynamicLights[lightIdx].lifetime = 0;
					}
					else
					{
						int32_t dx = (g_dynamicLights[lightIdx].pos.x - buzzX) >> 8;
						int32_t dy = (g_dynamicLights[lightIdx].pos.y - buzzLightY) >> 8;
						int32_t dz = (g_dynamicLights[lightIdx].pos.z - buzzZ) >> 8;

						if (dx * dx + dy * dy + dz * dz > 0x8000)
						{
							g_dynamicLights[lightIdx].lifetime = 0;
						}
						else if (dx * dx + dy * dy + dz * dz < closestDistance)
						{
							closestDistance = dx * dx + dy * dy + dz * dz;
							closestIdx = lightIdx;
						}
					}
				}
			}

			// a different light took over, blend towards it using slot 6 as the target
			if (g_dynamicLights[g_activeLightIdx].groupId != g_dynamicLights[closestIdx].groupId)
			{
				g_dynamicLights[6].pos.x = g_dynamicLights[g_activeLightIdx].pos.x
					+ g_lightLerpProgress
					* (g_dynamicLights[6].pos.x - g_dynamicLights[g_activeLightIdx].pos.x) / 64;

				g_dynamicLights[6].pos.y = g_dynamicLights[g_activeLightIdx].pos.y
					+ g_lightLerpProgress
					* (g_dynamicLights[6].pos.y - g_dynamicLights[g_activeLightIdx].pos.y) / 64;

				g_dynamicLights[6].pos.z = g_dynamicLights[g_activeLightIdx].pos.z
					+ g_lightLerpProgress
					* (g_dynamicLights[6].pos.z - g_dynamicLights[g_activeLightIdx].pos.z) / 64;

				g_dynamicLights[6].colorR = g_dynamicLights[g_activeLightIdx].colorR
					+ g_lightLerpProgress
					* (g_dynamicLights[6].colorR - g_dynamicLights[g_activeLightIdx].colorR) / 64;

				g_dynamicLights[6].colorG = g_dynamicLights[g_activeLightIdx].colorG
					+ g_lightLerpProgress
					* (g_dynamicLights[6].colorG - g_dynamicLights[g_activeLightIdx].colorG) / 64;

				g_dynamicLights[6].colorB = g_dynamicLights[g_activeLightIdx].colorB
					+ g_lightLerpProgress
					* (g_dynamicLights[6].colorB - g_dynamicLights[g_activeLightIdx].colorB) / 64;

				g_activeLightIdx = closestIdx;

				if (closestIdx <= 1)
					g_lightLerpProgress = 64;
				else
					g_lightLerpProgress = 0;
			}

			int32_t x;
			int32_t y;
			int32_t z;

			int32_t colorR;
			int32_t colorG;
			int32_t colorB;

			if (g_lightLerpProgress)
			{
				x = g_dynamicLights[g_activeLightIdx].pos.x + g_lightLerpProgress * (g_dynamicLights[6].pos.x - g_dynamicLights[g_activeLightIdx].pos.x) / 64;
				y = g_dynamicLights[g_activeLightIdx].pos.y + g_lightLerpProgress * (g_dynamicLights[6].pos.y - g_dynamicLights[g_activeLightIdx].pos.y) / 64;
				z = g_dynamicLights[g_activeLightIdx].pos.z + g_lightLerpProgress * (g_dynamicLights[6].pos.z - g_dynamicLights[g_activeLightIdx].pos.z) / 64;

				colorR = g_dynamicLights[g_activeLightIdx].colorR
					+ g_lightLerpProgress
					* (g_dynamicLights[6].colorR - g_dynamicLights[g_activeLightIdx].colorR) / 64;

				colorG = g_dynamicLights[g_activeLightIdx].colorG
					+ g_lightLerpProgress
					* (g_dynamicLights[6].colorG - g_dynamicLights[g_activeLightIdx].colorG) / 64;

				colorB = g_dynamicLights[g_activeLightIdx].colorB
					+ g_lightLerpProgress
					* (g_dynamicLights[6].colorB - g_dynamicLights[g_activeLightIdx].colorB) / 64;

				g_lightLerpProgress -= Renderer::g_frameDelta;

				if (g_lightLerpProgress <= 0)
					g_lightLerpProgress = 0;
			}
			else
			{
				x = g_dynamicLights[g_activeLightIdx].pos.x;
				y = g_dynamicLights[g_activeLightIdx].pos.y;
				z = g_dynamicLights[g_activeLightIdx].pos.z;

				colorR = g_dynamicLights[g_activeLightIdx].colorR;
				colorG = g_dynamicLights[g_activeLightIdx].colorG;
				colorB = g_dynamicLights[g_activeLightIdx].colorB;
			}

			int32_t dirX = (x - buzzX) >> 8;
			int32_t dirY = (y - buzzLightY) >> 8;
			int32_t dirZ = (z - buzzZ) >> 8;

			int32_t distanceSquared = dirX * dirX + dirY * dirY + dirZ * dirZ;

			if (distanceSquared > 0x10000)
				distanceSquared = 0x10000;

			g_buzzActor.lightDirection.x = dirX;
			g_buzzActor.lightDirection.y = dirY;
			g_buzzActor.lightDirection.z = dirZ;

			colorR = (colorR * (0x10000 - distanceSquared)) >> 16;
			colorG = (colorG * (0x10000 - distanceSquared)) >> 16;
			colorB = (colorB * (0x10000 - distanceSquared)) >> 16;

			g_buzzActor.lightColor.value = colorR + ((colorG + (colorB << 8)) << 8);
		}

		// FUNCTION: TOY2 0x0049F350
		void InitBuzzLight()
		{
			memset(g_dynamicLights, 0, sizeof(g_dynamicLights));

			int32_t packedColor = LEVEL_LIGHTS[g_levelFileIndex].packedColor;

			g_lightLerpProgress = 0;

			g_dynamicLights[0].colorR = (uint8_t)(packedColor >> 16);
			g_dynamicLights[0].colorG = (uint8_t)(packedColor >> 8);
			g_dynamicLights[0].colorB = (uint8_t)LEVEL_LIGHTS[g_levelFileIndex].packedColor;

			g_activeLightIdx = 0;
			g_dynamicLights[0].groupId = 0;
			g_buzzActor.unusedLightParam = 2400;

			UpdateBuzzLight();
		}
	}
}
