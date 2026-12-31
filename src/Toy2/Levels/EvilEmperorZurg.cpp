#include "Toy2/Levels/EvilEmperorZurg.h"

#include "Toy2/Toy2.h"
#include "Toy2/Camera.h"
#include "Toy2/Collectables.h"
#include "Toy2/Lighting.h"
#include "Toy2/MoveableObject.h"

#include "Nu3D/Math.h"

#include "Renderer/Renderer.h"
#include "Renderer/LensFlare.h"

#include "AudioManager/AudioManager.h"
#include "Random.h"
#include "SaveManager.h"

namespace Toy2
{
	namespace EvilEmperorZurg
	{
		// GLOBAL: TOY2 0x0052FE00
		int32_t g_lastBossPhase;

		// GLOBAL: TOY2 0x0052FE04
		int32_t g_hitFlashTimer;

		// GLOBAL: TOY2 0x0052FE08
		int32_t g_tauntTimer;

		// GLOBAL: TOY2 0x0052FE20
		int32_t g_introSoundTimer;

		// GLOBAL: TOY2 0x0052FE24
		int32_t g_bossState;

		// GLOBAL: TOY2 0x0052FE28
		int32_t g_tintBlink;

		// GLOBAL: TOY2 0x0052FE2C
		int32_t g_fallSpeed;

		// GLOBAL: TOY2 0x0052FE30
		int32_t g_attackTimer;

		// FUNCTION: TOY2 0x0042B300 [MATCHED]
		void Initialize()
		{
			MoveableObject::InitTable(0);
			Collectables::Init(0, 0);

			g_lastBossPhase = g_levelActors[0].actorPhase;

			g_levelActors[0].actorFlags |= Actor::ACTOR_NO_DESPAWN;
			g_levelActors[0].transform.pos.y -= 163840;
			g_levelActors[0].motionTargetPos.y = g_levelActors[0].transform.pos.y;

			g_tauntTimer = 300;
			g_introSoundTimer = 120;
			g_bossState = 0;
			g_tintBlink = 0;
			g_hitFlashTimer = 0;
			g_attackTimer = 260;

			Actor::g_unk52FE34 = 0;

			g_levelActors[0].transform.angles.yaw = 3072;
			g_levelActors[0].transform.pos.z += 0x10000;
			g_levelActors[0].creatureRam->rotSpeed = 0;
		}

		// FUNCTION: TOY2 0x0042B2D0 [MATCHED]
		void BuzzRespawn()
		{
			g_buzzActor.respawnPos.x = -121468;
			g_buzzActor.respawnPos.y = -76752;
			g_buzzActor.respawnPos.z = 63129;
			g_buzzActor.respawnYawAngle = 1024;
		}

		// FUNCTION: TOY2 0x0042B3A0 [MATCHED]
		void Interactions()
		{
			AudioManager::PlaySoundEffect(103, 0);

			int32_t nearestDist = 0x7FFFFFFF;
			int32_t spawnType = 0;
			int32_t nearestIndex;

			for (int32_t i = 0; i < Levels::g_recordData[0]->recordCount; i++)
			{
				int32_t x = 32 * Levels::g_recordData[0]->data[i].x;
				int32_t y = 32 * Levels::g_recordData[0]->data[i].y;
				int32_t z = 32 * Levels::g_recordData[0]->data[i].z;
				int32_t dx = (Camera::g_activeCameraTransform.pos.x - x) >> 8;
				int32_t dy = (Camera::g_activeCameraTransform.pos.y - y) >> 8;
				int32_t dz = (Camera::g_activeCameraTransform.pos.z - z) >> 8;

				if (dx * dx + dy * dy + dz * dz < 1000000)
				{
					Renderer::LensFlare::RegisterLight(x, y, z, 128, 128, 128, 64);

					dx = (g_buzzActor.transform.pos.x - x) >> 8;
					dy = (g_buzzActor.transform.pos.y - y - 0x2000) >> 8;
					dz = (g_buzzActor.transform.pos.z - z) >> 8;

					if (dx * dx + dy * dy + dz * dz < nearestDist)
					{
						nearestDist = dx * dx + dy * dy + dz * dz;
						nearestIndex = i;
					}
				}
			}

			if (nearestDist < 0x10000)
			{
				Lighting::g_dynamicLights[1].pos.x = 32 * Levels::g_recordData[0]->data[nearestIndex].x;
				Lighting::g_dynamicLights[1].pos.y = 32 * Levels::g_recordData[0]->data[nearestIndex].y;
				Lighting::g_dynamicLights[1].pos.z = 32 * Levels::g_recordData[0]->data[nearestIndex].z;
				Lighting::g_dynamicLights[1].colorR = -1;
				Lighting::g_dynamicLights[1].colorG = -1;
				Lighting::g_dynamicLights[1].colorB = -1;
				Lighting::g_dynamicLights[1].lifetime = 1;
				Lighting::g_dynamicLights[1].groupId = (int32_t)&Levels::g_recordData[0]->data[nearestIndex];
			}
			else
			{
				Lighting::g_dynamicLights[1].lifetime = 0;
			}

			g_tintBlink = (g_tintBlink - 1) & 1;

			if (g_bossState >= 2)
			{
				g_hitFlashTimer -= Renderer::g_frameDelta;

				if (g_hitFlashTimer < 0)
				{
					g_hitFlashTimer = 0;
					g_levelActors[0].creatureRam->defenseMode = 6;
					g_levelActors[0].useTint = 0;
				}
				else if (g_tintBlink)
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
			}

			if (g_bossState == 0 && g_buzzActor.transform.pos.x > -101163)
			{
				AudioManager::PlayMusicLooping(g_levelIndex);
				g_bossState = 1;
				Camera::BeginScriptedCutsceneAtPoint(&g_levelActors[0].transform.pos, 300, 16);

				Camera::g_cutsceneFocusPos.y = g_levelActors[0].transform.pos.y - 0x4000;
				Camera::g_cutsceneEyePos.x = g_levelActors[0].transform.pos.x - 0x3000;
				Camera::g_cutsceneEyePos.y = g_levelActors[0].transform.pos.y - 0x5000;
				Camera::g_cutsceneEyePos.z = g_levelActors[0].transform.pos.z;

				AudioManager::PlaySoundEffect(216, SOUND_NO_POSITION);
			}

			if (g_bossState == 1)
			{
				if (g_introSoundTimer > 0)
				{
					g_introSoundTimer -= Renderer::g_frameDelta;

					if (g_introSoundTimer <= 0)
						AudioManager::Preset::PlayOneShotSound(185, g_levelActors);
				}

				if (g_buzzActor.transform.pos.y > -70000)
				{
					g_buzzActor.transform.pos.x = -121468;
					g_buzzActor.transform.pos.y = -76752;
					g_buzzActor.transform.pos.z = 63129;
				}

				if (Camera::g_cutsceneTimer)
				{
					g_levelActors[0].transform.pos.y += Renderer::g_frameDelta * 512;
					Camera::g_cutsceneEyePos.y += Renderer::g_frameDelta * 544;
					Camera::g_cutsceneEyePos.x += Renderer::g_frameDelta * -32;

					if (Camera::g_cutsceneTimer < 180)
						Camera::g_cutsceneEyePos.x += Renderer::g_frameDelta * -336;

					g_levelActors[0].motionTargetPos.y = g_levelActors[0].transform.pos.y;
					Camera::g_cutsceneFocusPos.y = g_levelActors[0].transform.pos.y - 0x4000;
				}
				else
				{
					g_bossState = 2;
					g_levelActors[0].actorFlags |= Actor::ACTOR_LOCKED_MOVE | Actor::ACTOR_GROUNDED;
					g_levelActors[0].creatureRam->rotSpeed = 10;
					g_levelActors[0].creatureRam->defenseMode = 6;
				}
			}

			if (g_bossState == 2)
			{
				g_tauntTimer -= Renderer::g_frameDelta;

				if (g_tauntTimer < 0)
				{
					g_tauntTimer = 2 * *g_randDatBufferPtr++ + 400;
					AudioManager::Preset::PlayOneShotSound((*g_randDatBufferPtr++ & 3) + 186, g_levelActors);
				}

				Camera::g_cameraFocusPos.x = g_levelActors[0].transform.pos.x;
				Camera::g_cameraFocusPos.y = g_levelActors[0].transform.pos.y;
				Camera::g_cameraFocusPos.z = g_levelActors[0].transform.pos.z;
				g_hudWidgetTimers[7] = 90;

				if (g_levelActors[0].actorPhase != g_lastBossPhase)
				{
					if ((*g_randDatBufferPtr++ & 3) == 0)
						AudioManager::Preset::PlayOneShotSound(217, (CreatureActor*)&g_buzzActor);

					g_lastBossPhase = g_levelActors[0].actorPhase;
					g_hitFlashTimer = 60;
					g_levelActors[0].creatureRam->defenseMode = 4;

					if (g_levelActors[0].actorPhase < 10 && g_bossState == 2)
					{
						g_bossState = 3;
						Camera::BeginScriptedCutsceneAtPoint(&g_levelActors[0].transform.pos, 300, 16);

						Camera::g_cutsceneFocusPos.y = g_levelActors[0].transform.pos.y - 0x4000;
						Camera::g_cutsceneEyePos.x = g_levelActors[0].transform.pos.x + Numerics::g_sinCosLUT[g_levelActors[0].transform.angles.yaw];
						Camera::g_cutsceneEyePos.y = g_levelActors[0].transform.pos.y - 0x4000;
						Camera::g_cutsceneEyePos.z =
							g_levelActors[0].transform.pos.z + Numerics::g_sinCosLUT[(g_levelActors[0].transform.angles.yaw + 1024) & 0xFFF];

						Actor::SetAnimation(g_levelActors, 2, 25);
						g_levelActors[0].actorFlags &= ~(Actor::ACTOR_LOCKED_MOVE | Actor::ACTOR_GROUNDED);
						g_attackTimer = 30;
						g_levelActors[0].groundAnimSpeed = -64;
						g_levelActors[0].airAnimSpeed = -64;
						g_levelActors[0].creatureRam->latSpeedNoTarget = 32;
						g_levelActors[0].creatureRam->latSpeedTarget = 32;

						SaveManager::g_save0Data.tokens[g_levelFileIndex] = 0x80;
						AudioManager::Preset::PlayOneShotSound(192, g_levelActors);
					}
					else
					{
						AudioManager::Preset::PlayOneShotSound((*g_randDatBufferPtr++ & 1) + 190, g_levelActors);
						g_attackTimer = 0;

						Actor::g_unk52FE34 = 1;
						Actor::SetAnimation(g_levelActors, 1, 2);

						g_levelActors[0].groundAnimSpeed = -32;
						g_levelActors[0].airAnimSpeed = -32;
					}
				}

				int32_t lastTimer = g_attackTimer;
				g_attackTimer -= Renderer::g_frameDelta;

				if (g_attackTimer < 0)
				{
					int32_t yaw = g_levelActors[0].transform.angles.yaw + 512;
					g_attackTimer = 302;

					if (*g_randDatBufferPtr++ < 128)
						yaw -= 1024;

					g_levelActors[0].velX = Numerics::g_sinCosLUT[yaw] >> 3;
					g_levelActors[0].velForward = Numerics::g_sinCosLUT[(yaw + 1024) & 0xFFF] >> 3;
				}
				else
				{
					if (lastTimer > 200 && g_attackTimer <= 200)
					{
						Actor::SetAnimation(g_levelActors, 0, 24);
						g_levelActors[0].groundAnimSpeed = -64;
						g_levelActors[0].airAnimSpeed = -64;
					}

					if (lastTimer > 146 && g_attackTimer <= 146)
						spawnType = 1;

					if (lastTimer > 138 && g_attackTimer <= 138)
						spawnType = 2;

					if (lastTimer > 126 && g_attackTimer <= 126)
						spawnType = 1;

					if (spawnType)
					{
						Vector3IPSX spawnPos;
						spawnPos.x = -250;
						spawnPos.y = -250;
						spawnPos.z = 0;
						Actor::ResolveBoneAttachmentPos(&spawnPos, g_levelActors, 1);

						if (Actor::g_unk52FE34 || (g_levelActors[0].actorPhase < 20 && spawnType == 2))
							Nu3D::Particles::SpawnInstance(spawnPos.x, spawnPos.y, spawnPos.z, 0, -2, 0, 4 * g_levelActors[0].transform.angles.yaw, 0, 0, 109);
						else
							Nu3D::Particles::SpawnInstance(
								spawnPos.x,
								spawnPos.y,
								spawnPos.z,
								Numerics::g_sinCosLUT[(g_levelActors[0].transform.angles.yaw - 128) & 0xFFF] >> 2,
								1024,
								Numerics::g_sinCosLUT[g_levelActors[0].transform.angles.yaw + 896] >> 2,
								256,
								0,
								0,
								108);

						AudioManager::PlaySoundEffect(157, &g_levelActors[0].transform.pos);
					}

					if (lastTimer > 104 && g_attackTimer <= 104)
					{
						Actor::g_unk52FE34 = 0;
						Actor::SetAnimation(g_levelActors, 1, 2);
						g_levelActors[0].groundAnimSpeed = -32;
						g_levelActors[0].airAnimSpeed = -32;
					}
				}
			}

			if (g_bossState == 3)
			{
				if (g_buzzActor.transform.pos.y > -70000)
				{
					g_buzzActor.transform.pos.x = -121468;
					g_buzzActor.transform.pos.y = -76752;
					g_buzzActor.transform.pos.z = 63129;
				}

				int32_t dx = (-48508 - g_levelActors[0].transform.pos.x) >> 5;
				int32_t dz = (153 - g_levelActors[0].transform.pos.z) >> 5;
				
				g_levelActors[0].targetYaw = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;

				if (! Actor::IsInsideBounds(&g_levelActors[0].transform.pos, -153302, 57514, -111593, 111255))
				{
					g_levelActors[0].creatureRam->rotSpeed = 0;

					int16_t* yaw = &g_levelActors[0].transform.angles.yaw;

					*yaw += 16 * Renderer::g_frameDelta;
					*yaw &= 0xFFF;

					if (g_levelActors[0].transform.pos.y < 170000)
					{
						g_levelActors[0].transform.pos.y += Renderer::g_frameDelta * g_fallSpeed;

						if (g_levelActors[0].transform.pos.y >= 170000)
							AudioManager::PlaySoundEffect(159, 0);

						g_levelActors[0].motionTargetPos.y = g_levelActors[0].transform.pos.y;
						g_fallSpeed += 64;
					}

					if (g_levelActors[0].transform.pos.y > 70000)
					{
						AudioManager::PlaySoundEffect(158, SOUND_NO_POSITION);

						if (g_levelActors[0].transform.pos.y > 70000 && g_tickState[4] && Camera::g_cutsceneTimer > 50)
						{
							int32_t flags = 16 * *g_randDatBufferPtr++;
							Nu3D::Particles::SpawnInstance(
								g_levelActors[0].transform.pos.x, 80000, g_levelActors[0].transform.pos.z, 0, -9216, 0, 0, flags, 128, 112);
						}
					}
				}
				else
				{
					g_levelActors[0].velX = -Numerics::g_sinCosLUT[g_levelActors[0].targetYaw] >> 4;
					g_levelActors[0].velForward = -Numerics::g_sinCosLUT[(g_levelActors[0].targetYaw + 1024) & 0xFFF] >> 4;
				}

				Camera::g_cutsceneFocusPos.x = g_levelActors[0].transform.pos.x;
				Camera::g_cutsceneFocusPos.y = g_levelActors[0].transform.pos.y - 0x4000;
				Camera::g_cutsceneFocusPos.z = g_levelActors[0].transform.pos.z;

				int32_t divisor = g_fallSpeed / 64;

				if (divisor == 0)
					divisor = 1;
				else if (divisor > 8)
					divisor = 8;

				Camera::g_cutsceneEyePos.x = g_levelActors[0].transform.pos.x + Numerics::g_sinCosLUT[g_levelActors[0].transform.angles.yaw] / divisor;
				Camera::g_cutsceneEyePos.y = -100576;
				Camera::g_cutsceneEyePos.z =
					g_levelActors[0].transform.pos.z + Numerics::g_sinCosLUT[(g_levelActors[0].transform.angles.yaw + 1024) & 0xFFF] / divisor;

				if (Camera::g_cutsceneTimer == 0)
				{
					g_tokenCollectState = 1;
					g_bossState = 4;
				}
			}

			g_bossHealthBar = 54 * (g_levelActors[0].actorPhase - 9) / 20;

			int32_t dx = (-48508 - g_levelActors[0].transform.pos.x) >> 5;
			int32_t dz = (153 - g_levelActors[0].transform.pos.z) >> 5;

			if (dx * dx + dz * dz < 1638400)
			{
				int32_t angle = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;

				g_levelActors[0].transform.pos.x = -48508 - ((1280 * Numerics::g_sinCosLUT[angle]) >> 9);
				g_levelActors[0].transform.pos.z = 153 - ((1280 * Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF]) >> 9);
			}
		}

	}
}
