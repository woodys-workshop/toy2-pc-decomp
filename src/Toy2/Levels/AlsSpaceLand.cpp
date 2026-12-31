#include "Toy2/Levels/AlsSpaceLand.h"

#include "Toy2/Toy2.h"
#include "Toy2/Collectables.h"
#include "Toy2/Dialogue.h"
#include "Toy2/Lighting.h"
#include "Toy2/MoveableObject.h"

#include "Nu3D/Link.h"
#include "Nu3D/Math.h"

#include "Renderer/Renderer.h"
#include "Renderer/Effects.h"
#include "Renderer/Shadows.h"

#include "AudioManager/AudioManager.h"
#include "Random.h"

#include <MATH.H>

namespace Toy2
{
	namespace AlsSpaceLand
	{
		struct LinkSway
		{
			int32_t angle;
			int32_t phase;
		};

		// GLOBAL: TOY2 0x004F2F0C
		int16_t g_tokenLinks[6] = { 49, 51, 50, 53, 52, 0 };

		// GLOBAL: TOY2 0x004F2F18
		int16_t g_unk4F2F18[12] = { 128, 0, 0, 0, 128, 0, 128, 0, 0, 0, 64, 128 };

		// GLOBAL: TOY2 0x004F2F30
		char* g_tokenHints[5] = {
			"i saw ^hamm^ at the end of the ^laser battle zone^.",
			"the ^mothership^ has returned for the ^aliens^. she is waiting near a pile of boxes.",
			"there is a ^flying saucer^ that wants to challenge you to a ^race^. it is waiting at the start of the ^zipline^ course.",
			"there is a ^token^ in the claw machine next to you. stomp the button to grab the ^token^.",
			"the ^buzz lightyear buggy^ boss is in a room that can only be reached by climbing the space ^mobile^ in the central area."
		};

		// GLOBAL: TOY2 0x004F2F44
		int16_t g_moveableObjectTable[10] = { 0, 0, 1, 15, 3, 2, 19, 4, 3, -1 };

		// GLOBAL: TOY2 0x0052FA60
		Transform g_laserPositions[2];

		// GLOBAL: TOY2 0x0052FA80
		Levels::Type63* g_clawTokenPickup;

		// GLOBAL: TOY2 0x0052FA84
		int32_t g_unk52FA84;

		// GLOBAL: TOY2 0x0052FA90
		int32_t g_unk52FA90;

		// GLOBAL: TOY2 0x0052FA98
		Vector3I g_unk52FA98;

		// GLOBAL: TOY2 0x0052FAA8
		Vector3I g_unk52FAA8;

		// GLOBAL: TOY2 0x0052FAB8
		Vector3I g_unk52FAB8;

		// GLOBAL: TOY2 0x0052FAC8
		Vector3I g_unk52FAC8;

		// GLOBAL: TOY2 0x0052FAD8
		int32_t g_unk52FAD8;

		// GLOBAL: TOY2 0x0052FADC
		int32_t g_unk52FADC;

		// GLOBAL: TOY2 0x0052FAE4
		int32_t g_unk52FAE4;

		// GLOBAL: TOY2 0x0052FAE8
		Vector3I g_clawHomePos;

		// GLOBAL: TOY2 0x0052FAF8
		int32_t g_unk52FAF8;

		// GLOBAL: TOY2 0x0052FAFC
		int32_t g_laserTotalTicks[2];

		// GLOBAL: TOY2 0x0052FB08
		Vector3I g_tokenPos;

		// GLOBAL: TOY2 0x0052FB18
		int32_t g_clawInitialized;

		// GLOBAL: TOY2 0x0052FB1C
		int32_t g_unk52FB1C;

		// GLOBAL: TOY2 0x0052FB20
		LinkSway g_unk52FB20[9];

		// GLOBAL: TOY2 0x0052FB68
		int32_t g_unk52FB68;

		// GLOBAL: TOY2 0x0052FB6C
		int32_t g_unk52FB6C;

		// GLOBAL: TOY2 0x0052FB70
		int32_t g_unk52FB70;

		// GLOBAL: TOY2 0x0052FB74
		int32_t g_clawCatchResult;

		// GLOBAL: TOY2 0x0052FB78
		int32_t g_unk52FB78;

		// GLOBAL: TOY2 0x0052FB80
		int32_t g_unk52FB80;

		// GLOBAL: TOY2 0x0052FB84
		int32_t g_clawHoldTimer;

		// GLOBAL: TOY2 0x0052FB88
		int32_t g_clawState;

		// GLOBAL: TOY2 0x0052FB8C
		int32_t g_cupDropped;

		// GLOBAL: TOY2 0x0052FB90
		int32_t g_laserTimer[2];

		// GLOBAL: TOY2 0x0052FB98
		int32_t g_unk52FB98;

		// GLOBAL: TOY2 0x0052FBA0
		int32_t g_clawSwingX;

		// GLOBAL: TOY2 0x0052FBA4
		int32_t g_clawSwingZ;

		// GLOBAL: TOY2 0x0052FBA8
		int32_t g_clawDropDepth;

		// GLOBAL: TOY2 0x0052FBAC
		int32_t g_laserWaypointIdx[2];

		// GLOBAL: TOY2 0x0052FA58
		int32_t g_tintBlink;

		// GLOBAL: TOY2 0x0052FA88
		int32_t g_lastBossPhase;

		// GLOBAL: TOY2 0x0052FA8C
		int32_t g_hitFlashTimer;

		// GLOBAL: TOY2 0x0052FAE0
		int32_t g_bossState;

		// GLOBAL: TOY2 0x0052FB7C
		int32_t g_unk52FB7C;

		// GLOBAL: TOY2 0x0052FB9C
		int32_t g_unk52FB9C;

		// FUNCTION: TOY2 0x00423020 [MATCHED]
		void Initialize()
		{
			MoveableObject::InitTable(g_moveableObjectTable);
			Collectables::Init(g_tokenLinks, 65);
			Collectables::Activate(3, 1);

			Buzz::g_underwaterYLevel = 0;
			Buzz::g_prevBuzzY = 0;
			Buzz::g_currentFluidType = 0;

			g_clawTokenPickup = CONTAINING_RECORD(Collectables::g_pickupSlots[3].yPosPtr, Levels::Type63, pos.y);
			g_clawTokenPickup->props.flags &= 0x80;
			g_levelActors[1].actorFlags |= 0x80;

			memset(g_unk52FB20, 0, sizeof(g_unk52FB20));

			g_unk52FAD8 = 0;
			g_unk52FADC = 0;
			g_unk52FA84 = 0;

			g_laserWaypointIdx[0] = 0;
			g_laserTotalTicks[0] = 0;
			g_laserTimer[0] = 0;

			g_laserWaypointIdx[1] = 0;
			g_laserTotalTicks[1] = 0;
			g_laserTimer[1] = 0;

			Nu3D::Link::GetCurrentPosFixed(10, &g_clawHomePos);
			Nu3D::Link::GetCurrentPosFixed(10, &g_tokenPos);
			Nu3D::Link::GetCurrentPosFixed(20, &g_unk52FAA8);
			Nu3D::Link::GetCurrentPosFixed(21, &g_unk52FA98);
			Nu3D::Link::GetCurrentPosFixed(22, &g_unk52FAC8);
			Nu3D::Link::GetCurrentPosFixed(23, &g_unk52FAB8);

			g_tokenPos.y += 24576;
			g_clawHomePos.x -= 0x4000;
			g_clawHomePos.z -= 0x4000;

			Nu3D::Link::SetScaleFromFixedOffsets(11, 0, 0, 0);
			Nu3D::Link::SetScaleFromFixedOffsets(14, 0, 0, 0);

			g_clawState = 0;
			g_clawDropDepth = 0;
			g_clawHoldTimer = 0;
			g_clawCatchResult = 0;
			g_unk52FB1C = 0;
			g_clawInitialized = 0;

			g_unk52FB98 = 0;
			g_unk52FAE4 = 0;
			g_unk52FAF8 = 0;
			g_unk52FA90 = 0;
			g_unk52FB78 = 0;
			g_unk52FB6C = 0;
			g_unk52FB68 = 0;
			g_unk52FB70 = 0;

			g_cupDropped = 0;
			g_unk52FB80 = 0;
			g_unk52FB7C = 60;
			g_bossState = 0;
			g_tintBlink = 0;
			g_hitFlashTimer = 0;

			g_lastBossPhase = g_levelActors[40].actorPhase;
			Nu3D::Link::SetPositionRawAndCommit(25, -10861, -18786, 9697);

			g_challengeState = 0;
			g_challengeCounter = 3;
		}

		// FUNCTION: TOY2 0x00422D20 [MATCHED]
		void FireLaser(int32_t laserIndex)
		{
			g_laserTimer[laserIndex] -= Renderer::g_frameDelta;

			if (g_laserTimer[laserIndex] <= 0)
			{
				g_laserTimer[laserIndex] = (*g_randDatBufferPtr++ & 7) + 8;
				g_laserTotalTicks[laserIndex] = g_laserTimer[laserIndex];

				g_laserWaypointIdx[laserIndex] += *g_randDatBufferPtr & 7;
				++g_randDatBufferPtr;

				if (g_laserWaypointIdx[laserIndex] >= Levels::g_recordData[laserIndex + 14]->recordCount)
					g_laserWaypointIdx[laserIndex] -= Levels::g_recordData[laserIndex + 14]->recordCount;

				g_laserPositions[laserIndex].pos.x = 32 * Levels::g_recordData[laserIndex + 14]->data[g_laserWaypointIdx[laserIndex]].x;
				g_laserPositions[laserIndex].pos.y = 32 * Levels::g_recordData[laserIndex + 14]->data[g_laserWaypointIdx[laserIndex]].y;
				g_laserPositions[laserIndex].pos.z = 32 * Levels::g_recordData[laserIndex + 14]->data[g_laserWaypointIdx[laserIndex]].z;

				if (g_buzzActor.transform.pos.y > -5391)
				{
					int32_t dx = (g_laserPositions[laserIndex].pos.x - g_buzzActor.transform.pos.x) >> 8;
					int32_t dy = (g_laserPositions[laserIndex].pos.y - g_buzzActor.transform.pos.y) >> 8;
					int32_t dz = (g_laserPositions[laserIndex].pos.z - g_buzzActor.transform.pos.z) >> 8;

					if (dx * dx + dy * dy + dz * dz < 250000)
					{
						g_laserPositions[laserIndex].pos.x = g_buzzActor.transform.pos.x;
						g_laserPositions[laserIndex].pos.y = g_buzzActor.transform.pos.y - 2048;
						g_laserPositions[laserIndex].pos.z = g_buzzActor.transform.pos.z;
					}
				}
			}

			Transform direction;

			direction.pos.x = 32 * Levels::g_recordData[15 - laserIndex]->data[g_laserWaypointIdx[laserIndex]].x - g_laserPositions[laserIndex].pos.x;
			direction.pos.y = 32 * Levels::g_recordData[15 - laserIndex]->data[g_laserWaypointIdx[laserIndex]].y - g_laserPositions[laserIndex].pos.y;
			direction.pos.z = 32 * Levels::g_recordData[15 - laserIndex]->data[g_laserWaypointIdx[laserIndex]].z - g_laserPositions[laserIndex].pos.z;

			direction.pos.x = direction.pos.x * g_laserTimer[laserIndex] / g_laserTotalTicks[laserIndex];
			direction.pos.y = direction.pos.y * g_laserTimer[laserIndex] / g_laserTotalTicks[laserIndex];
			direction.pos.z = direction.pos.z * g_laserTimer[laserIndex] / g_laserTotalTicks[laserIndex];

			if (laserIndex)
				Renderer::Beam::QueueBeam(9, 64, 400, &g_laserPositions[laserIndex], &direction, 0, 64, 128);
			else
				Renderer::Beam::QueueBeam(9, 64, 400, &g_laserPositions[laserIndex], &direction, 128, 0, 0);

			if (g_laserTimer[laserIndex] == g_laserTotalTicks[laserIndex])
			{
				for (int32_t i = 0; i < 5; ++i)
				{
					Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnFromPreset(
						g_laserPositions[laserIndex].pos.x, g_laserPositions[laserIndex].pos.y, g_laserPositions[laserIndex].pos.z, 4, 4);
					particle->lifetime = 2 * (*g_randDatBufferPtr & 0xF) + 24;
					++g_randDatBufferPtr;
				}

				if (laserIndex)
					Lighting::SpawnLight(
						g_laserPositions[laserIndex].pos.x,
						g_laserPositions[laserIndex].pos.y,
						g_laserPositions[laserIndex].pos.z,
						0x78F0,
						16,
						g_laserPositions[laserIndex].pos.x);
				else
					Lighting::SpawnLight(
						g_laserPositions[laserIndex].pos.x,
						g_laserPositions[laserIndex].pos.y,
						g_laserPositions[laserIndex].pos.z,
						0xF00000,
						16,
						g_laserPositions[laserIndex].pos.z);

				AudioManager::PlaySoundEffect(7, &g_laserPositions[laserIndex].pos);

				if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &g_laserPositions[laserIndex].pos, 25))
				{
					int32_t angle = Nu3D::Math::CartesianToFixedAngle(
						g_buzzActor.transform.pos.x - g_laserPositions[laserIndex].pos.x, g_buzzActor.transform.pos.z - g_laserPositions[laserIndex].pos.z);
					Buzz::HandleDamage(angle, 2);
				}
			}
		}

		// FUNCTION: TOY2 0x00423200 [MATCHED]
		void Interactions()
		{
			int32_t i;

			for (i = 0; i < 8; ++i)
			{
				g_unk52FB20[i].phase = (g_unk52FB20[i].phase + (i + 2) * Renderer::g_frameDelta) & 0xFFF;
				g_unk52FB20[i].angle = (g_unk52FB20[i].angle + (Numerics::g_sinCosLUT[g_unk52FB20[i].phase] >> 10) * (int32_t)Renderer::g_frameDelta) & 0xFFF;

				Nu3D::Link::SetRotationRelative8bit(i + 2, 0, g_unk52FB20[i].angle, 0);
			}

			Actor::CollectQuestReward(0, 10, -1, 0, 0);
			Actor::RotatingHint(41, 5, g_tokenHints);

			if (g_levelActors[2].actorFlags & 0x200)
			{
				g_levelActors[2].actorFlags &= ~0x200;

				if (g_collectionCount >= 0)
				{
					if (g_collectionCount == 5)
					{
						Dialogue::Begin(2, 11, "thanks for finding my ^aliens^ buzz! here is a pizza planet ^token^!", -1, 0, 1);
						g_collectionCount = -1;
					}
					else
					{
						Dialogue::Begin(
							2,
							11,
							"hi buzz! if you find my ^five^ missing ^aliens^ and come back and find me, i will give you a pizza planet ^token^.",
							-1,
							0,
							-1);
					}
				}
			}

			if (g_levelActors[1].actorFlags & 0x200)
			{
				g_levelActors[1].actorFlags &= ~0x200;

				if (! g_challengeState)
				{
					g_challengeState = 1;
					g_challengeCounter = 2;
					Dialogue::Begin(1, 12, "hi buzz! if you can beat me to the end of the ^zipline^ course i will give you a pizza planet ^token^!", -1, 0, -1);
					g_levelActors[1].actorFlags &= ~0x80;
					g_unk52FADC = 0;
					g_unk52FAD8 = 0;
				}
			}

			if (g_challengeState == 1 && ! Renderer::g_enableCinematicBars)
			{
				g_challengeState = 2;
				g_unk52FAD8 = 1;
			}

			if (g_challengeState == 2 && g_buzzActor.supportGraceTimer)
			{
				if (g_buzzActor.transform.pos.y < -82330)
				{
					if (Actor::IsInsideBounds(&g_buzzActor.transform.pos, -468572, -393436, 76232, 102728))
					{
						g_challengeState = 3;
						g_challengeCounter = 3;
						Collectables::Activate(2, 0);
					}
					else if (! Actor::IsInsideBounds(&g_buzzActor.transform.pos, -37452, -8268, -392596, -252820))
					{
						g_challengeState = 4;
					}
				}
				else
				{
					g_challengeState = 4;
				}
			}

			if (g_unk52FAD8)
			{
				g_unk52FADC += 16 * Renderer::g_frameDelta;

				if (g_unk52FADC > 3000)
					g_unk52FADC = 3000;

				if (g_challengeState == 2)
				{
					AudioManager::g_pitchArray[0] = g_unk52FADC + 2048;
					AudioManager::PlaySoundEffect(126, &g_levelActors[1].transform.pos);
				}

				g_unk52FAD8 += g_unk52FADC * Renderer::g_frameDelta;

				if (g_unk52FAD8 >> 16 > Levels::g_recordData[13]->recordCount - 2)
				{
					g_unk52FAD8 = ((Levels::g_recordData[13]->recordCount - 1) << 16) - 1;
					g_levelActors[1].actorFlags |= 0x80;

					if (g_challengeState != 3)
						g_challengeState = 4;
				}
			}

			int32_t waypointIdx = g_unk52FAD8 >> 16;
			int32_t waypointFrac = g_unk52FAD8 & 0xFFFF;

			int32_t dz = ((Levels::g_recordData[13]->data[waypointIdx + 1].z - Levels::g_recordData[13]->data[waypointIdx].z) * waypointFrac) >> 11;

			int32_t dy = (Numerics::g_sinCosLUT[g_unk52FA84] >> 2)
				+ (((Levels::g_recordData[13]->data[waypointIdx + 1].y - Levels::g_recordData[13]->data[waypointIdx].y) * waypointFrac) >> 11);

			int32_t dx = ((Levels::g_recordData[13]->data[waypointIdx + 1].x - Levels::g_recordData[13]->data[waypointIdx].x) * waypointFrac) >> 11;

			g_levelActors[1].transform.pos.x = 32 * Levels::g_recordData[13]->data[waypointIdx].x + dx;
			g_levelActors[1].transform.pos.y = 32 * Levels::g_recordData[13]->data[waypointIdx].y + dy;
			g_levelActors[1].transform.pos.z = 32 * Levels::g_recordData[13]->data[waypointIdx].z + dz;

			g_levelActors[1].motionTargetPos = g_levelActors[1].transform.pos;
			g_levelActors[1].boundary = g_levelActors[1].transform.pos;

			g_unk52FA84 = (g_unk52FA84 + 32 * Renderer::g_frameDelta) & 0xFFF;

			if (g_challengeState == 4)
			{
				if (! (g_levelActors[1].actorFlags & 2))
				{
					g_levelActors[1].actorPhase = 0;
					g_unk52FAD8 = 0;
					g_unk52FADC = 0;
					g_challengeState = 0;
				}
			}

			if (Actor::IsInsideBounds(&g_buzzActor.transform.pos, 171683, 633635, -455667, -25203))
			{
				FireLaser(0);
				FireLaser(1);
			}

			Vector3IPSX pos;

			if (g_curSectorCopy2 == 4)
			{
				if (! g_clawInitialized && Nu3D::Math::IsWithinDistanceXZ(&g_tokenPos, &g_buzzActor.transform.pos, 1000))
				{
					g_tokenPos.x += 96 * (128 - *g_randDatBufferPtr++);
					g_tokenPos.z += 96 * (128 - *g_randDatBufferPtr++);
					g_clawSwingZ = *g_randDatBufferPtr++ * 256;
					g_clawSwingX = *g_randDatBufferPtr++ * 256;
					g_clawInitialized = 1;
				}

				if (g_buzzActor.collisionFlags && Buzz::g_groundSlamTicker && Buzz::g_surfaceQuality == 8 && ! g_unk52FAE4)
				{
					g_unk52FAE4 = 60;

					if (g_clawState < 3)
						++g_clawState;

					Nu3D::Link::SetScaleFromFixedOffsets(13, 0, 0, 0);
					Nu3D::Link::SetScaleFromFixedOffsets(14, 4096, 4096, 4096);
					Levels::HideIcon(0, 1);
				}

				if (g_unk52FAE4)
				{
					g_unk52FAE4 -= Renderer::g_frameDelta;

					if (g_unk52FAE4 <= 0)
					{
						g_unk52FAE4 = 0;
						Nu3D::Link::SetScaleFromFixedOffsets(13, 4096, 4096, 4096);
						Nu3D::Link::SetScaleFromFixedOffsets(14, 0, 0, 0);
					}
				}

				int32_t pitch = 0;

				switch (g_clawState)
				{
					case 1:
						g_clawSwingX += 128 * Renderer::g_frameDelta;

						if (g_clawSwingX >= 0x10000)
							g_clawSwingX -= 0x10000;

						pitch = 0x1800;
						break;
					case 2:
						g_clawSwingZ += 128 * Renderer::g_frameDelta;

						if (g_clawSwingZ >= 0x10000)
							g_clawSwingZ -= 0x10000;

						pitch = 0x1A00;
						break;
					case 3:
						g_clawDropDepth += 128 * Renderer::g_frameDelta;

						if (g_clawDropDepth >= 0x5000)
						{
							g_clawState = 4;
							g_clawHoldTimer = 0;
							g_clawDropDepth = 0x5000;
						}

						pitch = 0x1600;
						break;
					case 4:
						g_clawHoldTimer += Renderer::g_frameDelta;

						if (g_clawHoldTimer >= 60 && g_clawHoldTimer - (int32_t)Renderer::g_frameDelta < 60)
						{
							Nu3D::Link::SetScaleFromFixedOffsets(11, 4096, 4096, 4096);
							Nu3D::Link::SetScaleFromFixedOffsets(10, 0, 0, 0);
							AudioManager::PlaySoundEffect(129, &g_clawHomePos);
						}

						if (g_clawHoldTimer >= 120)
						{
							g_clawState = 5;
							Nu3D::Link::GetCurrentPosFixed(10, &pos);
							g_clawCatchResult = Nu3D::Math::IsWithinDistanceXZ(&pos, &g_tokenPos, 15) ? 1 : 0;
						}
						break;
					case 5:
						g_clawDropDepth += -(int32_t)Renderer::g_frameDelta * 128;
						pitch = 0x1600;

						if (g_clawDropDepth < 0)
						{
							if (g_clawCatchResult == 1)
							{
								g_clawState = 6;
								g_clawDropDepth = 0;

								if (g_clawSwingX >= 0x8000)
									g_clawSwingX = 0x10000 - g_clawSwingX;

								if (g_clawSwingZ >= 0x8000)
									g_clawSwingZ = 0x10000 - g_clawSwingZ;
							}
							else
							{
								g_clawState = 0;
								g_clawDropDepth = 0;
								Nu3D::Link::SetScaleFromFixedOffsets(10, 4096, 4096, 4096);
								Nu3D::Link::SetScaleFromFixedOffsets(11, 0, 0, 0);
								AudioManager::PlaySoundEffect(129, &g_clawHomePos);
							}
						}
						break;
					case 6:
						g_clawSwingX -= 128 * Renderer::g_frameDelta;

						if (g_clawSwingX < 0)
							g_clawSwingX = 0;

						g_clawSwingZ += 128 * Renderer::g_frameDelta;

						if (g_clawSwingZ > 0x8000)
							g_clawSwingZ = 0x8000;

						if (! g_clawSwingX && g_clawSwingZ == 0x8000)
						{
							Nu3D::Link::SetScaleFromFixedOffsets(10, 4096, 4096, 4096);
							Nu3D::Link::SetScaleFromFixedOffsets(11, 0, 0, 0);
							g_clawState = 7;
							g_clawCatchResult = 2;
							g_unk52FB1C = 0;
							AudioManager::PlaySoundEffect(129, &g_clawHomePos);
						}
						else
						{
							pitch = 0x1600;
						}
						break;
				}

				if (pitch)
				{
					AudioManager::g_pitchArray[0] = 2 * pitch;
					AudioManager::PlaySoundEffect(130, &g_clawHomePos);
				}

				int32_t clawX = g_clawSwingX;

				if (clawX >= 0x8000)
					clawX = 0x10000 - clawX;

				int32_t clawY = g_clawDropDepth;
				int32_t clawZ = g_clawSwingZ;

				if (clawZ >= 0x8000)
					clawZ = 0x10000 - clawZ;

				clawX += g_clawHomePos.x;
				clawY += g_clawHomePos.y;
				clawZ += g_clawHomePos.z;

				Nu3D::Link::SetPositionRawAndCommit(10, clawX >> 5, clawY >> 5, clawZ >> 5);
				Nu3D::Link::SetPositionRawAndCommit(11, clawX >> 5, clawY >> 5, clawZ >> 5);
				Nu3D::Link::SetPositionRawAndCommit(12, clawX >> 5, (clawY >> 5) - 1056, clawZ >> 5);
				Nu3D::Link::SetPositionRawAndCommit(16, clawX >> 5, (g_clawHomePos.y >> 5) - 1056, clawZ >> 5);

				if (Renderer::Shadows::g_shadowCount < 47)
				{
					Renderer::Shadows::g_shadowRecords[Renderer::Shadows::g_shadowCount].worldX = clawX;
					Renderer::Shadows::g_shadowRecords[Renderer::Shadows::g_shadowCount].groundY = -64000;
					Renderer::Shadows::g_shadowRecords[Renderer::Shadows::g_shadowCount].worldZ = clawZ;
					Renderer::Shadows::g_shadowRecords[Renderer::Shadows::g_shadowCount].size = 256;
					++Renderer::Shadows::g_shadowCount;
				}

				if (g_clawCatchResult == 1)
				{
					g_tokenPos.x = clawX;
					g_tokenPos.y = clawY + 4096;
					g_tokenPos.z = clawZ;
				}
				else if (g_clawCatchResult == 2)
				{
					g_unk52FB1C += 32 * Renderer::g_frameDelta;
					g_tokenPos.y += g_unk52FB1C * Renderer::g_frameDelta;

					if (g_tokenPos.y > -27969)
					{
						g_clawTokenPickup->props.flags |= 0x28;
						g_tokenPos.x -= Renderer::g_frameDelta * 256;
						g_tokenPos.z += Renderer::g_frameDelta * 256;
					}

					if (g_tokenPos.y > -6144)
					{
						g_tokenPos.y = -6144;
						g_unk52FB1C /= -2;

						if (abs(g_unk52FB1C) < 256)
							g_clawCatchResult = 3;
					}
				}

				g_unk52FB20[8].phase = (g_unk52FB20[8].phase + 8 * Renderer::g_frameDelta) & 0xFFF;
				g_unk52FB20[8].angle = (g_unk52FB20[8].angle + (Numerics::g_sinCosLUT[g_unk52FB20[8].phase] >> 11) * (int32_t)Renderer::g_frameDelta) & 0xFFF;

				Nu3D::Link::SetRotationRelative8bit(10, 0, g_unk52FB20[8].angle, 0);
				Nu3D::Link::SetRotationRelative8bit(11, 0, g_unk52FB20[8].angle, 0);

				if (g_clawTokenPickup->pos.y != 0x80000000)
				{
					Nu3D::Link::SetPositionRawAndCommit(53, g_tokenPos.x >> 5, g_tokenPos.y >> 5, g_tokenPos.z >> 5);

					g_clawTokenPickup->pos.x = g_tokenPos.x >> 5;
					g_clawTokenPickup->pos.y = g_tokenPos.y >> 5;
					g_clawTokenPickup->pos.z = g_tokenPos.z >> 5;

					if (g_clawCatchResult >= 2)
						g_clawTokenPickup->props.floorPos = 0;
					else
						g_clawTokenPickup->props.floorPos = -2000;
				}

				Renderer::BlitTextureByIndexOffset(5, 0, 0, 64, 64, 0, g_unk52FA90 / 2, 0, 64);

				g_unk52FA90 = (g_unk52FA90 + Renderer::g_frameDelta) & 0x7F;
				g_unk52FB78 = (g_unk52FB78 + 8 * Renderer::g_frameDelta) & 0xFFF;
				g_unk52FB6C = (g_unk52FB6C + 7 * Renderer::g_frameDelta) & 0xFFF;
				g_unk52FB68 = (g_unk52FB68 + 6 * Renderer::g_frameDelta) & 0xFFF;
				g_unk52FB70 = (g_unk52FB70 + 11 * Renderer::g_frameDelta) & 0xFFF;

				Nu3D::Link::SetPositionRawAndCommit(
					20, g_unk52FAA8.x >> 5, (g_unk52FAA8.y >> 5) + (Numerics::g_sinCosLUT[g_unk52FB78] >> 6), g_unk52FAA8.z >> 5);

				Nu3D::Link::SetPositionRawAndCommit(
					21, (g_unk52FA98.x >> 5) + (Numerics::g_sinCosLUT[g_unk52FB6C] >> 6), g_unk52FA98.y >> 5, g_unk52FA98.z >> 5);

				Nu3D::Link::SetPositionRawAndCommit(
					22, (g_unk52FAC8.x >> 5) + (Numerics::g_sinCosLUT[g_unk52FB68] >> 6), g_unk52FAC8.y >> 5, g_unk52FAC8.z >> 5);

				Nu3D::Link::SetPositionRawAndCommit(
					23, g_unk52FAB8.x >> 5, (g_unk52FAB8.y >> 5) + (Numerics::g_sinCosLUT[g_unk52FB70] >> 6), g_unk52FAB8.z >> 5);

				g_unk52FB80 -= Renderer::g_frameDelta;

				if (g_unk52FB80 <= 0)
				{
					g_unk52FB80 = (*g_randDatBufferPtr++ & 0x7F) + 10;

					int32_t sound = *g_randDatBufferPtr++ & 3;

					if (sound == 3)
						sound = 0;

					sound += 123;

					switch (*g_randDatBufferPtr++ & 3)
					{
						case 0:
							AudioManager::PlaySoundEffect(sound, &g_unk52FAA8);
							break;
						case 1:
							AudioManager::PlaySoundEffect(sound, &g_unk52FA98);
							break;
						case 2:
							AudioManager::PlaySoundEffect(sound, &g_unk52FAC8);
							break;
						case 3:
							AudioManager::PlaySoundEffect(sound, &g_unk52FAB8);
							break;
					}
				}

				if (! g_cupDropped)
				{
					Nu3D::Link::SetRotationRelative8bit(19, Numerics::g_sinCosLUT[64 * g_tickAccumulators.tick64Acc] >> 7, 0, 0);

					if (g_buzzActor.transform.pos.y < -109317 && g_buzzActor.collisionFlags
						&& Actor::IsInsideBounds(&g_buzzActor.transform.pos, 431100, 480252, 307948, 341740))
					{
						MoveableObject::g_moveableObjects[2].pushState = -1;
						g_cupDropped = 1;
						Nu3D::Link::SetRotationRelative8bit(19, 0, 0, 0);
					}
				}
			}

			if (Actor::IsInsideBounds(&g_buzzActor.transform.pos, 209422, 366094, 158154, 302474))
			{
				Buzz::g_underwaterYLevel = -33280;
				Buzz::g_currentFluidType = 3;
			}
			else
			{
				Buzz::g_underwaterYLevel = 0;
				Buzz::g_currentFluidType = 0;
			}

			if ((g_buzzActor.actorFlags & 0x100) && g_tickState[4] && (g_buzzActor.localForwardSpeed > 32 || abs(g_buzzActor.gravityVel) > 32))
			{
				Nu3D::Particles::ParticleInstance* particle =
					Nu3D::Particles::SpawnFromPreset(g_buzzActor.transform.pos.x, Buzz::g_underwaterYLevel, g_buzzActor.transform.pos.z, 95, 4);
				int32_t colourIdx = (*g_randDatBufferPtr++ & 3) * 3;

				particle->colourR = (uint8_t)g_unk4F2F18[colourIdx];
				particle->colourG = (uint8_t)g_unk4F2F18[colourIdx + 1];
				particle->colourB = (uint8_t)g_unk4F2F18[colourIdx + 2];
			}

			if (g_curSectorCopy2 == 2 && g_buzzActor.transform.pos.x < 111719)
			{
				g_unk52FB98 += Renderer::g_frameDelta;

				if (g_unk52FB98 > 200 && g_tickState[9])
				{
					pos.x = 32 * Levels::g_recordData[16]->data[g_unk52FAF8].x;
					pos.y = 32 * Levels::g_recordData[16]->data[g_unk52FAF8].y;
					pos.z = 32 * Levels::g_recordData[16]->data[g_unk52FAF8++].z;

					if (g_unk52FAF8 >= Levels::g_recordData[16]->recordCount)
					{
						g_unk52FAF8 = 0;
						g_unk52FB98 = 0;
					}

					if (Nu3D::Math::IsWithinDistance(&pos, &g_buzzActor.transform.pos, 768))
					{
						int32_t dx = (pos.x - g_buzzActor.transform.pos.x) >> 5;
						int32_t dy = pos.y - g_buzzActor.transform.pos.y;
						int32_t dz = (pos.z - g_buzzActor.transform.pos.z) >> 5;

						int32_t angle = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;
						int32_t dist = (int32_t)sqrt((double)(dx * dx + dz * dz));
						int32_t speed = 2 * dist / 3;
						int32_t time = (dist << 12) / speed;

						Nu3D::Particles::SpawnInstance(
							pos.x,
							pos.y,
							pos.z,
							speed * Numerics::g_sinCosLUT[(angle - 2048) & 0xFFF] / 0x4000,
							-time * 128 / 256 - (dy << 7) / time,
							speed * Numerics::g_sinCosLUT[(angle - 1024) & 0xFFF] / 0x4000,
							128,
							0,
							0,
							96);

						AudioManager::PlaySoundEffect(13, &pos);
					}
				}
			}

			Nu3D::Link::GetCurrentPosFixed(0, &pos);
			Nu3D::Link::SetPositionRawAndCommit(17, pos.x >> 7, pos.y >> 7, pos.z >> 7);
			Nu3D::Link::GetCurrentPosFixed(15, &pos);
			Nu3D::Link::SetPositionRawAndCommit(18, pos.x >> 7, pos.y >> 7, pos.z >> 7);

			if (g_levelActors[2].actorFlags & 1)
				Renderer::BlitTextureByIndexOffset(18, 64, 0, 20, 64, 0, g_tickAccumulators.tick64Acc, 20, 0);

			i = 0;

			while (Nu3D::Particles::g_particleInstances[i].typeId != 114 || ! Nu3D::Particles::g_particleInstances[i].lifetime)
			{
				++i;

				if (i >= 64)
				{
					Nu3D::Link::SetPositionRawAndCommit(25, -10861, -18786, 9697);
					break;
				}
			}

			if (g_bossState == 0 && g_buzzActor.collisionFlags && g_curSectorCopy2 == 5 && g_buzzActor.transform.pos.y > -162432)
			{
				g_bossState = 1;
				Dialogue::Begin(
					40,
					17,
					"hey space ranger! return to your ship immediately!... defeat the ^buzz lightyear buggy^ boss to get a pizza planet ^token^!",
					-1,
					0,
					-1);
			}

			if (g_bossState == 1 && ! Renderer::g_enableCinematicBars)
			{
				g_unk830D44 = 180;
				g_bossState = 2;
				g_levelActors[40].movementData = Actor::g_movementData[35] + 14;
				g_levelActors[40].scriptWaitTimer = 0;
				g_levelActors[40].creatureRam->initialFacingAngle = 0;
				g_levelActors[40].unkShort4 = 400;
				g_unk52FB9C = 600;
			}

			if (g_bossState >= 3)
			{
				if (g_bossState < 120)
				{
					g_bossState += Renderer::g_frameDelta;
				}
				else if (g_bossState != 200)
				{
					Collectables::Activate(4, 0);
					g_bossState = 200;
				}
			}

			PlayLevelMusic();
		}
	}
}
