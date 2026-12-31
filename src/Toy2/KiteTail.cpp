#include "Toy2/KiteTail.h"
#include "Toy2/Collision.h"
#include "Toy2/Levels.h"
#include "Nu3D/Math.h"
#include "Renderer/Renderer.h"
#include "Renderer/Sprite.h"
#include "Renderer/SpriteSheets.h"
#include "NGNLoader/NGNLoader.h"

#include <stdlib.h>

namespace Toy2
{
	namespace KiteTail
	{
		enum RopeFlags
		{
			ROPE_ACTIVE = 0x1
		};

		// the velocity of one rope point, the last word is set when the point hit the floor of the arena
		struct RopeVelocity
		{
			int16_t x;
			int16_t y;
			int16_t z;
			int16_t grounded;
		};

		// one rope of the kite tail, allocated from the level load arena by Init
		struct Rope
		{
			Vector3IPSX points[64];
			RopeVelocity velocities[64];
			int32_t pointCount;
			int32_t spacing;
			int32_t gravity;
			uint8_t flags;
		};

		STATIC_ASSERT(sizeof(Rope) == 0x610);

		// GLOBAL: TOY2 0x00559C20
		Rope* g_ropes[8];

		// FUNCTION: TOY2 0x0044EB90 [MATCHED]
		void Draw()
		{
			Vector2F uvBottomRight;
			Vector2F uvTopLeft;
			Vector3F position;
			Vector3IPSX delta;
			RGBA color;

			int32_t bitmapWidth = 255;
			int32_t bitmapHeight = 255;

			for (int32_t slot = 0; slot < 8; slot++)
			{
				if (g_ropes[slot] && (g_ropes[slot]->flags & ROPE_ACTIVE) != 0)
				{
					Vector3IPSX* point = g_ropes[slot]->points;

					for (int32_t i = 0; i < g_ropes[slot]->pointCount - 1; i++)
					{
						delta.x = point[1].x - point[0].x;
						delta.y = point[1].y - point[0].y;
						delta.z = point[1].z - point[0].z;
						Renderer::Sprite::QueueSegment(point, &delta, 128 - 4 * i, 0, 0);

						++point;
					}

					Renderer::SpriteSheet* sheet = Renderer::g_spriteSheets[51];
					int32_t texDataIndex = NGNLoader::GetTextureDataIndex(sheet->texIndex);

					if (texDataIndex)
						NGNLoader::RetrieveTextureData(texDataIndex, (uint32_t*)&bitmapWidth, (uint32_t*)&bitmapHeight, 0, 0, 0);

					uvTopLeft.x = (float)sheet->tiles[0].x / (float)bitmapWidth;
					uvTopLeft.y = (float)sheet->tiles[0].y / (float)bitmapHeight;
					uvBottomRight.x = ((float)sheet->tileWidth + (float)sheet->tiles[0].x) / (float)bitmapWidth;
					uvBottomRight.y = ((float)sheet->tileHeight + (float)sheet->tiles[0].y) / (float)bitmapHeight;

					point = g_ropes[slot]->points;

					for (int32_t j = 0; j < g_ropes[slot]->pointCount; j++)
					{
						position.x = point->x >> 5;
						position.y = point->y >> 5;
						position.z = point->z >> 5;

						color.value = 0xFFFFFFFF;

						Renderer::Sprite::QueueQuadSprite(
							&position,
							0,
							140.0,
							140.0,
							&uvTopLeft,
							&uvBottomRight,
							texDataIndex,
							color,
							Renderer::RENDER_ZWRITE | Renderer::RENDER_CULL_NONE | Renderer::RENDER_ALPHA_DEFAULT);

						++point;
					}
				}
			}
		}

		// FUNCTION: TOY2 0x0044E620 [MATCHED]
		void Init(Vector3I* anchor, int32_t pointCount, int32_t spacing, int32_t slot, int32_t gravity)
		{
			g_ropes[slot] = (Rope*)Levels::g_levelLoadArena;
			Levels::g_levelLoadArena += sizeof(Rope);

			g_ropes[slot]->pointCount = pointCount;
			g_ropes[slot]->spacing = spacing;
			g_ropes[slot]->gravity = gravity;

			Vector3IPSX* point = g_ropes[slot]->points;
			RopeVelocity* velocity = g_ropes[slot]->velocities;

			for (int32_t i = 0; i < pointCount; i++)
			{
				point->x = anchor->x;
				point->y = anchor->y + i * spacing;
				point->z = anchor->z;

				velocity->x = 0;
				velocity->y = 0;
				velocity->z = 0;
				velocity->grounded = 0;

				++point;
				++velocity;
			}
		}

		// FUNCTION: TOY2 0x0044E6D0 [MATCHED]
		void Activate(int32_t slot) { g_ropes[slot]->flags |= ROPE_ACTIVE; }

		// FUNCTION: TOY2 0x0044E6F0 [MATCHED]
		void Deactivate(int32_t slot) { g_ropes[slot]->flags &= ~ROPE_ACTIVE; }

		// FUNCTION: TOY2 0x0044E710 [MATCHED]
		void Simulate(Vector3I* anchor, int32_t slot)
		{
			Rope* rope = g_ropes[slot];

			rope->points[0].x = anchor->x;
			rope->points[0].y = anchor->y;
			rope->points[0].z = anchor->z;

			int32_t spacing = g_ropes[slot]->spacing;
			int32_t gravity = g_ropes[slot]->gravity;

			Vector3IPSX* point = &g_ropes[slot]->points[1];
			RopeVelocity* velocity = &g_ropes[slot]->velocities[1];
			Vector3IPSX* target = Collision::g_mathScratch.ropeTargets;

			int32_t i;

			// Integrate points before constraining their positions in the shared scratch.
			for (i = 1; i < g_ropes[slot]->pointCount; i++)
			{
				Vector3I* segment = target;

				point->x += velocity->x;
				point->y += velocity->y;
				point->z += velocity->z;

				segment->x = (point->x - point[-1].x) >> 3;
				segment->y = (point->y - point[-1].y) >> 3;
				segment->z = (point->z - point[-1].z) >> 3;

				Nu3D::Math::NormalizeToFixedPoint(segment, segment);

				segment->x = point[-1].x + ((spacing * segment->x) >> 12);
				segment->y = point[-1].y + ((spacing * segment->y) >> 12);
				segment->z = point[-1].z + ((spacing * segment->z) >> 12);

				++velocity;
				++target;
				++point;
			}

			// Both neighbours contribute before any constrained position is published.
			point = &g_ropes[slot]->points[1];
			velocity = &g_ropes[slot]->velocities[1];
			target = Collision::g_mathScratch.ropeTargets;

			for (i = 1; i < g_ropes[slot]->pointCount - 1; i++)
			{
				velocity->x = 30 * velocity->x / 32 + ((target->x - point->x) >> 4) + ((point[1].x - target[1].x) >> 5);
				velocity->y = 30 * velocity->y / 32 + ((target->y - point->y) >> 4) + ((point[1].y - target[1].y) >> 5) + gravity * Renderer::g_frameDelta;
				velocity->z = 30 * velocity->z / 32 + ((target->z - point->z) >> 4) + ((point[1].z - target[1].z) >> 5);

				++velocity;
				++point;
				++target;
			}

			velocity->x = 30 * velocity->x / 32 + ((target->x - point->x) >> 4);
			velocity->y = 30 * velocity->y / 32 + ((target->y - point->y) >> 4) + gravity * Renderer::g_frameDelta;
			velocity->z = 30 * velocity->z / 32 + ((target->z - point->z) >> 4);

			point = &g_ropes[slot]->points[1];
			velocity = &g_ropes[slot]->velocities[1];
			target = Collision::g_mathScratch.ropeTargets;

			Vector3IPSX dist;

			for (i = 1; i < g_ropes[slot]->pointCount; i++)
			{
				if ((uint32_t)(target->x - 118212) < 0x1558C && (uint32_t)(target->z - 183960) < 0x1FC38 && target->y >= -467398)
				{
					if ((uint32_t)(target->x - 117188) < 0x14D8C && (uint32_t)(target->z - 182936) < 0x1F438)
					{
						target->y = -467654;
						velocity->grounded = 1;
					}
					else
					{
						dist.x = abs(target->x - 118212);

						if (abs(target->x - 205648) < dist.x)
							dist.x = -abs(target->x - 205648);

						dist.z = abs(target->z - 183960);

						if (abs(target->z - 314064) < dist.z)
							dist.z = -abs(target->z - 314064);

						dist.y = target->y + 467398;
						velocity->grounded = 0;

						if (abs(dist.x) < dist.y)
						{
							if (abs(dist.x) < abs(dist.z))
								target->x = dist.x > 0 ? 117956 : 205904;
							else
								target->z = dist.z > 0 ? 183704 : 314320;

							velocity->y += (-6 * gravity * (int32_t)Renderer::g_frameDelta) / 4;
						}
						else if (abs(dist.z) < dist.y)
						{
							target->z = dist.z > 0 ? 183704 : 314320;
							velocity->y += (-6 * gravity * (int32_t)Renderer::g_frameDelta) / 4;
						}
						else
						{
							target->y = -467654;
							velocity->grounded = 1;
						}
					}
				}

				point->x = target->x;
				point->y = target->y;
				point->z = target->z;

				++target;
				++velocity;
				++point;
			}
		}
	}
}
