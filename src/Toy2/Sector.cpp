#include "Toy2/Sector.h"
#include "Toy2/Toy2.h"
#include "Toy2/Levels.h"
#include "Toy2/Portal.h"
#include "Toy2/Collision.h"
#include "Toy2/Camera.h"
#include "Nu3D/Camera.h"
#include "Nu3D/Math.h"
#include "Numerics.h"

namespace Toy2
{
	namespace Sector
	{
		// GLOBAL: TOY2 0x0054D920
		Vector3I g_unk54D920;

		// GLOBAL: TOY2 0x0054DD74
		int32_t g_unk54DD74;

		// FUNCTION: TOY2 0x004402B0
		void UpdateLighting()
		{
			Matrix3x3I16* viewMatrix = &Collision::g_mathScratch.view.rotation;
			Matrix3x3I16* cameraMatrix = &Collision::g_mathScratch.matrixB.rotation;

			g_buzzActor.transform.pos.y -= 0x2000;

			if (g_curSectorCopy2 == -1 || g_levelFileIndex == 2)
				g_curSectorCopy2 = Levels::GetSectorAtPosition(&g_buzzActor.transform.pos);
			else
				Portal::UpdateActiveSector();

			g_unk54D920.x = g_buzzActor.transform.pos.x;
			g_unk54D920.y = g_buzzActor.transform.pos.y;
			g_unk54D920.z = g_buzzActor.transform.pos.z;

			g_buzzActor.transform.pos.y += 0x2000;

			int32_t movedToSectorOnly = 1;
			int32_t sectorAtCamera = Levels::GetSectorAtPosition(&Collision::g_mathScratch.cameraPos);
			int32_t sector;

			if (g_curSectorCopy2 == sectorAtCamera || Camera::g_cutsceneFrameTimer)
			{
				sector = sectorAtCamera;
				goto LABEL_16;
			}

			if (sectorAtCamera < 0 || g_curSectorCopy2 < 0)
				goto LABEL_15;

			// only change to the sector of the camera when the sector of Buzz has a portal to it
			{
				Levels::PortalEntry* portal = Levels::g_portalEntries[g_curSectorCopy2].entries;

				if (portal->recordIdx == 0xFF)
					goto LABEL_15;

				sector = g_curSectorCopy1;

				do
				{
					if (portal->categoryIdx == sectorAtCamera)
					{
						sector = sectorAtCamera;
						movedToSectorOnly = 0;
						g_curSectorCopy1 = sectorAtCamera;
					}

					uint8_t nextRecordIdx = portal[1].recordIdx;
					++portal;

					if (nextRecordIdx == 0xFF)
						break;
				} while (1);
			}

			if (movedToSectorOnly)
			{
			LABEL_15:
				sector = g_curSectorCopy2;
			LABEL_16:
				g_curSectorCopy1 = sector;
			}

			if (sector == 255)
			{
				sector = 1;
				g_curSectorCopy1 = 1;
			}

			if (g_levelFileIndex != 2)
				goto LABEL_29;

			if (sector == 3)
			{
				if (Collision::g_mathScratch.cameraPos.y >= -104000)
					goto LABEL_29;
			}
			else if (Collision::g_mathScratch.cameraPos.y >= -74000)
			{
				goto LABEL_29;
			}

			// the camera is below the level, everything in the sector is visible
			{
				int32_t count = Levels::g_unk5574FC;

				if (count > 0)
				{
					g_unk54DD74 = 0;

					for (int32_t i = 0; i < count; i++)
					{
						Levels::g_datContents[sector].visibility = 0xFF;
						Levels::g_datContents[i].visibility = 0xFF;
						Levels::g_datContents[sector].unkShort1 = 0;
						Levels::g_datContents[i].unkShort1 = 0;
						Levels::g_datContents[sector].unkShort2 = 0;
						Levels::g_datContents[i].unkShort2 = 0;
						Levels::g_datContents[sector].unkShort3 = 512;
						Levels::g_datContents[i].unkShort3 = 512;
						Levels::g_datContents[sector].unkShort4 = 256;
						Levels::g_datContents[i].unkShort4 = 256;
					}
				}
			}

			goto LABEL_33;

		LABEL_29: {
			int32_t count = Levels::g_unk5574FC;

			for (int32_t i = 0; i < count; i++)
			{
				Levels::g_datContents[i].visibility = 0;
				Levels::g_datContents[i].unkByte2 = 0;
			}

			int32_t cameraX = Collision::g_mathScratch.cameraPosScaled.x;
			int32_t cameraY = Collision::g_mathScratch.cameraPosScaled.y;
			int32_t cameraZ = Collision::g_mathScratch.cameraPosScaled.z;

			Levels::g_datContents[sector].visibility = 0xFF;
			Levels::g_datContents[0].visibility = 0xFF;
			Levels::g_datContents[sector].unkShort1 = 0;
			Levels::g_datContents[0].unkShort1 = 0;
			Levels::g_datContents[sector].unkShort2 = 0;
			Levels::g_datContents[0].unkShort2 = 0;
			Levels::g_datContents[sector].unkShort3 = 512;
			Levels::g_datContents[0].unkShort3 = 512;
			Levels::g_datContents[sector].unkShort4 = 256;
			Levels::g_datContents[0].unkShort4 = 256;

			g_unk54DD74 = 0;

			Collision::g_mathScratch.view.translation.x = -((viewMatrix->m00 * cameraX + viewMatrix->m01 * cameraY + viewMatrix->m02 * cameraZ) / 16384);
			Collision::g_mathScratch.view.translation.y = -((viewMatrix->m10 * cameraX + viewMatrix->m11 * cameraY + viewMatrix->m12 * cameraZ) / 16384);
			Collision::g_mathScratch.view.translation.z = -((viewMatrix->m20 * cameraX + viewMatrix->m21 * cameraY + viewMatrix->m22 * cameraZ) / 16384);

			Nu3D::Camera::SetObjectViewPosition(&Collision::g_mathScratch.view);
			Nu3D::Camera::SetObjectViewMatrix(viewMatrix);

			Portal::FloodVisibility(Levels::g_portalEntries[g_curSectorCopy1].entries, 0, 512, 0, 256, 254);
		}

		LABEL_33:
			// the original passes the camera angles and the roll copy that follows them in memory
			AnglesWithRoll cameraAngles;

			cameraAngles.angles = Nu3D::Camera::g_cameraAngles;
			cameraAngles.roll = Nu3D::Camera::g_cameraRollCopy;
			cameraAngles.unkRoll = 0;

			Nu3D::Math::EulerToRotationMatrix(&cameraAngles, cameraMatrix);

			int32_t index = 0;

			if (Levels::g_unk5574FC > 0)
			{
				Levels::DatContents* contents = Levels::g_datContents;

				do
				{
					if (contents->visibility)
					{
						if ((int16_t)contents->unkShort1 >= 3 || (int16_t)contents->unkShort3 <= 509 || (int16_t)contents->unkShort2 >= 3
							|| (int16_t)contents->unkShort4 <= 253)
						{
							Collision::g_mathScratch.sector.minCorner.y = (int16_t)contents->unkShort2 - 128;
							Collision::g_mathScratch.sector.minCorner.x = 320 * ((int16_t)contents->unkShort1 - 256) / 512;

							Collision::g_mathScratch.sector.minCorner.z = 160;
							Collision::g_mathScratch.sector.maxCorner.z = 160;

							Collision::g_mathScratch.sector.maxCorner.x = 320 * ((int16_t)contents->unkShort3 - 256) / 512;
							Collision::g_mathScratch.sector.maxCorner.y = (int16_t)contents->unkShort4 - 128;

							Nu3D::Math::NormalizeToFixedPoint(&Collision::g_mathScratch.sector.minCorner, &Collision::g_mathScratch.sector.minDir);
							Nu3D::Math::NormalizeToFixedPoint(&Collision::g_mathScratch.sector.maxCorner, &Collision::g_mathScratch.sector.maxDir);

							int32_t sumX = Collision::g_mathScratch.sector.minDir.x + Collision::g_mathScratch.sector.maxDir.x;
							int32_t sumY = Collision::g_mathScratch.sector.minDir.y + Collision::g_mathScratch.sector.maxDir.y;
							int32_t sumZ = Collision::g_mathScratch.sector.minDir.z + Collision::g_mathScratch.sector.maxDir.z;

							Collision::g_mathScratch.sector.minDir.x = sumX;
							Collision::g_mathScratch.sector.minDir.y = sumY;
							Collision::g_mathScratch.sector.minDir.z = sumZ;

							int32_t rotatedX = (cameraMatrix->m20 * sumZ + cameraMatrix->m10 * sumY + cameraMatrix->m00 * sumX) / 4096;
							int32_t rotatedY = (cameraMatrix->m11 * sumY + cameraMatrix->m21 * sumZ + cameraMatrix->m01 * sumX) / 4096;
							int32_t rotatedZ = (cameraMatrix->m12 * sumY + cameraMatrix->m22 * sumZ + cameraMatrix->m02 * sumX) / 4096;

							Collision::g_mathScratch.matrixB.translation.y = rotatedY;
							Collision::g_mathScratch.matrixB.translation.x = rotatedX;
							Collision::g_mathScratch.matrixA.translation.x = rotatedX;
							Collision::g_mathScratch.matrixB.translation.z = rotatedZ;

							Collision::g_mathScratch.matrixA.translation.y = rotatedY;
							Collision::g_mathScratch.matrixA.translation.z = rotatedZ;

							Collision::g_mathScratch.sector.angles.roll = 0;

							int16_t yaw = -Nu3D::Math::CartesianToFixedAngle(rotatedX, rotatedZ);
							Collision::g_mathScratch.sector.angles.angles.yaw = yaw;

							int32_t sine = Numerics::g_sinCosLUT[yaw & 0xFFF];
							int32_t cosine = Numerics::g_sinCosLUT[(yaw + 1024) & 0xFFF];

							int32_t rotated = cosine * Collision::g_mathScratch.matrixA.translation.x + sine * Collision::g_mathScratch.matrixA.translation.z;
							Collision::g_mathScratch.matrixA.translation.z =
								(cosine * Collision::g_mathScratch.matrixA.translation.z - sine * Collision::g_mathScratch.matrixA.translation.x) >> 14;
							Collision::g_mathScratch.matrixA.translation.x = rotated >> 14;

							Collision::g_mathScratch.sector.angles.angles.pitch = Nu3D::Math::CartesianToFixedAngle(
								Collision::g_mathScratch.matrixA.translation.y, Collision::g_mathScratch.matrixA.translation.z);

							int16_t angleA;
							int16_t angleB;

							angleA = Nu3D::Math::CartesianToFixedAngle(Collision::g_mathScratch.sector.maxCorner.x, 160);
							angleB = Nu3D::Math::CartesianToFixedAngle(Collision::g_mathScratch.sector.minCorner.x, 160);
							contents->unkShort5 = (3 * Numerics::g_sinCosLUT[(angleA - angleB) & 0xFFF]) >> 2;

							angleA = Nu3D::Math::CartesianToFixedAngle(Collision::g_mathScratch.sector.maxCorner.y, 160);
							angleB = Nu3D::Math::CartesianToFixedAngle(Collision::g_mathScratch.sector.minCorner.y, 160);
							contents->unkShort6 = (3 * Numerics::g_sinCosLUT[(angleA - angleB) & 0xFFF]) >> 2;

							angleA = Nu3D::Math::CartesianToFixedAngle(Collision::g_mathScratch.sector.maxCorner.x, 160);
							contents->unkShort5 += angleA - Nu3D::Math::CartesianToFixedAngle(Collision::g_mathScratch.sector.minCorner.x, 160);

							angleA = Nu3D::Math::CartesianToFixedAngle(Collision::g_mathScratch.sector.maxCorner.y, 160);
							contents->unkShort6 += angleA - Nu3D::Math::CartesianToFixedAngle(Collision::g_mathScratch.sector.minCorner.y, 160);

							contents->unkShort5 = (160 * (int16_t)contents->unkShort5) / 160;
							contents->unkShort6 = ((int16_t)contents->unkShort6 << 7) / 160;
							contents->unkByte4 = 1;

							Nu3D::Math::EulerToRotationMatrix(&Collision::g_mathScratch.sector.angles, &contents->matrix.rotation);
						}
						else
						{
							contents->unkByte4 = 0;
						}
					}

					++contents;
					++index;
				} while (index < Levels::g_unk5574FC);
			}

			if (Levels::g_hasZoneData)
			{
				Levels::g_datContents[g_curSectorCopy1].unkShort1 = (int16_t)Nu3D::Camera::g_cameraUnk_554DC0;
				Levels::g_datContents[g_curSectorCopy1].unkShort2 = (int16_t)Nu3D::Camera::g_cameraUnk_553028;
				Levels::g_datContents[g_curSectorCopy1].unkShort3 = (int16_t)(Nu3D::Camera::g_cameraUnk_55302C + 512);
				Levels::g_datContents[g_curSectorCopy1].unkShort4 = (int16_t)(Nu3D::Camera::g_cameraUnk_5546B4 + 256);
			}
		}
	}
}
