#include "Toy2/Levels/FinalShowdown.h"

#include "Toy2/Toy2.h"
#include "Toy2/Camera.h"
#include "Toy2/Collectables.h"
#include "Toy2/Lighting.h"
#include "Toy2/MoveableObject.h"

#include "Nu3D/Link.h"
#include "Nu3D/Math.h"

#include "Renderer/Renderer.h"
#include "Renderer/LensFlare.h"

#include "AudioManager/AudioManager.h"
#include "SaveManager.h"
#include "Nullsub.h"

namespace Toy2
{
	namespace FinalShowdown
	{
		// GLOBAL: TOY2 0x0052FFF0
		int32_t g_bounceIndex;

		// GLOBAL: TOY2 0x0052FFF8
		int32_t g_introTimer;

		// GLOBAL: TOY2 0x00530000
		int32_t g_swayDelay;

		// GLOBAL: TOY2 0x00530010
		int32_t g_unused1;

		// GLOBAL: TOY2 0x00530014
		int32_t g_lastIntroTimer;

		// GLOBAL: TOY2 0x00530024
		int32_t g_bounceTiltPhase;

		// GLOBAL: TOY2 0x00530048
		int32_t g_bounceRestY;

		// GLOBAL: TOY2 0x00530058
		int32_t g_bounceVelocity;

		// GLOBAL: TOY2 0x00530068
		int32_t g_swayPhase;

		// GLOBAL: TOY2 0x00530038
		Vector3I g_bounceStartPos;

		// GLOBAL: TOY2 0x0052FFF4
		int32_t g_lastDefeatedBoss;

		// GLOBAL: TOY2 0x0052FFFC
		int32_t g_prospectorTauntTimer;

		// GLOBAL: TOY2 0x00530004
		int32_t g_gunslingerState;

		// GLOBAL: TOY2 0x00530008
		int32_t g_blacksmithState;

		// GLOBAL: TOY2 0x0053000C
		int32_t g_prospectorState;

		// GLOBAL: TOY2 0x00530018
		int32_t g_blacksmithFlashTimer;

		// GLOBAL: TOY2 0x0053001C
		int32_t g_prospectorFlashTimer;

		// GLOBAL: TOY2 0x00530020
		int32_t g_gunslingerFlashTimer;

		// GLOBAL: TOY2 0x00530028
		int32_t g_blacksmithLastPhase;

		// GLOBAL: TOY2 0x0053002C
		int32_t g_prospectorLastPhase;

		// GLOBAL: TOY2 0x00530030
		int32_t g_gunslingerLastPhase;

		// GLOBAL: TOY2 0x0053004C
		int32_t g_prospectorFlash;

		// GLOBAL: TOY2 0x00530050
		int32_t g_gunslingerFlash;

		// GLOBAL: TOY2 0x00530054
		int32_t g_blacksmithFlash;

		// GLOBAL: TOY2 0x0053005C
		int32_t g_prospectorAttackTimer;

		// GLOBAL: TOY2 0x00530060
		int32_t g_blacksmithAttackTimer;

		// GLOBAL: TOY2 0x00530064
		int32_t g_fightProgress;

		// FUNCTION: TOY2 0x0042FAA0 [MATCHED]
		void Initialize()
		{
			MoveableObject::InitTable(0);
			Collectables::Init(0, 0);
			Nullsub2(18, 17);

			g_prospectorTauntTimer = 200;

			g_blacksmithState = 0;
			g_blacksmithFlashTimer = 0;
			g_blacksmithFlash = 0;
			g_blacksmithAttackTimer = 0;
			g_blacksmithLastPhase = g_levelActors[0].actorPhase;

			g_prospectorState = 0;
			g_prospectorFlashTimer = 0;
			g_prospectorFlash = 0;
			g_prospectorAttackTimer = 0;
			g_prospectorLastPhase = g_levelActors[2].actorPhase;

			g_gunslingerState = 0;
			g_gunslingerFlashTimer = 0;
			g_gunslingerFlash = 0;
			g_gunslingerLastPhase = g_levelActors[1].actorPhase;

			g_unused1 = 0;
			g_fightProgress = 0;
			g_lastDefeatedBoss = 0;
			g_swayPhase = 1024;
			g_swayDelay = 240;
			g_introTimer = 0;
			g_lastIntroTimer = 0;
			g_bounceVelocity = 0;
			g_bounceIndex = 0;
			g_bounceTiltPhase = 0;

			Nu3D::Link::GetCurrentPosFixed(0, &g_bounceStartPos);

			g_bounceRestY = g_bounceStartPos.y;

			g_levelActors[0].targetYaw = 1024;
			g_levelActors[0].transform.angles.yaw = 1024;

			g_levelActors[1].targetYaw = 1024;
			g_levelActors[1].transform.angles.yaw = 1024;

			g_levelActors[2].targetYaw = 1024;
			g_levelActors[2].transform.angles.yaw = 1024;

			g_levelActors[0].actorPhase = 0;
			g_levelActors[1].actorPhase = 0;
			g_levelActors[2].actorPhase = 0;

			g_levelActors[0].transform.pos.x = -207981;
			g_levelActors[0].transform.pos.y = -37590;
			g_levelActors[0].transform.pos.z = -5365;

			g_levelActors[1].transform.pos.x = -206796;
			g_levelActors[1].transform.pos.y = -37594;
			g_levelActors[1].transform.pos.z = -17869;

			g_levelActors[2].transform.pos.x = -207807;
			g_levelActors[2].transform.pos.y = -37595;
			g_levelActors[2].transform.pos.z = -33361;

			g_levelActors[0].respawnDelay = 10000;
			g_levelActors[1].respawnDelay = 10000;
			g_levelActors[2].respawnDelay = 10000;
			g_levelActors[3].respawnDelay = 10000;
			g_levelActors[4].respawnDelay = 10000;
		}

		// FUNCTION: TOY2 0x0042FC50 [MATCHED]
		void Interactions()
		{
			if (g_introTimer)
			{
				g_lastIntroTimer = g_introTimer;

				if (g_introTimer < 1000)
					g_introTimer += Renderer::g_frameDelta;

				if (g_introTimer > 150 && g_lastIntroTimer <= 150)
					AudioManager::Preset::PlayOneShotSound(205, &g_levelActors[3]);

				if (g_introTimer > 280 && g_lastIntroTimer <= 280)
				{
					g_bounceVelocity = -3072;
					g_bounceTiltPhase = 2048;
					g_bounceIndex = 0;

					g_levelActors[3].gravityVel = -768;
					g_levelActors[4].gravityVel = -1024;
					AudioManager::PlaySoundEffect(47, 0);
				}

				if (g_introTimer > 335 && g_lastIntroTimer <= 335)
				{
					g_bounceVelocity = -3072;
					g_bounceTiltPhase = 2048;
					g_bounceIndex = 1;

					g_levelActors[3].gravityVel = -1024;
					g_levelActors[4].gravityVel = -768;
					AudioManager::PlaySoundEffect(47, 0);
				}

				if (g_introTimer > 360 && g_lastIntroTimer <= 360)
				{
					g_bounceVelocity = -3072;
					g_bounceTiltPhase = 2048;
					g_bounceIndex = 2;

					g_levelActors[3].gravityVel = -1792;
					g_levelActors[3].velX = -1024;
					g_levelActors[3].motionTargetPos.y = 0;

					g_levelActors[4].gravityVel = -1920;
					g_levelActors[4].velX = -1024;
					g_levelActors[4].motionTargetPos.y = 0;

					AudioManager::PlaySoundEffect(47, 0);
				}

				if (g_introTimer > 430 && g_lastIntroTimer <= 430)
				{
					g_bounceVelocity = -3072;
					g_bounceTiltPhase = 2048;
					g_bounceIndex = 3;

					g_levelActors[0].gravityVel = -1792;
					g_levelActors[1].gravityVel = -1536;
					g_levelActors[2].gravityVel = -2048;

					g_levelActors[0].actorPhase = 29;
					g_levelActors[1].actorPhase = 29;
					g_levelActors[2].actorPhase = 29;
					g_levelActors[3].actorPhase = 0;
					g_levelActors[4].actorPhase = 0;

					AudioManager::PlaySoundEffect(10, 0);
				}

				g_bounceVelocity += 512;

				if (g_bounceVelocity > 3072)
					g_bounceVelocity = 3072;

				Vector3IPSX linkPos;
				Nu3D::Link::GetCurrentPosFixed(0, &linkPos);
				linkPos.y += g_bounceVelocity;

				if (linkPos.y > g_bounceRestY)
					linkPos.y = g_bounceRestY;

				Nu3D::Link::SetPositionRawAndCommit(0, linkPos.x >> 5, linkPos.y >> 5, linkPos.z >> 5);
				Nu3D::Link::SetPositionRawAndCommit(1, linkPos.x >> 7, linkPos.y >> 7, linkPos.z >> 7);
				Nu3D::Link::SetPositionRawAndCommit(3, linkPos.x >> 5, linkPos.y >> 5, linkPos.z >> 5);
				Nu3D::Link::SetPositionRawAndCommit(4, linkPos.x >> 7, linkPos.y >> 7, linkPos.z >> 7);

				if (g_bounceTiltPhase)
				{
					g_bounceTiltPhase -= 256;

					if (g_bounceTiltPhase < 0)
						g_bounceTiltPhase = 0;

					switch (g_bounceIndex)
					{
						case 0:
							Nu3D::Link::SetRotationAbsolute8bit(0, Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 7, 0, 0);
							Nu3D::Link::SetRotationAbsolute8bit(1, Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 7, 0, 0);
							Nu3D::Link::SetRotationAbsolute8bit(2, Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 7, 0, 0);
							Nu3D::Link::SetRotationAbsolute8bit(3, Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 7, 0, 0);
							break;
						case 1:
							Nu3D::Link::SetRotationAbsolute8bit(0, 0, 0, -Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 8);
							Nu3D::Link::SetRotationAbsolute8bit(1, 0, 0, -Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 8);
							Nu3D::Link::SetRotationAbsolute8bit(2, 0, 0, -Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 8);
							Nu3D::Link::SetRotationAbsolute8bit(3, 0, 0, -Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 8);
							break;
						case 2:
							Nu3D::Link::SetRotationAbsolute8bit(0, -Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 7, 0, 0);
							Nu3D::Link::SetRotationAbsolute8bit(1, -Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 7, 0, 0);
							Nu3D::Link::SetRotationAbsolute8bit(2, -Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 7, 0, 0);
							Nu3D::Link::SetRotationAbsolute8bit(3, -Numerics::g_sinCosLUT[g_bounceTiltPhase & 0xFFF] >> 7, 0, 0);
							break;
						case 3:
							Nu3D::Link::SetRotationAbsolute8bit(0, 0, 0, -Numerics::g_sinCosLUT[((g_bounceTiltPhase >> 1) + 1024) & 0xFFF] >> 4);
							Nu3D::Link::SetRotationAbsolute8bit(1, 0, 0, -Numerics::g_sinCosLUT[((g_bounceTiltPhase >> 1) + 1024) & 0xFFF] >> 4);
							break;
						default:
							break;
					}
				}
			}

			if (g_buzzActor.transform.pos.x < -93145 && ! g_introTimer)
			{
				g_introTimer = 80;
				Camera::BeginScriptedCutsceneAtPoint(&g_bounceStartPos, 480, 56);
				Camera::g_cutsceneEyePos.y -= 0x4000;
				Camera::g_cutsceneFocusPos.y -= 0x2000;
				Camera::InitCutsceneCamera(&Camera::g_cutsceneFocusPos, &Camera::g_cutsceneEyePos);
			}

			if (Camera::g_cutsceneTimer > 240 && Camera::g_cutsceneTimer < 360 && g_fightProgress < 3)
				Camera::g_cutsceneEyePos.x += 384 * Renderer::g_frameDelta;

			if (g_introTimer && Camera::g_cutsceneTimer < 30 && g_blacksmithState == 0)
			{
				AudioManager::PlayMusicLooping(g_levelIndex);
				g_blacksmithState = 2;
				g_prospectorState = 2;
				g_gunslingerState = 2;

				g_levelActors[0].scriptWaitTimer = 0;
				g_levelActors[0].movementData = Actor::g_movementData[39] + 14;
				g_levelActors[0].creatureRam->initialFacingAngle = 0;

				g_levelActors[1].scriptWaitTimer = 0;
				g_levelActors[1].movementData = Actor::g_movementData[33] + 14;
				g_levelActors[1].creatureRam->initialFacingAngle = 0;

				g_levelActors[2].scriptWaitTimer = 0;
				g_levelActors[2].movementData = Actor::g_movementData[41] + 14;
				g_levelActors[2].creatureRam->initialFacingAngle = 0;

				g_levelActors[0].gravityVel = -1536;
				g_levelActors[1].gravityVel = -2048;
				g_levelActors[2].gravityVel = -1792;

				g_levelActors[0].velX = 1024;
				g_levelActors[1].velX = 1024;
				g_levelActors[2].velX = 1024;

				AudioManager::PlaySoundEffect(14, 0);
				AudioManager::Preset::PlayOneShotSound(199, &g_levelActors[2]);
			}

			if (g_blacksmithState > 0)
			{
				// push the bosses apart when two of them get too close to each other
				int32_t dx = (g_levelActors[0].transform.pos.x - g_levelActors[1].transform.pos.x) >> 5;
				int32_t dy = (g_levelActors[0].transform.pos.y - g_levelActors[1].transform.pos.y) >> 5;
				int32_t dz = (g_levelActors[0].transform.pos.z - g_levelActors[1].transform.pos.z) >> 5;

				if (dx * dx + dy * dy + dz * dz < 0x40000)
				{
					int32_t angle = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;
					g_levelActors[1].transform.pos.x = g_levelActors[0].transform.pos.x - ((Numerics::g_sinCosLUT[angle] * 512) >> 9);
					g_levelActors[1].transform.pos.z = g_levelActors[0].transform.pos.z - ((Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF] * 512) >> 9);
				}

				dx = (g_levelActors[1].transform.pos.x - g_levelActors[2].transform.pos.x) >> 5;
				dy = (g_levelActors[1].transform.pos.y - g_levelActors[2].transform.pos.y) >> 5;
				dz = (g_levelActors[1].transform.pos.z - g_levelActors[2].transform.pos.z) >> 5;

				if (dx * dx + dy * dy + dz * dz < 0x40000)
				{
					int32_t angle = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;
					g_levelActors[2].transform.pos.x = g_levelActors[1].transform.pos.x - ((Numerics::g_sinCosLUT[angle] * 512) >> 9);
					g_levelActors[2].transform.pos.z = g_levelActors[1].transform.pos.z - ((Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF] * 512) >> 9);
				}

				dx = (g_levelActors[0].transform.pos.x - g_levelActors[2].transform.pos.x) >> 5;
				dy = (g_levelActors[0].transform.pos.y - g_levelActors[2].transform.pos.y) >> 5;
				dz = (g_levelActors[0].transform.pos.z - g_levelActors[2].transform.pos.z) >> 5;

				if (dx * dx + dy * dy + dz * dz < 0x40000)
				{
					int32_t angle = Nu3D::Math::CartesianToFixedAngle(dx, dz) & 0xFFF;
					g_levelActors[2].transform.pos.x = g_levelActors[0].transform.pos.x - ((Numerics::g_sinCosLUT[angle] * 512) >> 9);
					g_levelActors[2].transform.pos.z = g_levelActors[0].transform.pos.z - ((Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF] * 512) >> 9);
				}
			}

			int32_t phase = 1024;

			if (g_blacksmithState > 0)
			{
				g_swayDelay -= Renderer::g_frameDelta;

				if (g_swayDelay <= 0)
				{
					g_swayDelay = 0;
					g_swayPhase += 8 * Renderer::g_frameDelta;

					if (g_swayPhase >= 12288)
						g_swayPhase = 0;

					if (g_swayPhase < 2048)
						phase = g_swayPhase;
					else if (g_swayPhase < 6144)
						phase = 2048;
					else if (g_swayPhase < 8192)
						phase = g_swayPhase - 4096;
					else
						phase = 0;
				}
			}

			int32_t roll = Numerics::g_sinCosLUT[(phase + 1024) & 0xFFF] >> 6;
			AudioManager::g_pitchArray[0] = 8 * (384 - roll);
			roll &= 0xFFF;

			AudioManager::PlaySoundEffect(168, 0);

			if (Camera::g_cameraState)
				roll = 0;

			Camera::g_gameplayCameraState.roll = roll;

			if (g_blacksmithState)
			{
				g_hudWidgetTimers[7] = 90;
				g_bossHealthBar = 54 * (g_levelActors[1].actorPhase + g_levelActors[2].actorPhase + g_levelActors[0].actorPhase - 27) / 60;
			}

			if (g_fightProgress == 3)
			{
				g_fightProgress = 4;
				Camera::BeginScriptedCutsceneAtPoint(&g_levelActors[g_lastDefeatedBoss].transform.pos, 120, 32);
				Camera::g_cutsceneFocusPos.y -= 0x2000;
				Camera::g_cutsceneEyePos.y -= 0x8000;
			}

			if (g_fightProgress == 4 && Camera::g_cutsceneTimer == 0)
			{
				g_levelActors[3].transform.angles.yaw = 1024;
				g_levelActors[3].targetYaw = 1024;

				g_levelActors[4].transform.angles.yaw = 1024;
				SaveManager::g_save0Data.tokens[g_levelFileIndex] = 0x80;
				g_levelActors[4].targetYaw = 1024;

				g_fightProgress = 5;
				g_levelActors[3].transform.pos.x = -320736;
				g_levelActors[3].transform.pos.y = -48256;
				g_levelActors[3].transform.pos.z = 5344;

				g_levelActors[4].transform.pos.x = -289092;
				g_levelActors[4].transform.pos.y = -46720;
				g_levelActors[4].transform.pos.z = -7146;

				g_levelActors[3].actorPhase = 1;
				g_levelActors[4].actorPhase = 1;

				g_levelActors[3].motionTargetPos.y = -48256;
				g_levelActors[4].motionTargetPos.y = -46720;

				Camera::BeginScriptedCutsceneAtPoint(&g_levelActors[4].transform.pos, 300, 64);

				Camera::g_cutsceneFocusPos.y -= 0x2000;
				Camera::g_cutsceneEyePos.x = Camera::g_cutsceneFocusPos.x + 12288;
				Camera::g_cutsceneEyePos.y = Camera::g_cutsceneFocusPos.y - 4096;
				Camera::g_cutsceneEyePos.z = Camera::g_cutsceneFocusPos.z - 4096;

				Camera::InitCutsceneCamera(&Camera::g_cutsceneFocusPos, &Camera::g_cutsceneEyePos);
				g_levelTransition = 1;
				g_levelTransitionTimer = 240;
			}

			if (g_fightProgress == 5)
				Camera::g_cutsceneEyePos.z += 32 * Renderer::g_frameDelta;

			int32_t nearestDist = 0x7FFFFFFF;
			int32_t nearestIndex;

			for (int32_t i = 0; i < Levels::g_recordData[0]->recordCount; i++)
			{
				int32_t x = 32 * Levels::g_recordData[0]->data[i].x;
				int32_t y = 32 * Levels::g_recordData[0]->data[i].y;
				int32_t z = 32 * Levels::g_recordData[0]->data[i].z;
				
				int32_t dx = (Camera::g_activeCameraTransform.pos.x - x) >> 8;
				int32_t dy = (Camera::g_activeCameraTransform.pos.y - y) >> 8;
				int32_t dz = (Camera::g_activeCameraTransform.pos.z - z) >> 8;

				if (dx * dx + dy * dy + dz * dz < 0x100000)
				{
					int32_t green;
					int32_t blue;

					if (i == 2)
					{
						green = 0;
						blue = 0;
					}
					else
					{
						green = 128;
						blue = 128;
					}

					Renderer::LensFlare::RegisterLight(x, y, z, 128, green, blue, 128);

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

			if (g_levelActors[0].transform.pos.x < -179670 && g_levelActors[0].velX < 0)
				g_levelActors[0].transform.pos.x = -179670;

			if (g_levelActors[1].transform.pos.x < -179670 && g_levelActors[1].velX < 0)
				g_levelActors[1].transform.pos.x = -179670;

			if (g_levelActors[2].transform.pos.x < -179670 && g_levelActors[2].velX < 0)
				g_levelActors[2].transform.pos.x = -179670;

			if (nearestDist < 0x10000)
			{
				Lighting::g_dynamicLights[1].pos.x = 32 * Levels::g_recordData[0]->data[nearestIndex].x;
				Lighting::g_dynamicLights[1].pos.y = 32 * Levels::g_recordData[0]->data[nearestIndex].y;
				Lighting::g_dynamicLights[1].pos.z = 32 * Levels::g_recordData[0]->data[nearestIndex].z;

				if (nearestIndex == 2)
				{
					Lighting::g_dynamicLights[1].colorR = -1;
					Lighting::g_dynamicLights[1].colorG = 0;
					Lighting::g_dynamicLights[1].colorB = 0;
				}
				else
				{
					Lighting::g_dynamicLights[1].colorR = -1;
					Lighting::g_dynamicLights[1].colorG = -1;
					Lighting::g_dynamicLights[1].colorB = -1;
				}

				Lighting::g_dynamicLights[1].lifetime = 1;
				Lighting::g_dynamicLights[1].groupId = (int32_t)&Levels::g_recordData[0]->data[nearestIndex];
			}
			else
			{
				Lighting::g_dynamicLights[1].lifetime = 0;
			}
		}

	}
}
