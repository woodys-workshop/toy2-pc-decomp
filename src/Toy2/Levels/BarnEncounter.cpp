#include "Toy2/Levels/BarnEncounter.h"

#include "Toy2/Toy2.h"
#include "Toy2/Camera.h"
#include "Toy2/Collectables.h"
#include "Toy2/Lighting.h"
#include "Toy2/MoveableObject.h"

#include "Nu3D/Math.h"
#include "Nu3D/Collision.h"

#include "Renderer/Renderer.h"
#include "Renderer/LensFlare.h"
#include "Renderer/Effects.h"

#include "AudioManager/AudioManager.h"
#include "Random.h"
#include "SaveManager.h"

namespace Toy2
{
	namespace BarnEncounter
	{
		// GLOBAL: TOY2 0x004F2F5C
		int32_t g_unk4F2F5C[13] = { 8, 8, 7, 7, 8, 9, 10, 7, 11, 8, 11, 7, 0 };

		// GLOBAL: TOY2 0x0052FBB8
		int32_t g_unk52FBB8;

		// GLOBAL: TOY2 0x0052FC0C
		int32_t g_unk52FC0C;

		// GLOBAL: TOY2 0x0052FBEC
		int32_t g_unk52FBEC;

		// GLOBAL: TOY2 0x0052FC08
		int32_t g_unk52FC08;

		// GLOBAL: TOY2 0x0052FBCC
		int32_t g_unk52FBCC;

		// GLOBAL: TOY2 0x0052FC04
		int32_t g_unk52FC04;

		// GLOBAL: TOY2 0x0052FBC0
		int32_t g_unk52FBC0;

		// GLOBAL: TOY2 0x0052FBE8
		int32_t g_unk52FBE8;

		// GLOBAL: TOY2 0x0052FBD4
		int32_t g_unk52FBD4;

		// GLOBAL: TOY2 0x0052FBF0
		int32_t g_unk52FBF0;

		// GLOBAL: TOY2 0x0052FC00
		int32_t g_unk52FC00;

		// GLOBAL: TOY2 0x0052FBC8
		int32_t g_unk52FBC8;

		// GLOBAL: TOY2 0x0052FBC4
		int32_t g_unk52FBC4;

		// GLOBAL: TOY2 0x0052FBF4
		int32_t g_unk52FBF4;

		// GLOBAL: TOY2 0x0052FBBC
		int32_t g_unk52FBBC;

		// GLOBAL: TOY2 0x0052FBD0
		int32_t g_unk52FBD0;

		// GLOBAL: TOY2 0x0052FBF8
		int32_t g_unk52FBF8;

		// GLOBAL: TOY2 0x0052FBFC
		int32_t g_unk52FBFC;

		// FUNCTION: TOY2 0x00424390 [MATCHED]
		void Initialize()
		{
			MoveableObject::InitTable(0);
			Collectables::Init(0, 0);

			g_unk52FBB8 = g_levelActors[0].actorPhase;
			g_unk52FC0C = 0;
			g_unk52FBEC = 0;
			g_unk52FC08 = 0;
			g_unk52FBCC = -360448;
			g_unk52FC04 = 0;
			g_unk52FBC0 = 0;
			g_unk52FBE8 = 0;
			g_unk52FBD4 = 1;
			g_unk52FBF0 = 0;
			g_unk52FC00 = 200;
			g_unk52FBC8 = 7;
			g_unk52FBC4 = 7;
			g_unk52FBF4 = 0;
			g_unk52FBBC = 0;
			g_unk52FBD0 = 0;
			g_unk52FBF8 = 120;
			g_unk52FBFC = 0;
			g_levelActors[0].creatureRam->speedTarget = 0;

			int32_t i;

			for (i = 7; i < 12; i++)
			{
				g_levelActors[i].respawnDelay = 10000;
				g_levelActors[i].actorPhase = 0;
				g_levelActors[i].scaleControl = 0;
				g_levelActors[i].creatureRam->boundHalfX = g_levelActors[6].creatureRam->boundHalfX;
				g_levelActors[i].creatureRam->boundHalfZ = g_levelActors[6].creatureRam->boundHalfZ;
			}

			for (i = 0; i < 12; i++)
				g_levelActors[i].actorFlags |= 0x800;
		}

		// FUNCTION: TOY2 0x00424490 [MATCHED]
		void Interactions()
		{
			AudioManager::PlaySoundEffect(103, 0);

			int32_t dx = g_levelActors[0].transform.pos.x >> 5;
			int32_t dz = g_levelActors[0].transform.pos.z >> 5;
			int32_t radius = g_unk52FC04 >= 3 ? 5000 : 4200;

			if (dx * dx + dz * dz > radius * radius)
			{
				int32_t angle = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;
				g_levelActors[0].transform.pos.x = (radius * Numerics::g_sinCosLUT[angle]) >> 9;
				g_levelActors[0].transform.pos.z = (radius * Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF]) >> 9;
			}

			if (g_unk52FBF4 > 0)
			{
				if (Camera::g_scriptedCameraState.inCutscene & 1)
				{
					g_levelActors[g_unk52FBC8].velX = 0;
					g_levelActors[g_unk52FBC8].velForward = 0;
					g_levelActors[g_unk52FBC4].velX = 0;
					g_levelActors[g_unk52FBC4].velForward = 0;
				}

				dx = g_levelActors[g_unk52FBC8].transform.pos.x >> 5;
				dz = g_levelActors[g_unk52FBC8].transform.pos.z >> 5;

				if (dx * dx + dz * dz > 5600 * 5600)
				{
					int32_t angle = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;
					g_levelActors[g_unk52FBC8].transform.pos.x = (5600 * Numerics::g_sinCosLUT[angle]) >> 9;
					g_levelActors[g_unk52FBC8].transform.pos.z = (5600 * Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF]) >> 9;
				}

				dx = g_levelActors[g_unk52FBC4].transform.pos.x >> 5;
				dz = g_levelActors[g_unk52FBC4].transform.pos.z >> 5;

				if (dx * dx + dz * dz > 5600 * 5600)
				{
					int32_t angle = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;
					g_levelActors[g_unk52FBC4].transform.pos.x = (5600 * Numerics::g_sinCosLUT[angle]) >> 9;
					g_levelActors[g_unk52FBC4].transform.pos.z = (5600 * Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF]) >> 9;
				}
			}

			int32_t x = g_levelActors[0].transform.pos.x;
			int32_t z = g_levelActors[0].transform.pos.z;
			int32_t yaw = g_unk52FC0C;
			int32_t animTime = g_unk52FBEC;

			int32_t i;
			Transform points[6];

			for (i = 1; i <= 6; i++)
			{
				g_levelActors[i].transform.pos.x = x;
				g_levelActors[i].transform.pos.z = z;
				g_levelActors[i].transform.angles.yaw = yaw;
				g_levelActors[i].targetYaw = yaw;

				if (g_levelActors[i].primaryAnimIdx == 0)
					g_levelActors[i].primaryAnimTime = animTime;

				animTime += 0xC0000;

				if (animTime >= 0x180000)
					animTime -= 0x180000;

				yaw = (yaw + 683) & 0xFFF;

				points[i - 1].pos.x = 0;
				points[i - 1].pos.y = 150;
				points[i - 1].pos.z = 1450;
				Actor::ResolveBoneAttachmentPos(&points[i - 1].pos, &g_levelActors[i], 1);

				if (g_levelActors[i].actorPhase == 1)
				{
					Nu3D::Collision::GetGroundHeight(&points[i - 1], 150);

					if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &points[i - 1].pos, 75))
					{
						int32_t angle = Nu3D::Math::CartesianToFixedAngle(
							g_buzzActor.transform.pos.x - points[i - 1].pos.x, g_buzzActor.transform.pos.z - points[i - 1].pos.z);
						Buzz::HandleDamage(angle, 1);
					}
				}
			}

			int32_t y = g_unk52FBCC + (Numerics::g_sinCosLUT[g_unk52FC08] >> 3);

			for (i = 0; i <= 6; i++)
			{
				g_levelActors[i].transform.pos.y = y;
				g_levelActors[i].motionTargetPos.y = y;
			}

			g_unk52FC0C = (g_unk52FC0C + 4 * Renderer::g_frameDelta) & 0xFFF;
			g_unk52FC08 = (g_unk52FC08 + 32 * Renderer::g_frameDelta) & 0xFFF;
			g_unk52FBEC += Renderer::g_frameDelta << 14;

			if (g_unk52FBEC >= 0x180000)
				g_unk52FBEC -= 0x180000;

			g_unk52FBE8 = (g_unk52FBE8 - 1) & 1;

			if (g_levelActors[0].actorPhase != 0 && g_levelActors[0].actorPhase != g_unk52FBB8 && g_unk52FC04 < 4)
			{
				AudioManager::PlaySoundEffect(131, &g_levelActors[0].transform.pos);

				if (g_unk52FBD4 < 6)
					g_levelActors[0].actorPhase = 26 - g_unk52FBD4;

				if (g_unk52FBF4 < 12)
				{
					g_unk52FBC8 = g_unk4F2F5C[g_unk52FBF4];
					g_unk52FBF4 += 2;
					g_unk52FBC4 = g_unk4F2F5C[g_unk52FBF4 - 1];
				}

				g_unk52FBB8 = g_levelActors[0].actorPhase;
				g_levelActors[0].creatureRam->defenseMode = 4;

				if (g_unk52FC04 == 2)
				{
					g_levelActors[0].creatureRam->speedTarget = 0;
					g_unk52FBC0 = 600;
					Camera::BeginScriptedCutsceneAtPoint(&g_levelActors[0].transform.pos, 360, 16);
				}
				else
				{
					g_unk52FBC0 = 120;
				}

				if (g_levelActors[0].actorPhase <= 10)
				{
					Camera::BeginScriptedCutsceneAtPoint(&g_levelActors[0].transform.pos, 240, 16);

					Camera::g_cutsceneEyePos.x = Camera::g_cutsceneFocusPos.x + 4 * Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw + 256) & 0xFFF];
					Camera::g_cutsceneEyePos.y -= 0x8000;
					Camera::g_cutsceneEyePos.z = Camera::g_cutsceneFocusPos.z + 4 * Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw + 1280) & 0xFFF];

					g_levelActors[0].creatureRam->speedTarget = 0;
					g_unk52FC00 = 10000;
					g_unk52FC04 = 4;
					g_unk52FBC0 = 0;
					SaveManager::g_save0Data.tokens[g_levelFileIndex] = 0x80;

					Camera::InitCutsceneCamera(&Camera::g_cutsceneFocusPos, &Camera::g_cutsceneEyePos);
				}
			}

			g_unk52FBC0 -= Renderer::g_frameDelta;

			if (g_unk52FBC0 <= 0)
			{
				g_unk52FBC0 = 0;
				g_levelActors[0].creatureRam->defenseMode = 7;
				g_levelActors[0].useTint = 0;

				if (g_unk52FC04 == 2 && g_unk52FBD4 == 7)
				{
					g_unk52FC04 = 3;
					g_levelActors[0].creatureRam->rotSpeed = 2;
					g_levelActors[0].creatureRam->speedTarget = 20;
				}
			}
			else if (g_unk52FC04 == 2)
			{
				int32_t tick = g_tickAccumulators.tick64Acc;

				if (tick > 31)
					tick = 63 - tick;

				g_levelActors[0].useTint = 1;
				g_levelActors[0].actorTint.r = 0x1000;
				g_levelActors[0].actorTint.g = (tick + 32) << 7;
				g_levelActors[0].actorTint.b = 0x1000;
			}
			else if (g_unk52FBE8)
			{
				g_levelActors[0].useTint = 1;
				g_levelActors[0].actorTint.r = 0x2000;
				g_levelActors[0].actorTint.g = 0x2000;
				g_levelActors[0].actorTint.b = 0x2000;
			}
			else
			{
				g_levelActors[0].useTint = 0;
			}

			if (g_buzzActor.transform.pos.z > -113496 && g_unk52FC04 == 0)
			{
				AudioManager::PlayMusicLooping(g_levelIndex);

				g_unk52FC04 = 1;
				g_unk52FBCC = -229376;
				Camera::BeginScriptedCutsceneAtPoint(&g_levelActors[0].transform.pos, 360, 16);

				Camera::g_cutsceneEyePos.x = g_buzzActor.transform.pos.x;
				Camera::g_cutsceneEyePos.y = g_buzzActor.transform.pos.y - 0x8000;
				Camera::g_cutsceneEyePos.z = g_buzzActor.transform.pos.z;
				Camera::InitCutsceneCamera(&Camera::g_cutsceneFocusPos, &Camera::g_cutsceneEyePos);
			}

			if (g_unk52FC04 == 1)
			{
				if (g_unk52FBF8 > 0)
				{
					g_unk52FBF8 -= Renderer::g_frameDelta;

					if (g_unk52FBF8 <= 0)
						AudioManager::PlaySoundEffect(213, SOUND_NO_POSITION);
				}

				Camera::g_cutsceneEyePos.y += -128 * (int32_t)Renderer::g_frameDelta;
				Camera::g_cutsceneFocusPos = g_levelActors[0].transform.pos;

				if (g_unk52FBCC < -0x8000)
				{
					g_unk52FBCC += 640 * Renderer::g_frameDelta;

					if (g_unk52FBCC >= -0x8000)
						g_unk52FBCC = -0x8000;
				}

				if (Camera::g_cutsceneTimer == 0)
				{
					g_unk52FC04 = 2;
					g_levelActors[0].creatureRam->speedTarget = 16;
				}
			}

			if (g_unk52FC04 == 2 && g_unk52FBC0 != 0)
			{
				if (g_unk52FBC0 > 480)
					g_unk52FBC0 = 600;

				if (Camera::g_cutsceneTimer != 0)
				{
					g_unk52FC00 = 200;

					Camera::g_cutsceneFocusPos.x = points[g_unk52FBD4 - 1].pos.x;
					Camera::g_cutsceneFocusPos.y = points[g_unk52FBD4 - 1].pos.y;
					Camera::g_cutsceneFocusPos.z = points[g_unk52FBD4 - 1].pos.z;

					Camera::g_cutsceneEyePos.x =
						Camera::g_cutsceneFocusPos.x + 3 * Numerics::g_sinCosLUT[(g_levelActors[g_unk52FBD4].transform.angles.yaw + 1024) & 0xFFF];
					Camera::g_cutsceneEyePos.y = Camera::g_cutsceneFocusPos.y;
					Camera::g_cutsceneEyePos.z =
						Camera::g_cutsceneFocusPos.z + 3 * Numerics::g_sinCosLUT[(g_levelActors[g_unk52FBD4].transform.angles.yaw - 2048) & 0xFFF];

					if (Camera::g_cutsceneTimer < 300 && g_levelActors[g_unk52FBD4].primaryAnimIdx == 0)
					{
						Actor::SetAnimation(&g_levelActors[g_unk52FBD4], 1, 23);
						Game::InitActor(&g_levelActors[g_unk52FBC8], 0);
						Game::InitActor(&g_levelActors[g_unk52FBC4], 0);

						g_levelActors[g_unk52FBC8].visibilityDistance = 2800;
						g_levelActors[g_unk52FBC8].scale.x = 0;
						g_levelActors[g_unk52FBC8].scale.y = 0;
						g_levelActors[g_unk52FBC8].scale.z = 0;
						g_levelActors[g_unk52FBC8].scaleControl = -0x8000;

						g_levelActors[g_unk52FBC4].visibilityDistance = 2800;
						g_levelActors[g_unk52FBC4].scale.x = 0;
						g_levelActors[g_unk52FBC4].scale.y = 0;
						g_levelActors[g_unk52FBC4].scale.z = 0;
						g_levelActors[g_unk52FBC4].scaleControl = -0x8000;

						AudioManager::PlaySoundEffect(134, &g_levelActors[g_unk52FBC8].transform.pos);
					}

					if (Camera::g_cutsceneTimer > 185 && Camera::g_cutsceneTimer < 300 && g_tickState[2])
					{
						Transform beamStart;
						beamStart.pos.x = 0;
						beamStart.pos.y = 400;
						beamStart.pos.z = 1200;
						Actor::ResolveBoneAttachmentPos(&beamStart.pos, &g_levelActors[g_unk52FBD4], 4);

						if (g_tickState[4])
							Nu3D::Particles::SpawnFromPreset(beamStart.pos.x, beamStart.pos.y, beamStart.pos.z, 17, 2);
						else
							Nu3D::Particles::SpawnFromPreset(beamStart.pos.x, beamStart.pos.y, beamStart.pos.z, 4, 4);
					}

					if (g_levelActors[g_unk52FBD4].actorPhase == 1)
					{
						g_levelActors[g_unk52FBC8].transform.pos.x = points[g_unk52FBD4 - 1].pos.x;
						g_levelActors[g_unk52FBC8].transform.pos.y = points[g_unk52FBD4 - 1].pos.y + 4096;
						g_levelActors[g_unk52FBC8].transform.pos.z = points[g_unk52FBD4 - 1].pos.z;
						g_levelActors[g_unk52FBC8].velX = 0;
						g_levelActors[g_unk52FBC8].gravityVel = 0;
						g_levelActors[g_unk52FBC8].velForward = 0;

						g_levelActors[g_unk52FBC4].transform.pos.x = points[g_unk52FBD4 - 1].pos.x;
						g_levelActors[g_unk52FBC4].transform.pos.y = points[g_unk52FBD4 - 1].pos.y + 4096;
						g_levelActors[g_unk52FBC4].transform.pos.z = points[g_unk52FBD4 - 1].pos.z;
						g_levelActors[g_unk52FBC4].velX = 0;
						g_levelActors[g_unk52FBC4].gravityVel = 0;
						g_levelActors[g_unk52FBC4].velForward = 0;

						if (g_levelActors[g_unk52FBC8].creatureId != 14)
							g_levelActors[g_unk52FBC8].unkShort4 = 460;

						if (g_levelActors[g_unk52FBC4].creatureId != 14)
							g_levelActors[g_unk52FBC4].unkShort4 = 460;

						if (Camera::g_cutsceneTimer < 60 && g_levelActors[g_unk52FBD4].primaryAnimIdx == 1)
						{
							int32_t x = points[g_unk52FBD4 - 1].pos.x;
							int32_t y = points[g_unk52FBD4 - 1].pos.y;
							int32_t z = points[g_unk52FBD4 - 1].pos.z;

							Nu3D::Particles::ParticleInstance* particle;

							for (int32_t i = 0; i < 4; i++)
							{
								particle = Nu3D::Particles::SpawnFromPreset(x, y, z, 35, 14);
								particle->rotSpeed = *g_randDatBufferPtr++ - 128;
							}

							AudioManager::PlaySoundEffect(133, &particle->pos);
							AudioManager::Preset::PlayOneShotSound(214, (CreatureActor*)&g_buzzActor);
							Lighting::SpawnLight(x, y, z, 0xF08000, 32, (int32_t)g_levelActors);
							Actor::Kill(&g_levelActors[g_unk52FBD4], 1);
						}
					}
				}
				else
				{
					if (g_unk52FBF0 == 0 && g_unk52FBC0 >= 420)
					{
						g_unk52FBF0 = 1;
						g_levelActors[g_unk52FBC8].respawnDelay = 10000;
						g_levelActors[g_unk52FBC4].respawnDelay = 10000;
					}

					if (g_unk52FBF0 != 0 && g_levelActors[g_unk52FBC8].actorPhase == 0 && g_levelActors[g_unk52FBC4].actorPhase == 0)
					{
						g_unk52FBC0 = 120;
						g_unk52FBF0 = 0;
						g_levelActors[0].creatureRam->speedTarget = 16;
						g_unk52FBD4++;
					}
				}
			}

			if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &g_levelActors[0].transform.pos, 200) && g_unk52FC04 == 3)
			{
				if (g_unk52FBCC < g_buzzActor.transform.pos.y)
				{
					g_unk52FBCC += Renderer::g_frameDelta << 7;

					if (g_unk52FBCC >= g_buzzActor.transform.pos.y)
						g_unk52FBCC = g_buzzActor.transform.pos.y;
				}
			}
			else if (g_unk52FBCC > -0x8000)
			{
				g_unk52FBCC += -128 * (int32_t)Renderer::g_frameDelta;

				if (g_unk52FBCC <= -0x8000)
					g_unk52FBCC = -0x8000;
			}

			if (g_unk52FC04 == 4)
			{
				Camera::g_cutsceneEyePos.y += Renderer::g_frameDelta << 7;

				if (Camera::g_cutsceneTimer < 120)
				{
					Actor::Kill(&g_levelActors[0], 1);
					g_unk52FC04 = 5;
				}
			}

			if (g_unk52FC04 == 5 && Camera::g_cutsceneTimer == 0 && g_tokenCollectState == 0)
				g_tokenCollectState = 1;

			if (g_unk52FC04 >= 2 && g_unk52FC00 > 0)
			{
				g_unk52FC00 -= Renderer::g_frameDelta;

				if (g_unk52FC00 <= 0)
					g_unk52FC00 = 0;
			}

			g_unk52FBFC -= Renderer::g_frameDelta;

			if (g_unk52FBFC <= 0)
				g_unk52FBFC = 0;

			if (g_unk52FC00 == 0)
			{
				if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &g_levelActors[0].transform.pos, 400))
				{
					Transform beamStart;
					beamStart.pos.x = 0;
					beamStart.pos.y = 0;
					beamStart.pos.z = -400;
					Actor::ResolveBoneAttachmentPos(&beamStart.pos, &g_levelActors[0], 0);

					int32_t angle =
						(Nu3D::Math::CartesianToFixedAngle(g_buzzActor.transform.pos.x - beamStart.pos.x, g_buzzActor.transform.pos.z - beamStart.pos.z)
						 - g_levelActors[0].transform.angles.yaw)
						& 0xFFF;

					if (angle > 2048)
						angle -= 4095;

					if (angle > 512)
						angle = 512;
					else if (angle < -512)
						angle = -512;

					angle = (angle + g_levelActors[0].transform.angles.yaw) & 0xFFF;

					Transform beamEnd;
					beamEnd.pos.x = 4 * Numerics::g_sinCosLUT[angle];
					beamEnd.pos.y = 96000;
					beamEnd.pos.z = 4 * Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF];

					Nu3D::Collision::SweepAndSlide(&beamStart, &beamEnd, 0x8000, 0, 256);
					Renderer::Beam::QueueBeam(9, 128, 400, &beamStart, &beamEnd, 0, 128, 0);

					beamStart.pos.x += beamEnd.pos.x;
					beamStart.pos.y += beamEnd.pos.y;
					beamStart.pos.z += beamEnd.pos.z;

					AudioManager::PlaySoundEffect(135, &beamStart.pos);

					for (int32_t i = 0; i < g_tickState[2]; i++)
						Nu3D::Particles::SpawnFromPreset(beamStart.pos.x, beamStart.pos.y, beamStart.pos.z, 4, 4);

					if (g_tickState[4])
						Nu3D::Particles::SpawnFromPreset(beamStart.pos.x, beamStart.pos.y, beamStart.pos.z, 70, 2);

					if (g_tickState[10])
						Lighting::SpawnLight(beamStart.pos.x, beamStart.pos.y, beamStart.pos.z, 0xC000, 16, -2);

					Renderer::LensFlare::RegisterLight(beamStart.pos.x, beamStart.pos.y, beamStart.pos.z, 0, 128, 0, 64);

					if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &beamStart.pos, 30))
					{
						if (g_buzzActor.stunTimer == 0)
						{
							AudioManager::PlaySoundEffect(132, &g_levelActors[0].transform.pos);

							if (g_unk52FBFC == 0)
								g_unk52FBFC = 1200;

							AudioManager::Preset::PlayOneShotSound(215, (CreatureActor*)&g_buzzActor);
						}

						int32_t angle =
							Nu3D::Math::CartesianToFixedAngle(g_buzzActor.transform.pos.x - beamStart.pos.x, g_buzzActor.transform.pos.z - beamStart.pos.z);
						Buzz::HandleDamage(angle, 3);
					}
				}
			}

			if (g_levelActors[g_unk52FBC8].scaleControl == -0x8000)
			{
				g_levelActors[g_unk52FBC8].scale.x += 12 * Renderer::g_frameDelta;

				if (g_levelActors[g_unk52FBC8].scale.x >= 4096)
				{
					g_levelActors[g_unk52FBC8].scale.x = 4096;
					g_levelActors[g_unk52FBC8].scaleControl = 0;
				}

				g_levelActors[g_unk52FBC8].scale.y = g_levelActors[g_unk52FBC8].scale.x;
				g_levelActors[g_unk52FBC8].scale.z = g_levelActors[g_unk52FBC8].scale.x;
			}

			if (g_unk52FBC8 != g_unk52FBC4 && g_levelActors[g_unk52FBC4].scaleControl == -0x8000)
			{
				g_levelActors[g_unk52FBC4].scale.x += 12 * Renderer::g_frameDelta;

				if (g_levelActors[g_unk52FBC4].scale.x >= 4096)
				{
					g_levelActors[g_unk52FBC4].scale.x = 4096;
					g_levelActors[g_unk52FBC4].scaleControl = 0;
				}

				g_levelActors[g_unk52FBC4].scale.y = g_levelActors[g_unk52FBC4].scale.x;
				g_levelActors[g_unk52FBC4].scale.z = g_levelActors[g_unk52FBC4].scale.x;
			}

			if (g_unk52FC04 > 1 && g_unk52FC04 < 4)
			{
				g_unk52FBD0 -= Renderer::g_frameDelta;

				if (g_unk52FBD0 <= 0)
				{
					g_unk52FBD0 = 30;

					if (g_levelActors[g_unk52FBC8].actorPhase <= 0 && g_levelActors[g_unk52FBC4].actorPhase <= 0)
					{
						g_unk52FBBC = 0;
					}
					else
					{
						int32_t dx;
						int32_t dz;
						int32_t dist;

						if (g_levelActors[g_unk52FBC8].actorPhase <= 0)
						{
							dist = 0x7FFFFFFF;
						}
						else
						{
							dx = (Camera::g_activeCameraTransform.pos.x - g_levelActors[g_unk52FBC8].transform.pos.x) >> 8;
							dz = (Camera::g_activeCameraTransform.pos.z - g_levelActors[g_unk52FBC8].transform.pos.z) >> 8;
							dist = dx * dx + dz * dz;
						}

						if (g_levelActors[g_unk52FBC4].actorPhase <= 0)
						{
							dist = 0;
							dx = 64;
							dz = 64;
						}
						else
						{
							dx = (Camera::g_activeCameraTransform.pos.x - g_levelActors[g_unk52FBC4].transform.pos.x) >> 8;
							dz = (Camera::g_activeCameraTransform.pos.z - g_levelActors[g_unk52FBC4].transform.pos.z) >> 8;
						}

						if (dist < dx * dx + dz * dz)
							g_unk52FBBC = g_unk52FBC8;
						else
							g_unk52FBBC = g_unk52FBC4;
					}
				}

				if (g_unk52FBBC != 0)
				{
					Camera::g_cameraFocusPos.x = g_levelActors[g_unk52FBBC].transform.pos.x;
					Camera::g_cameraFocusPos.y = g_levelActors[g_unk52FBBC].transform.pos.y - 0x2000;
					Camera::g_cameraFocusPos.z = g_levelActors[g_unk52FBBC].transform.pos.z;
				}
				else
				{
					Camera::g_cameraFocusPos.x = g_levelActors[0].transform.pos.x;
					Camera::g_cameraFocusPos.y = g_levelActors[0].transform.pos.y - 0x4000;
					Camera::g_cameraFocusPos.z = g_levelActors[0].transform.pos.z;
				}
			}

			if (g_unk52FC04 == 2 || g_unk52FC04 == 3)
				g_hudWidgetTimers[7] = 90;

			g_bossHealthBar = 54 * (g_levelActors[0].actorPhase - 10) / 16;
		}
	}
}
