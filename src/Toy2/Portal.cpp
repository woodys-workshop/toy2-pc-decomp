#include "Toy2/Portal.h"
#include "Toy2/Toy2.h"
#include "Toy2/Levels.h"
#include "Toy2/Sector.h"
#include "Toy2/Collision.h"
#include "Nu3D/Camera.h"
#include "Nu3D/Math.h"
#include "Renderer/Shadows.h"

#include <stdlib.h>

namespace Toy2
{
	namespace Portal
	{
		// the screen rectangles of the portals to the backdrop sector
		// GLOBAL: TOY2 0x00557BB0
		BackdropRect g_backdropRects[12];

		// FUNCTION: TOY2 0x0043F3D0
		void FloodVisibility(Toy2::Levels::PortalEntry* a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6)
		{
			PointI16* screen = Collision::g_mathScratch.portal.screen;
			Vector3IPSX* view0 = &Collision::g_mathScratch.portal.view[0];
			Vector3IPSX* view1 = &Collision::g_mathScratch.portal.view[1];
			Vector3IPSX* view2 = &Collision::g_mathScratch.portal.view[2];
			Vector3IPSX* view3 = &Collision::g_mathScratch.portal.view[3];

			Levels::PortalEntry* portal = a1;
			uint8_t recordIdx = a1->recordIdx;

			while (recordIdx != 0xFF)
			{
				Levels::PortalQuad* quad = (Levels::PortalQuad*)Levels::g_recordData[recordIdx];

				if (quad && Levels::g_datContents[portal->categoryIdx].visibility < a6)
				{
					// ProjectQuad and WorldToView never write these, on the PSX the GTE did
					int32_t unused;
					int32_t flags;

					Nu3D::Camera::ProjectQuad(
						(Vector3I16PSX*)&quad->p0x,
						(Vector3I16PSX*)&quad->p1x,
						(Vector3I16PSX*)&quad->p3x,
						(Vector3I16PSX*)&quad->p2x,
						(int32_t*)&screen[0],
						(int32_t*)&screen[1],
						(int32_t*)&screen[2],
						(int32_t*)&screen[3],
						&unused,
						&flags);

#ifdef APPLY_FIXES
					// $TODO: the original tests an uninitialised stack slot here, read it out of the running original
					flags = 0;
#endif

					// is any corner of the quad inside of the rectangle that is visible through the portal
					if ((screen[0].x <= a3 || screen[1].x <= a3 || screen[2].x <= a3 || screen[3].x <= a3)
						&& (screen[0].x >= a2 || screen[1].x >= a2 || screen[2].x >= a2 || screen[3].x >= a2)
						&& (screen[0].y <= a5 || screen[1].y <= a5 || screen[2].y <= a5 || screen[3].y <= a5)
						&& (screen[0].y >= a4 || screen[1].y >= a4 || screen[2].y >= a4 || screen[3].y >= a4))
					{
						int32_t clipCount = 0;

						if ((flags & 0x20000) != 0 && (g_levelFileIndex != 7 || portal->categoryIdx != 15))
						{
							Levels::g_datContents[portal->categoryIdx].unkByte2 = 1;

							Nu3D::Camera::WorldToView((Vector3I16PSX*)&quad->p0x, view0, &flags);
							Nu3D::Camera::WorldToView((Vector3I16PSX*)&quad->p1x, view1, &flags);
							Nu3D::Camera::WorldToView((Vector3I16PSX*)&quad->p2x, view2, &flags);
							Nu3D::Camera::WorldToView((Vector3I16PSX*)&quad->p3x, view3, &flags);

							int32_t z3 = view3->z;
							int32_t z0;
							int32_t clipX;
							int32_t clipY;

							// every corner is projected, a corner behind the camera is moved along the edges to the corners that are in front of it
							if (view0->z <= 10)
							{
								z0 = view0->z;

								if (view0->z < 0)
									clipCount = 8;

								if (view1->z <= 10 || view1->z <= view3->z)
								{
									if (view3->z <= 10)
									{
										clipX = view0->x;
										clipY = view0->y;
									}
									else
									{
										clipX = view3->x + (view3->z * (view0->x - view3->x)) / (view3->z - view0->z);
										clipY = view3->y + (view3->z * (view0->y - view3->y)) / (view3->z - view0->z);
									}
								}
								else
								{
									clipX = view1->x + (view1->z * (view0->x - view1->x)) / (view1->z - view0->z);
									clipY = view1->y + (view1->z * (view0->y - view1->y)) / (view1->z - view0->z);
								}

								if (abs(clipX) < 512 || abs(clipY) < 512)
									++clipCount;

								screen[0].x = clipX >= 0 ? 512 : 0;
								screen[0].y = clipY >= 0 ? 512 : 0;
							}
							else
							{
								z0 = view0->z;
								screen[0].x = (160 * view0->x) / view0->z + 256;
								screen[0].y = (160 * view0->y) / view0->z + 128;
							}

							int32_t y2 = view2->y;

							if (view1->z <= 10)
							{
								if (view1->z < 0)
									clipCount += 8;

								if (view2->z <= 10 || view2->z <= z0)
								{
									if (z0 <= 10)
									{
										clipX = view1->x;
										clipY = view1->y;
									}
									else
									{
										clipX = view0->x + (z0 * (view1->x - view0->x)) / (z0 - view1->z);
										y2 = view2->y;
										clipY = view0->y + (z0 * (view1->y - view0->y)) / (z0 - view1->z);
									}
								}
								else
								{
									clipX = view2->x + (view2->z * (view1->x - view2->x)) / (view2->z - view1->z);
									y2 = view2->y;
									clipY = view2->y + (view2->z * (view1->y - view2->y)) / (view2->z - view1->z);
								}

								if (abs(clipX) < 512 || abs(clipY) < 512)
									++clipCount;

								z3 = view3->z;
								screen[1].x = clipX >= 0 ? 512 : 0;
								screen[1].y = clipY >= 0 ? 512 : 0;
							}
							else
							{
								screen[1].x = (160 * view1->x) / view1->z + 256;
								screen[1].y = (160 * view1->y) / view1->z + 128;
							}

							if (view2->z <= 10)
							{
								if (view2->z < 0)
									clipCount += 8;

								if (z3 <= 10 || z3 <= view1->z)
								{
									if (view1->z <= 10)
									{
										clipX = view2->x;
										clipY = y2;
									}
									else
									{
										clipX = view1->x + (view1->z * (view2->x - view1->x)) / (view1->z - view2->z);
										clipY = view1->y + (view1->z * (y2 - view1->y)) / (view1->z - view2->z);
									}
								}
								else
								{
									clipX = view3->x + (view3->z * (view2->x - view3->x)) / (view3->z - view2->z);
									clipY = view3->y + (view3->z * (y2 - view3->y)) / (view3->z - view2->z);
								}

								if (abs(clipX) < 512 || abs(clipY) < 512)
									++clipCount;

								z3 = view3->z;
								screen[3].x = (clipX >= 0 ? 0 : 0xFE00) + 512;
								screen[3].y = clipY >= 0 ? 512 : 0;
							}
							else
							{
								screen[3].x = (160 * view2->x) / view2->z + 256;
								screen[3].y = (160 * y2) / view2->z + 128;
							}

							if (view3->z <= 10)
							{
								if (z3 < 0)
									clipCount += 8;

								if (z0 <= 10 || z0 <= view2->z)
								{
									if (view2->z <= 10)
									{
										clipX = view3->x;
										clipY = view3->y;
									}
									else
									{
										clipX = view2->x + (view2->z * (view3->x - view2->x)) / (view2->z - z3);
										clipY = y2 + (view2->z * (view3->y - y2)) / (view2->z - z3);
									}
								}
								else
								{
									clipX = view0->x + (z0 * (view3->x - view0->x)) / (z0 - z3);
									clipY = view0->y + (z0 * (view3->y - view0->y)) / (z0 - z3);
								}

								if (abs(clipX) < 512 || abs(clipY) < 512)
									++clipCount;

								screen[2].x = clipX >= 0 ? 512 : 0;
								screen[2].y = clipY >= 0 ? 512 : 0;
							}
							else
							{
								screen[2].x = (160 * view3->x) / z3 + 256;
								screen[2].y = (160 * view3->y) / z3 + 128;
							}

							portal = a1;
						}

						if (Nu3D::Math::Cross2D(screen[0], screen[1], screen[2]) >= 0 || Nu3D::Math::Cross2D(screen[1], screen[3], screen[2]) >= 0
							|| clipCount > 0)
						{
							if (clipCount >= 32)
							{
								Levels::g_datContents[portal->categoryIdx].visibility = 0;
							}
							else
							{
								Levels::g_datContents[portal->categoryIdx].visibility = a6;
								Levels::g_datContents[portal->categoryIdx].unkByte3 = portal->recordIdx;

								if ((clipCount & 3) != 0)
								{
									Levels::g_datContents[portal->categoryIdx].unkShort1 = a2;
									Levels::g_datContents[portal->categoryIdx].unkShort2 = a4;
									Levels::g_datContents[portal->categoryIdx].unkShort3 = a3;
									Levels::g_datContents[portal->categoryIdx].unkShort4 = a5;
								}
								else
								{
									// the rectangle that holds all the corners, clamped to the rectangle of the portal before
									int32_t minX = screen[0].x;
									int32_t minY = screen[0].y;

									if (screen[0].x > screen[1].x)
										minX = screen[1].x;

									if (minX > screen[2].x)
										minX = screen[2].x;

									if (minX > screen[3].x)
										minX = screen[3].x;

									int32_t maxX = screen[1].x;

									if (screen[0].x >= screen[1].x)
										maxX = screen[0].x;

									if (maxX < screen[2].x)
										maxX = screen[2].x;

									if (maxX < screen[3].x)
										maxX = screen[3].x;

									int32_t maxY = screen[1].y;

									if (screen[0].y > screen[1].y)
										minY = screen[1].y;

									if (minY > screen[2].y)
										minY = screen[2].y;

									if (minY > screen[3].y)
										minY = screen[3].y;

									if (screen[0].y >= screen[1].y)
										maxY = screen[0].y;

									if (maxY < screen[2].y)
										maxY = screen[2].y;

									if (maxY < screen[3].y)
										maxY = screen[3].y;

									if (minX >= a2)
										Levels::g_datContents[portal->categoryIdx].unkShort1 = minX;
									else
										Levels::g_datContents[portal->categoryIdx].unkShort1 = a2;

									if (minY >= a4)
										Levels::g_datContents[portal->categoryIdx].unkShort2 = minY;
									else
										Levels::g_datContents[portal->categoryIdx].unkShort2 = a4;

									if (maxX <= a3)
										Levels::g_datContents[portal->categoryIdx].unkShort3 = maxX;
									else
										Levels::g_datContents[portal->categoryIdx].unkShort3 = a3;

									if (maxY <= a5)
										Levels::g_datContents[portal->categoryIdx].unkShort4 = maxY;
									else
										Levels::g_datContents[portal->categoryIdx].unkShort4 = a5;
								}

								if (portal->categoryIdx == 15 && g_hasBackdrop && Sector::g_unk54DD74 < 12)
								{
									int32_t rectIdx = Sector::g_unk54DD74;

									*(uint8_t*)&Renderer::Shadows::g_unusedShadowVar = 0;

									g_backdropRects[rectIdx].x0 = Levels::g_datContents[portal->categoryIdx].unkShort1;
									g_backdropRects[rectIdx].x1 = Levels::g_datContents[portal->categoryIdx].unkShort3;
									g_backdropRects[rectIdx].y0 = Levels::g_datContents[portal->categoryIdx].unkShort2;

									int32_t categoryIdx = portal->categoryIdx;

									Sector::g_unk54DD74 = rectIdx + 1;
									g_backdropRects[rectIdx].y1 = Levels::g_datContents[categoryIdx].unkShort4;
								}
								else
								{
									int32_t categoryIdx = portal->categoryIdx;

									FloodVisibility(
										Levels::g_portalEntries[categoryIdx].entries,
										Levels::g_datContents[categoryIdx].unkShort1,
										Levels::g_datContents[categoryIdx].unkShort3,
										Levels::g_datContents[categoryIdx].unkShort2,
										Levels::g_datContents[categoryIdx].unkShort4,
										a6 - 1);
								}
							}
						}
					}
					else
					{
						Levels::g_datContents[portal->categoryIdx].visibility = 0;
					}
				}

				recordIdx = portal[1].recordIdx;
				a1 = ++portal;
			}
		}

		// FUNCTION: TOY2 0x0043FEF0
		void UpdateActiveSector()
		{
			Levels::PortalEntry* portal = Levels::g_portalEntries[g_curSectorCopy2].entries;
			uint8_t recordIdx = portal->recordIdx;
			Levels::PortalQuad* quad;
			int32_t x;
			int32_t y;
			int32_t z;

			while (recordIdx != 0xFF)
			{
				if (portal->categoryIdx == 15 && g_hasBackdrop)
					goto NEXT_PORTAL;

				x = g_buzzActor.transform.pos.x >> 7;

				quad = (Levels::PortalQuad*)Levels::g_recordData[recordIdx];

				// Buzz has to be near the first corner of the quad, or near the third one
				if (abs(x - quad->p0x) < 0x4000)
				{
					y = g_buzzActor.transform.pos.y >> 7;

					if (abs(y - quad->p0y) < 0x4000)
					{
						z = g_buzzActor.transform.pos.z >> 7;

						if (abs(z - quad->p0z) < 0x4000)
							goto LABEL_10;
					}
				}

				if (abs(x - quad->p2x) >= 0x4000)
					goto NEXT_PORTAL;

				y = g_buzzActor.transform.pos.y >> 7;

				if (abs(y - quad->p2y) >= 0x4000)
					goto NEXT_PORTAL;

				z = g_buzzActor.transform.pos.z >> 7;

				if (abs(z - quad->p2z) >= 0x4000)
					goto NEXT_PORTAL;

			LABEL_10:
				Collision::g_mathScratch.activeSector.normal.x = quad->nx;
				Collision::g_mathScratch.activeSector.normal.y = quad->ny;
				Collision::g_mathScratch.activeSector.normal.z = quad->nz;

				{
					quad = (Levels::PortalQuad*)Levels::g_recordData[portal->recordIdx];

					int32_t quadZ = quad->p0z;
					int32_t quadY = quad->p0y;
					int32_t quadX = quad->p0x;

					// the side of the plane of the quad that Buzz is on now and was on before
					int32_t sideNow = (z - quadZ) * Collision::g_mathScratch.activeSector.normal.z
						+ (y - quadY) * Collision::g_mathScratch.activeSector.normal.y + (x - quadX) * Collision::g_mathScratch.activeSector.normal.x;

					if (sideNow >= 0)
						goto NEXT_PORTAL;

					int32_t sidePrevious = ((Sector::g_unk54D920.z >> 7) - quadZ) * Collision::g_mathScratch.activeSector.normal.z
						+ ((Sector::g_unk54D920.y >> 7) - quadY) * Collision::g_mathScratch.activeSector.normal.y
						+ ((Sector::g_unk54D920.x >> 7) - quadX) * Collision::g_mathScratch.activeSector.normal.x;

					if (sidePrevious < 0)
						goto NEXT_PORTAL;

					// the normal is packed into 3 shorts
					Collision::g_mathScratch.activeSector.packedNormal.x = (int16_t)Collision::g_mathScratch.activeSector.normal.x;
					Collision::g_mathScratch.activeSector.packedNormal.y = (int16_t)Collision::g_mathScratch.activeSector.normal.y;
					Collision::g_mathScratch.activeSector.packedNormal.z = (int16_t)Collision::g_mathScratch.activeSector.normal.z;

					// where the path of Buzz crosses the plane
					Collision::g_mathScratch.matrixA.translation.x =
						((Sector::g_unk54D920.x + sidePrevious * (g_buzzActor.transform.pos.x - Sector::g_unk54D920.x) / (sidePrevious - sideNow)) >> 7)
						- ((Levels::PortalQuad*)Levels::g_recordData[portal->recordIdx])->p0x;

					Collision::g_mathScratch.matrixA.translation.y =
						((Sector::g_unk54D920.y + sidePrevious * (g_buzzActor.transform.pos.y - Sector::g_unk54D920.y) / (sidePrevious - sideNow)) >> 7)
						- ((Levels::PortalQuad*)Levels::g_recordData[portal->recordIdx])->p0y;

					Collision::g_mathScratch.matrixA.translation.z =
						((Sector::g_unk54D920.z + sidePrevious * (g_buzzActor.transform.pos.z - Sector::g_unk54D920.z) / (sidePrevious - sideNow)) >> 7)
						- ((Levels::PortalQuad*)Levels::g_recordData[portal->recordIdx])->p0z;

					quad = (Levels::PortalQuad*)Levels::g_recordData[portal->recordIdx];

					if (Nu3D::Math::PointIntersectsTriangle(
							Collision::g_mathScratch.matrixA.translation.x,
							Collision::g_mathScratch.matrixA.translation.y,
							Collision::g_mathScratch.matrixA.translation.z,
							quad->p1x - quad->p0x,
							quad->p1y - quad->p0y,
							quad->p1z - quad->p0z,
							quad->p2x - quad->p0x,
							quad->p2y - quad->p0y,
							quad->p2z - quad->p0z,
							&Collision::g_mathScratch.activeSector.packedNormal,
							400)
						|| (quad = (Levels::PortalQuad*)Levels::g_recordData[portal->recordIdx],
							Nu3D::Math::PointIntersectsTriangle(
								Collision::g_mathScratch.matrixA.translation.x,
								Collision::g_mathScratch.matrixA.translation.y,
								Collision::g_mathScratch.matrixA.translation.z,
								quad->p2x - quad->p0x,
								quad->p2y - quad->p0y,
								quad->p2z - quad->p0z,
								quad->p3x - quad->p0x,
								quad->p3y - quad->p0y,
								quad->p3z - quad->p0z,
								&Collision::g_mathScratch.activeSector.packedNormal,
								400)))
					{
						g_curSectorCopy2 = portal->categoryIdx;
					}
				}

			NEXT_PORTAL:
				recordIdx = portal[1].recordIdx;
				++portal;
			}
		}

		// FUNCTION: TOY2 0x00440260 [MATCHED]
		void UpdateActiveSectorAt(int32_t x, int32_t y, int32_t z)
		{
			int32_t previousX = g_buzzActor.transform.pos.x;
			int32_t previousY = g_buzzActor.transform.pos.y;
			int32_t previousZ = g_buzzActor.transform.pos.z;

			g_buzzActor.transform.pos.x = x;
			g_buzzActor.transform.pos.y = y;
			g_buzzActor.transform.pos.z = z;

			UpdateActiveSector();

			g_buzzActor.transform.pos.y = previousY;
			g_buzzActor.transform.pos.x = previousX;
			g_buzzActor.transform.pos.z = previousZ;
		}
	}
}
