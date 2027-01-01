#include "Toy2/CreatureBehaviour.h"
#include "Toy2/Toy2.h"
#include "Toy2/Particles.h"
#include "Toy2/Buzz.h"
#include "Toy2/Camera.h"
#include "Toy2/Collectables.h"
#include "Toy2/Dialogue.h"
#include "Toy2/Lighting.h"
#include "Toy2/Levels/AirportInfiltration.h"
#include "Toy2/Levels/AlleysAndGullies.h"
#include "Toy2/Levels/AlsPenthouse.h"
#include "Toy2/Levels/AlsSpaceLand.h"
#include "Toy2/Levels/AlsToyBarn.h"
#include "Toy2/Levels/AndysHouse.h"
#include "Toy2/Levels/AndysNeighborhood.h"
#include "Toy2/Levels/ConstructionYard.h"
#include "Toy2/Levels/ElevatorHop.h"
#include "Toy2/Levels/FinalShowdown.h"
#include "Toy2/Levels/TarmacTrouble.h"
#include "Nu3D/Math.h"
#include "Nu3D/Collision.h"
#include "Nu3D/Particles.h"
#include "AudioManager/AudioManager.h"
#include "Renderer/Renderer.h"
#include "Renderer/Effects.h"
#include "Renderer/LensFlare.h"
#include "Toy2/Collision.h"
#include "CharacterLoader.h"
#include "Random.h"
#include "Numerics.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

namespace Toy2
{
	namespace CreatureBehaviour
	{
		// GLOBAL: TOY2 0x0050A544
		int32_t g_unk50A544;

		// GLOBAL: TOY2 0x0050A548
		int32_t g_unk50A548;

		// FUNCTION: TOY2 0x00406220
		void Zurg3(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			int32_t localStrafeSpeed = context->localStrafeSpeed;
			Toy2::CreatureActor* actor = context->actor;

			if (localStrafeSpeed <= 256)
			{
				if (localStrafeSpeed < -256)
					localStrafeSpeed = -256;
			}
			else
			{
				localStrafeSpeed = 256;
			}

			bool playerSideNegative = actor->killTimer < 0;
			actor->rollAngle -= (int32_t)Renderer::g_frameDelta * (localStrafeSpeed + actor->rollAngle) / 16;

			if (! playerSideNegative)
				AudioManager::PlaySoundEffect(44, &actor->transform.pos);

			if ((context->targetFlags & 1) != 0)
			{
				int32_t previousTimer = actor->unkShort4;
				actor->unkShort4 -= Renderer::g_frameDelta;

				if (actor->unkShort4 >= 0)
				{
					if (previousTimer > 200 && actor->unkShort4 <= 200)
					{
						actor->primaryAnimIdx = 1;
						actor->animSequence = (int32_t)Actor::g_animSequences[8];
						actor->primaryAnimTime = *Actor::g_animSequences[8] << 16;
					}

					if (previousTimer > 182 && actor->unkShort4 <= 182)
					{
						int32_t yawAngle = actor->transform.angles.yaw;

						Nu3D::Particles::SpawnInstance(
							actor->transform.pos.x + (Numerics::g_sinCosLUT[(yawAngle + 1024) & 0xFFF] >> 2),
							actor->transform.pos.y,
							actor->transform.pos.z + (Numerics::g_sinCosLUT[(yawAngle - 2048) & 0xFFF] >> 2),
							Numerics::g_sinCosLUT[yawAngle] >> 4,
							-512,
							Numerics::g_sinCosLUT[(yawAngle + 1024) & 0xFFF] >> 4,
							64,
							0,
							128,
							38);
						AudioManager::PlaySoundEffect(13, &actor->transform.pos);
					}

					if (previousTimer > 166 && actor->unkShort4 <= 166)
					{
						int32_t yawAngle = actor->transform.angles.yaw;

						Nu3D::Particles::SpawnInstance(
							actor->transform.pos.x + (Numerics::g_sinCosLUT[(yawAngle - 1024) & 0xFFF] >> 2),
							actor->transform.pos.y,
							actor->transform.pos.z + (Numerics::g_sinCosLUT[yawAngle & 0xFFF] >> 2),
							Numerics::g_sinCosLUT[yawAngle] >> 4,
							-512,
							Numerics::g_sinCosLUT[(yawAngle + 1024) & 0xFFF] >> 4,
							64,
							0,
							128,
							38);
						AudioManager::PlaySoundEffect(13, &actor->transform.pos);
					}

					if (previousTimer > 136 && actor->unkShort4 <= 136)
					{
						actor->primaryAnimIdx = 0;
						actor->animSequence = (int32_t)Actor::g_animSequences[7];
						actor->primaryAnimTime = *Actor::g_animSequences[7] << 16;
					}
				}
				else
				{
					int32_t angle = actor->transform.angles.yaw + 512;
					actor->unkShort4 = 360;

					if (*g_randDatBufferPtr++ < 0x80u)
						angle -= 1024;

					actor->velX = Numerics::g_sinCosLUT[angle] >> 4;
					actor->velForward = Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF] >> 4;
				}
			}
			else
			{
				if (actor->primaryAnimIdx == 1)
				{
					actor->primaryAnimIdx = 0;
					actor->animSequence = (int32_t)Actor::g_animSequences[7];
					actor->primaryAnimTime = *Actor::g_animSequences[7] << 16;
				}

				actor->unkShort4 = 260;
			}
		}

		// FUNCTION: TOY2 0x004064A0
		void ZgCar(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			if (! actor->unkShort4)
				actor->unkShort4 = actor->actorPhase;

			int16_t actorPhase = actor->actorPhase;

			if (actor->unkShort4 != actorPhase && actorPhase < 101)
			{
				bool isAnim1 = actor->primaryAnimIdx == 1;
				actor->unkShort4 = actorPhase;

				if (! isAnim1)
				{
					actor->scriptWaitTimer = 0;
					actor->movementData = Actor::g_movementData[12] + 62;
				}
			}

			if (g_tickState[8] && actor->creatureRam->speedNoTarget == 0xFF)
				AudioManager::PlaySoundEffect(66, &actor->transform.pos);

			int16_t localForwardSpeed = context->localForwardSpeed;

			if (localForwardSpeed > 0)
			{
				AudioManager::g_pitchArray[0] = 4 * localForwardSpeed;
				AudioManager::PlaySoundEffect(65, &actor->transform.pos);
			}

			if ((actor->actorFlags & 1) == 1 && actor->killTimer >= 0 && context->localForwardSpeed > 256)
			{
				if (g_tickState[4])
				{
					Nu3D::Particles::SpawnFromPreset(
						actor->transform.pos.x + ((3 * Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1952) & 0xFFF]) >> 2),
						actor->transform.pos.y - 4096,
						actor->transform.pos.z + ((3 * Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 1120) & 0xFFF]) >> 2),
						39,
						2);
					Nu3D::Particles::SpawnFromPreset(
						actor->transform.pos.x + ((3 * Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 1952) & 0xFFF]) >> 2),
						actor->transform.pos.y - 4096,
						actor->transform.pos.z + ((3 * Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 928) & 0xFFF]) >> 2),
						39,
						2);
				}
			}
		}

		// FUNCTION: TOY2 0x00406620
		void ZPod(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			int32_t localStrafeSpeed = context->localStrafeSpeed;
			Toy2::CreatureActor* actor = context->actor;
			Transform transform;
			Transform displacement;

			if (localStrafeSpeed <= 512)
			{
				if (localStrafeSpeed < -512)
					localStrafeSpeed = -512;
			}
			else
			{
				localStrafeSpeed = 512;
			}

			bool playerSideNegative = actor->killTimer < 0;
			actor->rollAngle -= (int32_t)Renderer::g_frameDelta * (localStrafeSpeed + actor->rollAngle) / 16;

			if (! playerSideNegative)
				AudioManager::PlaySoundEffect(91, &actor->transform.pos);

			if ((context->targetFlags & 1) != 0)
			{
				actor->unkShort4 -= Renderer::g_frameDelta;

				if (actor->unkShort4 < 0)
				{
					int32_t angle = actor->transform.angles.yaw + 512;
					actor->unkShort4 = 360;

					if (*g_randDatBufferPtr++ < 0x80u)
						angle -= 1024;

					actor->velX = Numerics::g_sinCosLUT[angle] >> 4;
					actor->velForward = Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF] >> 4;
				}

				int16_t timer = actor->unkShort4;

				if (timer <= 280 && timer >= 100)
				{
					transform.pos.x = 0;
					transform.pos.y = 0;
					transform.pos.z = -100;
					Toy2::Actor::ResolveBoneAttachmentPos(&transform.pos, actor, 0);

					displacement.pos.y = 96000;
					displacement.pos.x = 4 * Numerics::g_sinCosLUT[actor->transform.angles.yaw & 0xFFF];
					displacement.pos.z = 4 * Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1024) & 0xFFF];
					Nu3D::Collision::SweepAndSlide(&transform, &displacement, 0x8000, 0, 256);
					Renderer::Beam::QueueBeam(9, 32, 400, &transform, &displacement, 0, 0x80, 0);

					transform.pos.x += displacement.pos.x;
					transform.pos.y += displacement.pos.y;
					transform.pos.z += displacement.pos.z;
					AudioManager::PlaySoundEffect(92, &transform.pos);

					int32_t i = 0;

					if (g_tickState[2])
					{
						do
						{
							Nu3D::Particles::SpawnFromPreset(transform.pos.x, transform.pos.y, transform.pos.z, 4, 4);
							++i;
						} while (i < g_tickState[2]);
					}

					if (g_tickState[4])
						Nu3D::Particles::SpawnFromPreset(transform.pos.x, transform.pos.y, transform.pos.z, 70, 2);

					if (g_tickState[10])
						Lighting::SpawnLight(transform.pos.x, transform.pos.y, transform.pos.z, 49152, 16, -2);

					Renderer::LensFlare::RegisterLight(transform.pos.x, transform.pos.y, transform.pos.z, 0, 128, 0, 32);

					if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &transform.pos, 25))
					{
						int16_t hitAngle =
							Nu3D::Math::CartesianToFixedAngle(g_buzzActor.transform.pos.x - transform.pos.x, g_buzzActor.transform.pos.z - transform.pos.z);
						Buzz::HandleDamage(hitAngle, 3);
					}
				}
			}
			else
			{
				actor->unkShort4 = 360;
			}
		}

		// FUNCTION: TOY2 0x004068E0
		void Box(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			if (actor->unkShort4)
			{
				bool nextActorPhaseIsZero = actor[1].actorPhase == 0;
				actor->unkShort4 = 0;

				if (nextActorPhaseIsZero)
				{
					actor[1].respawnDelay = 30;
					actor->scriptWaitTimer = 0;
					actor->movementData = Actor::g_movementData[21] + 53;
				}
				else if (actor[2].actorPhase)
				{
					actor->scriptWaitTimer = 0;
					actor->movementData = Actor::g_movementData[21] + 59;
				}
				else
				{
					actor[2].respawnDelay = 30;
					actor->scriptWaitTimer = 0;
					actor->movementData = Actor::g_movementData[21] + 53;
				}
			}
		}

		// FUNCTION: TOY2 0x00406960
		void BPlane(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			Vector3IPSX particlePos;

			if (actor->killTimer >= 0)
				AudioManager::PlaySoundEffect(93, &actor->transform.pos);

			if ((actor->actorFlags & Actor::ACTOR_PLAYER_TRIGGER) != 0 && actor->actorPhase == 1)
				Actor::HandleDamage(actor, (actor->transform.angles.yaw - 2048) & 0xFFF, 1);

			if (actor->unkShort4)
			{
				actor->unkShort4 = 0;

				Toy2::CreatureActor* actorBefore = actor - 1;

				if (actor[-1].creatureId != Actor::CREATURE_3_BOX)
					actorBefore = actor - 2;

				actor->boundary.y = actorBefore->transform.pos.y - 20480;
				actor->transform.pos.x = actorBefore->transform.pos.x;
				actor->transform.pos.y = actorBefore->transform.pos.y;
				actor->transform.pos.z = actorBefore->transform.pos.z;
				actor->motionTargetPos.x = actorBefore->transform.pos.x;
				actor->motionTargetPos.y = actorBefore->transform.pos.y - 20480;
				actor->motionTargetPos.z = actorBefore->transform.pos.z;
			}

			if (g_tickState[8])
			{
				if ((actor->actorFlags & 1) != 0)
				{
					particlePos.x = 0;
					particlePos.y = -200;
					particlePos.z = 400;
					Actor::ResolveBoneAttachmentPos(&particlePos, actor, 0);
					Nu3D::Particles::SpawnFromPreset(particlePos.x, particlePos.y, particlePos.z, 88, 3);
				}
			}
		}

		// FUNCTION: TOY2 0x00406A60
		void RCCar(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			if (g_levelFileIndex == 1)
				RCCar_Level1(context);

			if (g_levelFileIndex == 2)
				RCCar_Level2(context);
		}

		// FUNCTION: TOY2 0x00406A90
		void FatBloke(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			Transform position;
			Transform displacement;

			if (actor->unkShort4)
			{
				int16_t yawAngle = actor->transform.angles.yaw;
				int32_t offsetX = Numerics::g_sinCosLUT[(yawAngle + 224) & 0xFFF];
				int32_t offsetZ = Numerics::g_sinCosLUT[(yawAngle + 1248) & 0xFFF];

				position.pos.x = actor->transform.pos.x;
				position.pos.y = actor->transform.pos.y - 12288;
				position.pos.z = actor->transform.pos.z;

				int32_t angle =
					Nu3D::Math::CartesianToFixedAngle(
						g_buzzActor.transform.pos.x - position.pos.x - offsetX, g_buzzActor.transform.pos.z - position.pos.z - offsetZ)
					& 0xFFF;

				if (((angle - actor->transform.angles.yaw + 256) & 0xFFFu) > 0x200)
					angle = actor->transform.angles.yaw;

				int32_t dirX = Numerics::g_sinCosLUT[angle] >> 3;
				int32_t dirZ = Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF] >> 3;

				displacement.pos.x = 80 * dirX;
				displacement.pos.y = 0;
				displacement.pos.z = 80 * dirZ;
				Nu3D::Collision::SweepAndSlide(&position, &displacement, 0x8000, 0, 256);

				int32_t travelled;

				if (abs(dirX) <= abs(dirZ))
					travelled = displacement.pos.z / dirZ;
				else
					travelled = displacement.pos.x / dirX;

				Nu3D::Particles::ParticleInstance* particle =
					Nu3D::Particles::SpawnInstance(offsetX + position.pos.x, position.pos.y, offsetZ + position.pos.z, dirX, 0, dirZ, 0, 0, 0, 97);

				int32_t lifetime = 2 * abs(travelled) - 15;

				if (lifetime <= 0)
					lifetime = 1;

				particle->lifetime = lifetime;
				AudioManager::PlaySoundEffect(86, &actor->transform.pos);

				if ((actor->actorFlags & 1) != 0)
				{
					int32_t count = 5;

					do
					{
						Nu3D::Particles::ParticleInstance* burstParticle =
							Nu3D::Particles::SpawnFromPreset(position.pos.x, position.pos.y, position.pos.z, 100, 15);
						burstParticle->rotSpeed = *g_randDatBufferPtr - 128;
						--count;
						++g_randDatBufferPtr;
					} while (count);
				}

				actor->unkShort4 = 0;
			}
		}

		// FUNCTION: TOY2 0x00406C70
		void Buzzard(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			int16_t timer = actor->unkShort4;

			if (timer != actor->actorPhase)
			{
				if (timer)
					AudioManager::PlaySoundEffect(88, &actor->transform.pos);

				actor->unkShort4 = actor->actorPhase;
			}

			AudioManager::PlaySoundEffect(87, &actor->transform.pos);
			actor->primaryAnimIdx = (context->targetFlags & 1) != 0;
		}

		// FUNCTION: TOY2 0x00416A60
		void Sheep(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			if ((actor->actorFlags & Toy2::Actor::ACTOR_PLAYER_TRIGGER) != 0)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(32, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x00416AB0
		void TinMan(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			int32_t flash = (AndysHouse::g_tinRobotFlash - 1) & 1;
			bool timerExpired = AndysHouse::g_tinRobotFlashTimer - (int32_t)Renderer::g_frameDelta < 0;
			int32_t insideBounds;
			int32_t pitch;
			CharacterLoader::CreatureHitVolume* hitVolume;
			int32_t spawnX;
			int32_t spawnY;
			int32_t spawnZ;
			int32_t count;

			AndysHouse::g_tinRobotFlash = flash;
			AndysHouse::g_tinRobotFlashTimer -= Renderer::g_frameDelta;

			if (timerExpired)
			{
				AndysHouse::g_tinRobotFlashTimer = 0;
				actor->useTint = 0;
			}
			else if (flash)
			{
				actor->useTint = 1;
				actor->actorTint.r = 0x2000;
				actor->actorTint.g = 0x2000;
				actor->actorTint.b = 0x2000;
			}
			else
			{
				actor->useTint = 0;
			}

			actor->creatureRam->speedNoTarget = 12 * ((uint8_t)actor->actorPhase + 14);

			int16_t primaryAnimIdx = actor->primaryAnimIdx;

			if (primaryAnimIdx == 3 || primaryAnimIdx == 5)
			{
				*(uint8_t*)&actor->creatureRam->defenseMode = 7;

				if (actor->actorPhase != AndysHouse::g_tinRobotLastPhase)
				{
					AndysHouse::g_tinRobotFlashTimer = 60;

					if (actor->actorPhase >= 10)
					{
						actor->movementData = Actor::g_movementData[5] + 90;
					}
					else
					{
						count = 5;
						actor->movementData = Actor::g_movementData[5] + 101;
						*(uint8_t*)&actor->creatureRam->defenseMode = 4;
						hitVolume = actor->hitVolumes;
						actor->actorFlags &= ~0x100;
						spawnX = actor->transform.pos.x + hitVolume->offset.x;
						spawnY = actor->transform.pos.y + hitVolume->offset.y;
						spawnZ = actor->transform.pos.z + hitVolume->offset.z;

						do
						{
							Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnFromPreset(spawnX, spawnY, spawnZ, 35, 14);
							particle->rotSpeed = *g_randDatBufferPtr - 128;
							++g_randDatBufferPtr;
							--count;
						} while (count);

						Lighting::SpawnLight(spawnX, spawnY, spawnZ, 0xF08000, 32, (int32_t)actor);
						AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
						AndysHouse::g_inTinRobotFight = 3;
					}

					AndysHouse::g_tinRobotLastPhase = actor->actorPhase;
					actor->scriptWaitTimer = 0;
				}
			}
			else
			{
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
			}

			if ((context->targetFlags & 1) != 0)
			{
				insideBounds = 1;
			}
			else
			{
				RawLoader::CreatureListRam* creatureRam = actor->creatureRam;
				int32_t sinValue = Numerics::g_sinCosLUT[8 * creatureRam->boundAngle] >> 2;
				int32_t cosValue = Numerics::g_sinCosLUT[(8 * creatureRam->boundAngle + 1024) & 0xFFF] >> 2;
				int32_t deltaX = (g_buzzActor.transform.pos.x - actor->boundary.x) >> 5;
				int32_t deltaZ = (g_buzzActor.transform.pos.z - actor->boundary.z) >> 5;

				if ((uint32_t)((creatureRam->boundHalfX << 8) + ((deltaX * cosValue - deltaZ * sinValue) >> 7)) >= (uint32_t)(creatureRam->boundHalfX << 9)
					|| (insideBounds = 1,
						(uint32_t)((creatureRam->boundHalfZ << 8) + ((deltaX * sinValue + deltaZ * cosValue) >> 7))
							>= (uint32_t)(creatureRam->boundHalfZ << 9)))
				{
					insideBounds = 0;
				}
			}

			if (actor->primaryAnimIdx == 7)
			{
				if ((int32_t)(actor->primaryAnimTime & 0xFFFF0000) >= 851968 && ! Collectables::g_pickupSlots[4].state)
					Collectables::Activate(4, 0);

				int32_t yawAngle = actor->transform.angles.yaw;
				int32_t trailX = actor->transform.pos.x + 2 * Numerics::g_sinCosLUT[yawAngle] / 3;
				int32_t trailY = actor->transform.pos.y - 20480;
				int32_t trailZ = actor->transform.pos.z + 2 * Numerics::g_sinCosLUT[(yawAngle + 1024) & 0xFFF] / 3;

				if (g_tickState[7])
				{
					Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnFromPreset(trailX, trailY, trailZ, 17, 10);
					particle->rotSpeed = *g_randDatBufferPtr - 128;
					++g_randDatBufferPtr;
				}

				char randomBits = *g_randDatBufferPtr++ & 3;

				if (randomBits && (actor->primaryAnimTime & 0xFFFF0000) == 0xE0000)
				{
					Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnFromPreset(trailX, trailY, trailZ, 4, 4);
					particle->lifetime = 2 * (*g_randDatBufferPtr & 0xF) + 24;
					++g_randDatBufferPtr;
				}
			}

			if (! insideBounds || actor->primaryAnimIdx == 7)
			{
				if (actor->primaryAnimIdx == 2)
				{
					actor->scriptWaitTimer = 0;
					actor->movementData = Actor::g_movementData[5] + 10;
				}
			}
			else if ((uint32_t)g_buzzActor.transform.pos.y > 0xFFFCDEC6u)
			{
				if (AndysHouse::g_inTinRobotFight)
				{
					if (AndysHouse::g_inTinRobotFight == 2)
						Camera::g_cameraFocusPos = actor->transform.pos;
				}
				else if (g_buzzActor.supportGraceTimer && g_buzzActor.transform.pos.y < -179566)
				{
					Dialogue::Begin(8, 26, "ha ha ha ha ... defeat the ^tin robot^ to get a ^token^!", 3619, 1792, -1);
					AndysHouse::g_inTinRobotFight = 1;
				}
			}

			g_bossHealthBar = 54 * (actor->actorPhase - 9) / 11;

			if (context->localForwardSpeed <= 0)
			{
				pitch = AudioManager::g_pitchArray[1];

				if (AudioManager::g_pitchArray[1] <= 512)
					goto LBL_CHECK_MOVEMENT_SOUND;

				pitch = (int16_t)(-32 * Renderer::g_frameDelta + AudioManager::g_pitchArray[1]);
			}
			else
			{
				pitch = (int16_t)(2 * context->localForwardSpeed + 2048);
			}

			AudioManager::g_pitchArray[1] = pitch;

		LBL_CHECK_MOVEMENT_SOUND:
			if (actor->actorPhase >= 10 && pitch > 512)
				AudioManager::PlaySoundEffect(53, &actor->transform.pos);
		}

		// FUNCTION: TOY2 0x00416F30
		void RCCar_Level1(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			int32_t state = 0;
			Toy2::CreatureActor* actor = context->actor;
			int32_t animIdx = 2;

			actor->actorFlags |= Actor::ACTOR_UNUSED_1000;

			if (context->localForwardSpeed > 0)
			{
				AudioManager::g_pitchArray[2] = 4 * context->localForwardSpeed + 2048;
				AudioManager::PlaySoundEffect(55, &actor->transform.pos);
			}

			if (g_challengeState >= 2)
			{
				if (context->localForwardSpeed < 8 * actor->creatureRam->speedTarget)
				{
					state = 1;
					animIdx = 11;
				}

				int16_t localStrafeSpeed = context->localStrafeSpeed;

				if (abs(localStrafeSpeed) > context->localForwardSpeed)
				{
					state = 3;

					if (localStrafeSpeed < 0)
						state = 2;

					animIdx = 12;
				}

				int16_t primaryAnimIdx = actor->primaryAnimIdx;

				if (state != primaryAnimIdx && (state || primaryAnimIdx != 1 || (actor->primaryAnimTime & 0xFFFF0000) >= 917504))
					Actor::SetAnimation(actor, state, animIdx);
			}

			if ((actor->actorFlags & Actor::ACTOR_CUTSCENE_MOVE) != 0)
			{
				Actor::UpdatePrimaryAnimation(actor);

				int32_t forwardSpeed = context->localForwardSpeed;

				if (forwardSpeed > 0)
				{
					g_unk50A548 = (g_unk50A548 + ((Renderer::g_frameDelta * forwardSpeed) >> 3)) & 0xFFF;

					RCCar_Method1(actor, 0, g_unk50A548, 0, 0);
					RCCar_Method1(actor, 1, g_unk50A548, 0, 0);

					int32_t wheelAngle;

					if (state == 1 || abs(context->localStrafeSpeed) > 0x200)
						wheelAngle = 160 * Renderer::g_frameDelta + g_unk50A544;
					else
						wheelAngle = ((Renderer::g_frameDelta * context->localForwardSpeed) >> 3) + g_unk50A544;

					g_unk50A544 = wheelAngle & 0xFFF;

					RCCar_Method1(actor, 2, wheelAngle & 0xFFF, 0, 0);
					RCCar_Method1(actor, 3, g_unk50A544, 0, 0);
				}

				if (g_tickState[4] && (state == 1 || abs(context->localStrafeSpeed) > 0x200))
				{
					Nu3D::Particles::ParticleInstance* firstParticle = Nu3D::Particles::SpawnFromPreset(
						(Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1664) & 0xFFF] >> 1) + actor->transform.pos.x,
						actor->transform.pos.y - 2048,
						actor->transform.pos.z + (Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 1408) & 0xFFF] >> 1),
						42,
						10);
					firstParticle->rotSpeed = *g_randDatBufferPtr - 128;
					++g_randDatBufferPtr;

					Nu3D::Particles::ParticleInstance* secondParticle = Nu3D::Particles::SpawnFromPreset(
						(Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 1664) & 0xFFF] >> 1) + actor->transform.pos.x,
						actor->transform.pos.y - 2048,
						actor->transform.pos.z + (Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 640) & 0xFFF] >> 1),
						42,
						10);
					secondParticle->rotSpeed = *g_randDatBufferPtr - 128;
					++g_randDatBufferPtr;

					AudioManager::PlaySoundEffect(54, &actor->transform.pos);
				}
			}
		}

		// FUNCTION: TOY2 0x00418610
		void Army(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			if (actor->actorPhase == 102)
			{
				if (g_tickState[10])
				{
					if (! (*g_randDatBufferPtr++ & 3))
						AudioManager::PlaySoundEffect(72, &actor->transform.pos);
				}

				if ((actor->actorFlags & Actor::ACTOR_PLAYER_TRIGGER) != 0)
				{
					++g_collectionCount;
					Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
					Actor::Kill(actor, 2);
					AudioManager::PlaySoundEffect(73, &actor->transform.pos);
				}

				actor->unkShort4 -= Renderer::g_frameDelta;

				if (actor->unkShort4 <= 0)
				{
					actor->unkShort4 = (*g_randDatBufferPtr & 0x7F) + 128;
					++g_randDatBufferPtr;

					if ((actor->actorFlags & Actor::ACTOR_CUTSCENE_MOVE) != 0)
					{
						int32_t velocity = *g_randDatBufferPtr - 128;
						g_randDatBufferPtr += 3;

						Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnInstance(
							actor->transform.pos.x,
							actor->transform.pos.y - 4096,
							actor->transform.pos.z,
							4 * velocity,
							-3072,
							velocity,
							96,
							0,
							4 * velocity,
							121);

						AudioManager::PlaySoundEffect(96, &particle->pos);
					}
				}
			}
		}

		// FUNCTION: TOY2 0x00418720
		void RCCar_Level2(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			int32_t state = 0;
			Toy2::CreatureActor* actor = context->actor;
			int32_t animIdx = 2;

			actor->actorFlags |= Actor::ACTOR_UNUSED_1000;

			if (context->localForwardSpeed > 0)
			{
				AudioManager::g_pitchArray[2] = 4 * context->localForwardSpeed + 2048;
				AudioManager::PlaySoundEffect(55, &actor->transform.pos);
			}

			if (g_challengeState >= 2)
			{
				if (context->localForwardSpeed < 8 * actor->creatureRam->speedTarget)
				{
					state = 1;
					animIdx = 11;
				}

				int16_t localStrafeSpeed = context->localStrafeSpeed;

				if (abs(localStrafeSpeed) > context->localForwardSpeed)
				{
					state = 3;

					if (localStrafeSpeed < 0)
						state = 2;

					animIdx = 12;
				}

				int16_t primaryAnimIdx = actor->primaryAnimIdx;

				if (state != primaryAnimIdx && (state || primaryAnimIdx != 1 || (actor->primaryAnimTime & 0xFFFF0000) >= 917504))
					Actor::SetAnimation(actor, state, animIdx);
			}

			if ((actor->actorFlags & Actor::ACTOR_CUTSCENE_MOVE) != 0)
			{
				Actor::UpdatePrimaryAnimation(actor);

				int32_t forwardSpeed = context->localForwardSpeed;

				if (forwardSpeed > 0)
				{
					g_unk50A548 = (g_unk50A548 + ((Renderer::g_frameDelta * forwardSpeed) >> 3)) & 0xFFF;

					RCCar_Method1(actor, 0, g_unk50A548, 0, 0);
					RCCar_Method1(actor, 1, g_unk50A548, 0, 0);

					int32_t wheelAngle;

					if (state == 1 || abs(context->localStrafeSpeed) > 0x200)
						wheelAngle = 160 * Renderer::g_frameDelta + g_unk50A544;
					else
						wheelAngle = ((Renderer::g_frameDelta * context->localForwardSpeed) >> 3) + g_unk50A544;

					g_unk50A544 = wheelAngle & 0xFFF;

					RCCar_Method1(actor, 2, wheelAngle & 0xFFF, 0, 0);
					RCCar_Method1(actor, 3, g_unk50A544, 0, 0);
				}

				if (g_tickState[4] && (state == 1 || abs(context->localStrafeSpeed) > 0x200))
				{
					Nu3D::Particles::ParticleInstance* firstParticle = Nu3D::Particles::SpawnFromPreset(
						(Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1664) & 0xFFF] >> 1) + actor->transform.pos.x,
						actor->transform.pos.y - 2048,
						actor->transform.pos.z + (Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 1408) & 0xFFF] >> 1),
						42,
						10);
					firstParticle->rotSpeed = *g_randDatBufferPtr - 128;
					++g_randDatBufferPtr;

					Nu3D::Particles::ParticleInstance* secondParticle = Nu3D::Particles::SpawnFromPreset(
						(Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 1664) & 0xFFF] >> 1) + actor->transform.pos.x,
						actor->transform.pos.y - 2048,
						actor->transform.pos.z + (Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 640) & 0xFFF] >> 1),
						42,
						10);
					secondParticle->rotSpeed = *g_randDatBufferPtr - 128;
					++g_randDatBufferPtr;

					AudioManager::PlaySoundEffect(54, &actor->transform.pos);
				}
			}
		}

		// FUNCTION: TOY2 0x004189C0
		void ZKite(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			int32_t flashToggle = (AndysNeighborhood::g_zKiteFlash - 1) & 1;
			Toy2::CreatureActor* actor = context->actor;
			bool timerExpired = AndysNeighborhood::g_zKiteFlashTimer - (int32_t)Renderer::g_frameDelta < 0;
			int32_t buzzYPos;
			int32_t forceReturn;
			int16_t yawSpinSpeed;
			int32_t targetYaw;
			int32_t yawAngle;
			int32_t vel;

			AndysNeighborhood::g_zKiteFlash = flashToggle;
			AndysNeighborhood::g_zKiteFlashTimer -= Renderer::g_frameDelta;

			if (timerExpired)
			{
				AndysNeighborhood::g_zKiteFlashTimer = 0;
			LABEL_3:
				actor->useTint = 0;
				goto LABEL_4;
			}

			if (! flashToggle)
				goto LABEL_3;

			actor->useTint = 1;
			actor->actorTint.r = 0x2000;
			actor->actorTint.g = 0x2000;
			actor->actorTint.b = 0x2000;
		LABEL_4:
			AndysNeighborhood::g_zKiteRollPhase = (AndysNeighborhood::g_zKiteRollPhase + 36 * Renderer::g_frameDelta) & 0xFFF;
			actor->rollAngle = Numerics::g_sinCosLUT[AndysNeighborhood::g_zKiteRollPhase] >> 6;

			AndysNeighborhood::g_zKiteYawPhase = (AndysNeighborhood::g_zKiteYawPhase + (Renderer::g_frameDelta << 6)) & 0xFFF;
			actor->targetYaw =
				(Nu3D::Math::CartesianToFixedAngle(actor->transform.pos.x - g_buzzActor.transform.pos.x, actor->transform.pos.z - g_buzzActor.transform.pos.z)
				 - 2048)
				& 0xFFF;

			if (AndysNeighborhood::g_zKiteState == 2)
			{
				buzzYPos = g_buzzActor.transform.pos.y;

				if (g_buzzActor.transform.pos.y <= -466944)
				{
					g_hudWidgetTimers[7] = 90;
					Camera::g_cameraFocusPos = actor->transform.pos;
					forceReturn = 0;
				}
				else
				{
					forceReturn = 1;
					actor->actorFlags = (actor->actorFlags & 0xFFF3) | Actor::ACTOR_LOCKED_MOVE;
					actor->motionTargetPos.x = actor->boundary.x;
					actor->motionTargetPos.z = actor->boundary.z;

					*(uint8_t*)&actor->creatureRam->defenseMode = 4;
					actor->scriptWaitTimer = 50;
				}

				if (buzzYPos > -467373)
					buzzYPos = -467373;

				if ((context->targetFlags & 1) != 0 || forceReturn)
				{
					if (AndysNeighborhood::g_zKitePhase != actor->actorPhase)
					{
						AndysNeighborhood::g_zKiteFlashTimer = 60;
						AndysNeighborhood::g_zKitePhase = actor->actorPhase;
						actor->scriptWaitTimer = 0;

						if (AndysNeighborhood::g_zKitePhase > 0)
							AudioManager::PlaySoundEffect(152, &actor->transform.pos);
					}

					int32_t yawAccum = actor->transform.angles.yaw;
					actor->motionTargetPos.y = Numerics::g_sinCosLUT[AndysNeighborhood::g_zKiteYawPhase] + buzzYPos - 40960;
					AndysNeighborhood::g_unk52F65C = yawAccum;
					actor->unkShort4 -= Renderer::g_frameDelta;

					if (actor->unkShort4 < 0)
					{
						yawAngle = actor->transform.angles.yaw;
						actor->unkShort4 = 120;
						vel = yawAngle + 512;

						if (*g_randDatBufferPtr++ < 0x80u)
							vel -= 1024;

						actor->velX = Numerics::g_sinCosLUT[vel] >> 3;
						actor->velForward = Numerics::g_sinCosLUT[(vel + 1024) & 0xFFF] >> 3;
					}
				}
				else
				{
					actor->unkShort4 = 2;
					actor->motionTargetPos.x = g_buzzActor.transform.pos.x;
					actor->motionTargetPos.y = Numerics::g_sinCosLUT[AndysNeighborhood::g_zKiteYawPhase] + buzzYPos - 12288;
					actor->motionTargetPos.z = g_buzzActor.transform.pos.z;

					if (actor->motionTargetPos.y > -475565)
						actor->motionTargetPos.y = -475565;

					yawSpinSpeed = 264 - 20 * actor->actorPhase;
					AudioManager::g_pitchArray[0] = 16 * yawSpinSpeed;
					AudioManager::PlaySoundEffect(60, &actor->transform.pos);

					AndysNeighborhood::g_unk52F65C = (AndysNeighborhood::g_unk52F65C + yawSpinSpeed * Renderer::g_frameDelta) & 0xFFF;

					actor->transform.angles.yaw = AndysNeighborhood::g_unk52F65C;

					targetYaw = actor->targetYaw;
					actor->velX = Numerics::g_sinCosLUT[targetYaw] >> 5;
					actor->velForward = Numerics::g_sinCosLUT[(targetYaw + 1024) & 0xFFF] >> 5;
				}
			}
			else
			{
				actor->transform.pos.y = (Numerics::g_sinCosLUT[AndysNeighborhood::g_zKiteYawPhase] >> 3) - 507904;
			}

			if (actor->transform.pos.y > -475565)
				actor->transform.pos.y = -475565;
		}

		// FUNCTION: TOY2 0x00418CE0
		void LawnMower(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			Nu3D::Particles::ParticleInstance* particle;
			int32_t index;
			int32_t angle;
			uint8_t randByte;
			int32_t spawnX;
			int32_t spawnZ;

			AudioManager::PlaySoundEffect(75, &actor->transform.pos);

			if ((actor->actorFlags & Actor::ACTOR_CUTSCENE_MOVE) != 0)
			{
				if (g_tickState[9])
				{
					particle = Nu3D::Particles::SpawnFromPreset(actor->transform.pos.x, actor->transform.pos.y, actor->transform.pos.z, 49, 2);
					particle->groundAlignRot = 16 * *g_randDatBufferPtr;
					++g_randDatBufferPtr;
				}

				int32_t yawAngle = actor->transform.angles.yaw;

				spawnX = actor->transform.pos.x + Numerics::g_sinCosLUT[(yawAngle - 2048) & 0xFFF];
				spawnZ = actor->transform.pos.z + Numerics::g_sinCosLUT[(yawAngle - 1024) & 0xFFF];

				for (index = 0; index < g_tickState[2]; ++index)
				{
					angle = (actor->transform.angles.yaw + 6 * *g_randDatBufferPtr + 1280) & 0xFFF;

					++g_randDatBufferPtr;
					randByte = *g_randDatBufferPtr;
					g_randDatBufferPtr += 3;

					particle = Nu3D::Particles::SpawnInstance(
						spawnX,
						actor->transform.pos.y,
						spawnZ,
						Numerics::g_sinCosLUT[angle] >> 4,
						randByte - 3072,
						Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF] >> 4,
						256,
						16 * randByte,
						2 * randByte - 256,
						50);
					particle->colourG = (*g_randDatBufferPtr >> 2) + 64;

					++g_randDatBufferPtr;
				}
			}
		}

		// FUNCTION: TOY2 0x0041B780
		void Drill(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			Toy2::CreatureActor* v1 = actor;
			int32_t x;
			int32_t cell;
			int32_t* v5;
			int32_t* v6;
			int32_t v7;
			int32_t v8;
			int32_t v9;
			int32_t v10;
			int32_t spawnX;
			int32_t spawnY;
			int32_t spawnZ;
			int32_t v16;
			int32_t v17;
			int32_t v18;
			int16_t v19;
			int32_t v20;
			int32_t v21;
			int32_t actorZ;
			Nu3D::Particles::ParticleInstance* particle;

			ConstructionYard::g_tintBlink = (ConstructionYard::g_tintBlink - 1) & 1;
			AudioManager::PlaySoundEffect(153, &actor->transform.pos);

			if ((actor->actorFlags & 0x200) != 0)
			{
				actor->actorFlags &= 0xFDFF;
				AudioManager::PlaySoundEffect(154, &actor->transform.pos);
			}

			if (Camera::g_cameraShakeTimer || ! Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &actor->transform.pos, 300))
			{
				if (Camera::g_cameraShakeTimer < 20 && Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &actor->transform.pos, 100))
					Camera::g_cameraShakeTimer = 40;
			}
			else
			{
				Camera::g_cameraShakeTimer = 20;
			}

			if (ConstructionYard::g_bossState > 1)
			{
				ConstructionYard::g_hitFlashTimer -= Renderer::g_frameDelta;

				if (ConstructionYard::g_hitFlashTimer < 0)
				{
					ConstructionYard::g_hitFlashTimer = 0;
					*(uint8_t*)&actor->creatureRam->defenseMode = 7;
				LABEL_12:
					actor->useTint = 0;
					goto LABEL_13;
				}

				if (! ConstructionYard::g_tintBlink)
					goto LABEL_12;

				actor->useTint = 1;
				actor->actorTint.r = 0x2000;
				actor->actorTint.g = 0x2000;
				actor->actorTint.b = 0x2000;
			}
		LABEL_13:
			if (actor->actorPhase != ConstructionYard::g_lastBossPhase)
			{
				ConstructionYard::g_lastBossPhase = actor->actorPhase;
				ConstructionYard::g_hitFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
			}

			if (g_discLauncherAmmo == 6 || ConstructionYard::g_bossState <= 1)
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
			else
				*(uint8_t*)&actor->creatureRam->defenseMode = 5;

			x = actor->transform.pos.x;
			cell = 0;
			v5 = ConstructionYard::g_unk4F1CCC;

			do
			{
				if (x < *v5)
					break;

				++v5;
				++cell;
			} while (v5 < &ConstructionYard::g_unk4F1CCC[4]);

			v6 = ConstructionYard::g_unk4F1CDC;
			actorZ = actor->transform.pos.z;

			do
			{
				if (actor->transform.pos.z < *v6)
					break;

				++v6;
				cell += 16;
			} while (v6 < &ConstructionYard::g_unk4F1CDC[4]);

			if ((cell & 0x11) == 0x11)
			{
				if ((ConstructionYard::g_bossCell & 1) == 0)
				{
					v7 = (cell & 3) - 1;
					v8 = ConstructionYard::g_unk4F1CEC[v7];

					if (x >= ConstructionYard::g_unk4F1CEC[v7 + 1] - (ConstructionYard::g_unk4F1CEC[v7 + 1] - v8) / 2)
						actor->transform.pos.x = ConstructionYard::g_unk4F1CEC[v7 + 1];
					else
						actor->transform.pos.x = v8;

					cell &= ~1u;
				}

				if ((ConstructionYard::g_bossCell & 0x10) == 0)
				{
					v9 = ((cell >> 4) & 3) - 1;
					v10 = ConstructionYard::g_unk4F1CFC[v9];

					if (actorZ >= ConstructionYard::g_unk4F1CFC[v9 + 1] - (ConstructionYard::g_unk4F1CFC[v9 + 1] - v10) / 2)
						actor->transform.pos.z = ConstructionYard::g_unk4F1CFC[v9 + 1];
					else
						actor->transform.pos.z = v10;

					cell &= ~0x10u;
				}
			}

			ConstructionYard::g_bossCell = cell;

			if ((uint32_t)actor->transform.pos.y > 0xFFF63C20u)
				actor->transform.pos.y = -639968;

			if (ConstructionYard::g_bossState < 3 && g_tickState[4])
				Nu3D::Particles::SpawnFromPreset(actor->transform.pos.x, actor->transform.pos.y, actor->transform.pos.z, 4, 9)->lifetime = 32;

			if (ConstructionYard::g_bossState == 2 && g_buzzActor.transform.pos.y < -515621)
			{
				if (g_tickState[10])
				{
					spawnX = actor->transform.pos.x;
					spawnY = actor->transform.pos.y;
					spawnZ = actor->transform.pos.z;

					char randomBits = *g_randDatBufferPtr & 3;
					++g_randDatBufferPtr;

					if (randomBits)
					{
						particle = Nu3D::Particles::SpawnFromPreset(spawnX, spawnY, spawnZ, 84, 14);
					}
					else
					{
						v16 = spawnY - g_buzzActor.transform.pos.y;
						v17 = (spawnZ - g_buzzActor.transform.pos.z) >> 5;
						v18 = (spawnX - g_buzzActor.transform.pos.x) >> 5;
						v19 = Nu3D::Math::CartesianToFixedAngle(v18, v17) & 0xFFF;

						// $TODO: IDA types this as __int64, the disassembly truncates the sqrt with __ftol
						v20 = (int32_t)sqrt((double)(v18 * v18 + v17 * v17));
						v21 = 3 * v20 / 4;

						particle = Nu3D::Particles::SpawnInstance(
							spawnX,
							spawnY,
							spawnZ,
							v21 * Numerics::g_sinCosLUT[(v19 - 2048) & 0xFFF] / 0x4000,
							-128 * ((v20 << 12) / v21) / 256 - (v16 << 7) / ((v20 << 12) / v21),
							v21 * Numerics::g_sinCosLUT[(v19 - 1024) & 0xFFF] / 0x4000,
							128,
							0,
							0,
							84);
						v1 = actor;
					}

					particle->rotSpeed = *g_randDatBufferPtr++ - 128;
					particle->width = 100;
					particle->height = 100;
				}

				g_bossHealthBar = 54 * v1->actorPhase / 30;
			}
		}

		// FUNCTION: TOY2 0x0041BB80
		void LTyke(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			actor->unkShort4 -= Renderer::g_frameDelta;

			if (actor->unkShort4 <= 0)
			{
				actor->unkShort4 = (*g_randDatBufferPtr++ & 0x7F) + 90;
				AudioManager::PlaySoundEffect(107, &actor->transform.pos);
			}

			if ((actor->actorFlags & 0x200) != 0 && actor->actorPhase == 102)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(108, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x0041DDB0
		void Clown(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			int32_t flash = (AlleysAndGullies::g_tintBlink - 1) & 1;

			AlleysAndGullies::g_tintBlink = flash;

			if (actor->actorPhase != AlleysAndGullies::g_lastBossPhase)
			{
				AlleysAndGullies::g_lastBossPhase = actor->actorPhase;
				AlleysAndGullies::g_hitFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				flash = AlleysAndGullies::g_tintBlink;
			}

			if ((actor->actorFlags & 0x200) != 0)
			{
				actor->actorFlags &= 0xFDFF;
				AudioManager::PlaySoundEffect(161, &actor->transform.pos);
				flash = AlleysAndGullies::g_tintBlink;
			}

			if (AlleysAndGullies::g_bossState <= 1)
			{
				actor->useTint = 0;
			}
			else
			{
				AlleysAndGullies::g_hitFlashTimer -= Renderer::g_frameDelta;

				if (AlleysAndGullies::g_hitFlashTimer < 0)
				{
					AlleysAndGullies::g_hitFlashTimer = 0;
					*(uint8_t*)&actor->creatureRam->defenseMode = 7;
				LABEL_8:
					actor->useTint = 0;
					goto LABEL_12;
				}

				if (! flash)
					goto LABEL_8;

				actor->useTint = 1;
				actor->actorTint.r = 0x2000;
				actor->actorTint.g = 0x2000;
				actor->actorTint.b = 0x2000;
			}
		LABEL_12:
			if (AlleysAndGullies::g_bossState == 2)
			{
				g_bossHealthBar = 54 * actor->actorPhase / 20;

				if (g_curSectorCopy1 == 2)
					g_hudWidgetTimers[7] = 90;
			}
		}

		// FUNCTION: TOY2 0x0041DEC0
		void Ducks(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			actor->unkShort4 -= Renderer::g_frameDelta;

			if (actor->actorPhase == 102 && actor->unkShort4 <= 0)
			{
				actor->unkShort4 = (*g_randDatBufferPtr++ & 0x7F) + 60;
				AudioManager::PlaySoundEffect(162, &actor->transform.pos);
			}

			if ((actor->actorFlags & 0x200) != 0 && actor->actorPhase == 102)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(162, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x0041DF70
		void ZBoat(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			Vector3IPSX spawnPos;

			actor->unkShort4 -= Renderer::g_frameDelta;

			if (actor->unkShort4 < 0)
			{
				actor->unkShort4 = 200;
				spawnPos.x = 0;
				spawnPos.y = -500;
				spawnPos.z = -300;
				Actor::ResolveBoneAttachmentPos(&spawnPos, actor, 0);
				Nu3D::Particles::SpawnInstance(
					spawnPos.x,
					spawnPos.y,
					spawnPos.z,
					Numerics::g_sinCosLUT[actor->transform.angles.yaw] >> 2,
					-3072,
					Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1024) & 0xFFF] >> 2,
					128,
					0,
					0,
					92);
			}
		}

		// FUNCTION: TOY2 0x00420AF0
		void Dino(Toy2::CreatureActor::ActorBehaviourContext* l_actor)
		{
			Toy2::CreatureActor* actor = l_actor->actor;
			int16_t yawAngle;
			int32_t angle;
			int32_t velX;
			int32_t velZ;
			int32_t randValue;
			Nu3D::Particles::ParticleInstance* particle;
			CharacterLoader::CreatureHitVolume* hitVolume;
			int32_t spawnX;
			int32_t spawnY;
			int32_t spawnZ;
			int32_t count;
			int32_t fireX;
			int32_t fireY;
			int32_t fireZ;
			Vector3IPSX bonePos;

			AlsToyBarn::g_unk52FA20 = (AlsToyBarn::g_unk52FA20 - 1) & 1;

			if (actor->actorPhase != AlsToyBarn::g_lastBossPhase)
			{
				AlsToyBarn::g_lastBossPhase = actor->actorPhase;
				AlsToyBarn::g_hitFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				AudioManager::PlaySoundEffect(121, &actor->transform.pos);
			}

			if (actor->unkShort4)
			{
				if (g_curSectorCopy1 == 4)
				{
					yawAngle = actor->transform.angles.yaw;
					randValue = *g_randDatBufferPtr;
					bonePos.x = 20;
					bonePos.y = -600;
					bonePos.z = 0;
					angle = (yawAngle + randValue - 128) & 0xFFF;
					++g_randDatBufferPtr;
					velX = Numerics::g_sinCosLUT[angle] >> 3;
					velZ = Numerics::g_sinCosLUT[(angle + 1024) & 0xFFF] >> 3;
					Actor::ResolveBoneAttachmentPos(&bonePos, actor, 1);
					AudioManager::PlaySoundEffect(120, &actor->transform.pos);
					randValue = *g_randDatBufferPtr;
					g_randDatBufferPtr += 2;
					particle = Nu3D::Particles::SpawnInstance(bonePos.x, bonePos.y, bonePos.z, velX, randValue + 512, velZ, 0, 0, randValue - 128, 85);

					if (actor->unkShort4 == 30)
					{
						Camera::g_cameraShakeTimer = 40;
						*(uint8_t*)&particle->renderFlags |= 2;
					}
				}

				actor->unkShort4 -= Renderer::g_frameDelta;

				if (actor->unkShort4 <= 0)
					actor->unkShort4 = 0;
			}

			if (AlsToyBarn::g_bossState > 1)
			{
				AlsToyBarn::g_hitFlashTimer -= Renderer::g_frameDelta;

				if (AlsToyBarn::g_hitFlashTimer >= 0)
				{
					if (AlsToyBarn::g_unk52FA20)
					{
						actor->useTint = 1;
						actor->actorTint.r = 0x2000;
						actor->actorTint.g = 0x2000;
						actor->actorTint.b = 0x2000;
						goto LBL_CHECK_DEATH;
					}
				}
				else
				{
					AlsToyBarn::g_hitFlashTimer = 0;

					if (AlsToyBarn::g_bossState == 2)
						*(uint8_t*)&actor->creatureRam->defenseMode = 7;
				}
			}

			actor->useTint = 0;
		LBL_CHECK_DEATH:
			if (actor->actorPhase < 10 && AlsToyBarn::g_bossState == 2)
			{
				count = 5;
				actor->movementData = Actor::g_movementData[24] + 58;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				hitVolume = actor->hitVolumes;
				actor->actorFlags &= ~0x100;
				spawnX = actor->transform.pos.x + hitVolume->offset.x;
				spawnY = actor->transform.pos.y + hitVolume->offset.y;
				spawnZ = actor->transform.pos.z + hitVolume->offset.z;

				do
				{
					particle = Nu3D::Particles::SpawnFromPreset(spawnX, spawnY, spawnZ, 35, 14);
					particle->rotSpeed = *g_randDatBufferPtr - 128;
					++g_randDatBufferPtr;
					--count;
				} while (count);

				Lighting::SpawnLight(spawnX, spawnY, spawnZ, 15761408, 32, (int32_t)actor);
				AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
				AlsToyBarn::g_bossState = 3;
				g_bossHealthBar = 0;
			}
			else if (AlsToyBarn::g_bossState < 3)
			{
				goto LBL_UPDATE_HEALTH_BAR;
			}

			if (g_curSectorCopy1 == 4)
			{
				yawAngle = actor->transform.angles.yaw;
				velX = Numerics::g_sinCosLUT[(yawAngle - 1024) & 0xFFF] >> 2;
				velZ = Numerics::g_sinCosLUT[yawAngle & 0xFFF] >> 2;

				if (AlsToyBarn::g_unk52FA20)
				{
					fireX = velX + actor->transform.pos.x;
					fireY = actor->transform.pos.y - 7424;
					fireZ = velZ + actor->transform.pos.z;
				}
				else
				{
					fireX = actor->transform.pos.x - 3 * velX;
					fireY = actor->transform.pos.y - 1024;
					fireZ = actor->transform.pos.z - 3 * velZ;
				}

				if (g_tickState[7])
				{
					particle = Nu3D::Particles::SpawnFromPreset(fireX, fireY, fireZ, 17, 10);
					particle->rotSpeed = *g_randDatBufferPtr++ - 128;
					particle->width = 40;
					particle->height = 40;
				}

				char randomBits = *g_randDatBufferPtr++ & 3;

				if (randomBits && (actor->primaryAnimTime & 0xFFFF0000) == 0xA0000)
				{
					particle = Nu3D::Particles::SpawnFromPreset(fireX, fireY, fireZ, 4, 4);
					particle->lifetime = 2 * (*g_randDatBufferPtr & 0xF) + 24;
					++g_randDatBufferPtr;
				}
			}
		LBL_UPDATE_HEALTH_BAR:
			if (AlsToyBarn::g_bossState == 2)
			{
				g_bossHealthBar = 54 * (actor->actorPhase - 9) / 20;

				if (g_curSectorCopy1 == 4)
					g_hudWidgetTimers[7] = 90;
			}
		}

		// FUNCTION: TOY2 0x00420ED0
		void Chick(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			actor->unkShort4 -= Renderer::g_frameDelta;

			if (actor->unkShort4 <= 0)
			{
				actor->unkShort4 = (*g_randDatBufferPtr++ & 0x7F) + 60;
				AudioManager::PlaySoundEffect(119, &actor->transform.pos);
			}

			if ((actor->actorFlags & Actor::ACTOR_PLAYER_TRIGGER) != 0 && actor->actorPhase == 102)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(119, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x00422660
		void BBuggy(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			int16_t localForwardSpeed = context->localForwardSpeed;
			int32_t flash;
			int16_t hitAngle;
			CharacterLoader::CreatureHitVolume* hitVolume;
			int32_t spawnX;
			int32_t spawnY;
			int32_t spawnZ;
			int32_t count;
			int32_t wheelState;
			int16_t primaryAnimIdx;
			Nu3D::Particles::ParticleInstance* leftWheel;
			Nu3D::Particles::ParticleInstance* rightWheel;
			int32_t headOffset[4];
			Transform origin;

			if (localForwardSpeed > 0)
			{
				AudioManager::g_pitchArray[0] = 4 * localForwardSpeed + 2048;
				AudioManager::PlaySoundEffect(127, &actor->transform.pos);
			}

			if (g_curSectorCopy2 != 5)
			{
				actor->motionTargetPos.x = actor->boundary.x;
				actor->motionTargetPos.y = actor->boundary.y;
				actor->motionTargetPos.z = actor->boundary.z;
			}

			flash = (AlsSpaceLand::g_tintBlink - 1) & 1;
			AlsSpaceLand::g_tintBlink = flash;

			if (actor->actorPhase != AlsSpaceLand::g_lastBossPhase)
			{
				AlsSpaceLand::g_lastBossPhase = actor->actorPhase;
				AlsSpaceLand::g_hitFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				flash = AlsSpaceLand::g_tintBlink;
			}

			if (AlsSpaceLand::g_bossState <= 1)
				goto LBL_CLEAR_TINT;

			AlsSpaceLand::g_hitFlashTimer -= Renderer::g_frameDelta;

			if (AlsSpaceLand::g_hitFlashTimer < 0)
			{
				AlsSpaceLand::g_hitFlashTimer = 0;

				if (AlsSpaceLand::g_bossState == 2)
					*(uint8_t*)&actor->creatureRam->defenseMode = 7;

				goto LBL_CLEAR_TINT;
			}

			if (! flash)
			{
			LBL_CLEAR_TINT:
				actor->useTint = 0;
				goto LBL_UPDATE_FIGHT;
			}

			actor->useTint = 1;
			actor->actorTint.r = 0x2000;
			actor->actorTint.g = 0x2000;
			actor->actorTint.b = 0x2000;
		LBL_UPDATE_FIGHT:
			if (AlsSpaceLand::g_bossState == 2)
			{
				AlsSpaceLand::g_unk52FB9C -= Renderer::g_frameDelta;

				if (AlsSpaceLand::g_unk52FB9C >= 0)
				{
					if (AlsSpaceLand::g_unk52FB9C < 40)
					{
						if (g_tickState[8])
						{
							AudioManager::PlaySoundEffect(2, &actor->transform.pos);
							memset(headOffset, 0, 12);
							origin.pos.x = actor->transform.pos.x + (Numerics::g_sinCosLUT[actor->transform.angles.yaw] >> 2);
							origin.pos.y = actor->transform.pos.y - 4096;
							origin.pos.z = actor->transform.pos.z + (Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1024) & 0xFFF] >> 2);
							SpawnBeamShot(0, actor->transform.angles.yaw, 0, &origin, (Transform*)headOffset, 4, 0);

							if (actor->transform.pos.y - 4096 < g_buzzActor.transform.pos.y)
							{
								if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &actor->transform.pos, 512))
								{
									hitAngle = Nu3D::Math::CartesianToFixedAngle(
										g_buzzActor.transform.pos.x - actor->transform.pos.x, g_buzzActor.transform.pos.z - actor->transform.pos.z);

									if (((hitAngle - actor->transform.angles.yaw + 32) & 0xFFFu) < 0x40)
									{
										Buzz::HandleDamage(hitAngle, 2);
										Lighting::SpawnLight(
											g_buzzActor.transform.pos.x,
											g_buzzActor.transform.pos.y,
											g_buzzActor.transform.pos.z,
											15728640,
											16,
											g_buzzActor.transform.pos.z);
									}
								}
							}
						}
					}
				}
				else
				{
					AlsSpaceLand::g_unk52FB9C = 240;
				}

				g_bossHealthBar = 54 * (actor->actorPhase - 9) / 20;

				if (g_curSectorCopy2 == 5)
				{
					g_hudWidgetTimers[7] = 90;
					Camera::g_cameraFocusPos = actor->transform.pos;
					AlsSpaceLand::g_unk52FB7C -= Renderer::g_frameDelta;

					if (AlsSpaceLand::g_unk52FB7C <= 0)
					{
						AlsSpaceLand::g_unk52FB7C = *g_randDatBufferPtr++ + 1800;
						AudioManager::Preset::PlayOneShotSound(212, (Toy2::CreatureActor*)&g_buzzActor);
					}
				}

				actor->unkShort4 -= Renderer::g_frameDelta;

				if (actor->unkShort4 < 0)
				{
					AudioManager::PlaySoundEffect(76, &actor->transform.pos);
					int32_t yawAngle = actor->transform.angles.yaw;
					int32_t actorZ = actor->transform.pos.z;
					actor->unkShort4 = 400;
					Nu3D::Particles::SpawnInstance(
						actor->transform.pos.x + (Numerics::g_sinCosLUT[(yawAngle - 2048) & 0xFFF] >> 2),
						actor->transform.pos.y - 0x2000,
						actorZ + (Numerics::g_sinCosLUT[(yawAngle - 1024) & 0xFFF] >> 2),
						0,
						-2,
						0,
						4 * yawAngle,
						0,
						128,
						114)
						->pitchAngle = 1024;
				}
			}

			if (actor->actorPhase < 10 && AlsSpaceLand::g_bossState == 2)
			{
				count = 5;
				actor->movementData = Actor::g_movementData[35] + 34;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				hitVolume = actor->hitVolumes;
				actor->actorFlags &= ~0x100;
				spawnX = actor->transform.pos.x + hitVolume->offset.x;
				spawnY = actor->transform.pos.y + hitVolume->offset.y;
				spawnZ = actor->transform.pos.z + hitVolume->offset.z;

				do
				{
					Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnFromPreset(spawnX, spawnY, spawnZ, 35, 14);
					particle->rotSpeed = *g_randDatBufferPtr - 128;
					++g_randDatBufferPtr;
					--count;
				} while (count);

				Lighting::SpawnLight(spawnX, spawnY, spawnZ, 15761408, 32, (int32_t)actor);
				AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
				AlsSpaceLand::g_bossState = 3;
				g_bossHealthBar = 0;
			}

			wheelState = 0;

			if (g_tickState[4])
			{
				primaryAnimIdx = actor->primaryAnimIdx;

				if (primaryAnimIdx == 1 && actor->primaryAnimTime < 0x80000)
					wheelState = 2;

				if (primaryAnimIdx || abs(context->localStrafeSpeed) <= 0x200)
				{
					if (! wheelState)
						goto LBL_EMIT_TRAIL;
				}
				else
				{
					wheelState = 1;
				}

				leftWheel = Nu3D::Particles::SpawnFromPreset(
					(Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1664) & 0xFFF] >> 1) + actor->transform.pos.x,
					actor->transform.pos.y - 2048,
					(Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 1408) & 0xFFF] >> 1) + actor->transform.pos.z,
					42,
					10);
				leftWheel->rotSpeed = *g_randDatBufferPtr++ - 128;

				if (wheelState == 2)
				{
					leftWheel->velX = -128;
					leftWheel->velZ = 256;
				}

				rightWheel = Nu3D::Particles::SpawnFromPreset(
					(Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 1664) & 0xFFF] >> 1) + actor->transform.pos.x,
					actor->transform.pos.y - 2048,
					(Numerics::g_sinCosLUT[(actor->transform.angles.yaw - 640) & 0xFFF] >> 1) + actor->transform.pos.z,
					42,
					10);
				rightWheel->rotSpeed = *g_randDatBufferPtr++ - 128;

				if (wheelState == 2)
				{
					rightWheel->velX = -128;
					rightWheel->velZ = 256;
				}

				AudioManager::PlaySoundEffect(54, &actor->transform.pos);
			}
		LBL_EMIT_TRAIL:
			if (actor->primaryAnimIdx == 2)
			{
				if (g_tickState[7])
				{
					Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnFromPreset(
						actor->transform.pos.x - Numerics::g_sinCosLUT[actor->transform.angles.yaw] / 3,
						actor->transform.pos.y - 0x2000,
						actor->transform.pos.z - Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1024) & 0xFFF] / 3,
						17,
						10);
					particle->rotSpeed = *g_randDatBufferPtr - 128;
					++g_randDatBufferPtr;
				}
			}
		}

		// FUNCTION: TOY2 0x00422C70
		void Martian(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			actor->unkShort4 -= Renderer::g_frameDelta;

			if (actor->unkShort4 <= 0)
			{
				actor->unkShort4 = (*g_randDatBufferPtr++ & 0x7F) + 300;
				AudioManager::PlaySoundEffect(128, &actor->transform.pos);
			}

			if ((actor->actorFlags & 0x200) != 0 && actor->actorPhase == 102)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(184, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x00425700
		void GunsP(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			int32_t flash = (ElevatorHop::g_tintBlink - 1) & 1;
			int32_t shotIndex;
			int32_t rotSpeed;
			Vector3IPSX spawnPos;

			ElevatorHop::g_tintBlink = flash;

			if (actor->actorPhase != ElevatorHop::g_lastBossPhase)
			{
				ElevatorHop::g_lastBossPhase = actor->actorPhase;
				ElevatorHop::g_hitFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				AudioManager::PlaySoundEffect(138, &actor->transform.pos);
				flash = ElevatorHop::g_tintBlink;
			}

			if (ElevatorHop::g_bossState > 1)
			{
				ElevatorHop::g_hitFlashTimer -= Renderer::g_frameDelta;

				if (ElevatorHop::g_hitFlashTimer >= 0)
				{
					if (flash)
					{
						actor->useTint = 1;
						actor->actorTint.r = 0x2000;
						actor->actorTint.g = 0x2000;
						actor->actorTint.b = 0x2000;
						goto LABEL_9;
					}
				}
				else
				{
					ElevatorHop::g_hitFlashTimer = 0;
					*(uint8_t*)&actor->creatureRam->defenseMode = 7;
				}
			}

			actor->useTint = 0;
		LABEL_9:
			if (ElevatorHop::g_bossState == 2)
			{
				ElevatorHop::g_unk52FC40 -= Renderer::g_frameDelta;

				if (ElevatorHop::g_unk52FC40 < 0)
				{
					shotIndex = ++ElevatorHop::g_unk52FC48;

					if (ElevatorHop::g_unk52FC48 >= 6)
					{
						shotIndex = 0;
						ElevatorHop::g_unk52FC48 = 0;
					}

					ElevatorHop::g_unk52FC40 = ElevatorHop::g_unk4F3780[shotIndex];

					if (g_buzzActor.transform.pos.y > -1844489)
					{
						spawnPos.x = 0;
						spawnPos.y = -500;
						spawnPos.z = -200;
						Actor::ResolveBoneAttachmentPos(&spawnPos, actor, 0);

						if (ElevatorHop::g_unk52FC48)
						{
							Nu3D::Particles::SpawnInstance(
								spawnPos.x,
								spawnPos.y,
								spawnPos.z,
								Numerics::g_sinCosLUT[actor->transform.angles.yaw] >> 2,
								-1024,
								Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1024) & 0xFFF] >> 2,
								64,
								0,
								0,
								119);
							AudioManager::PlaySoundEffect(137, &actor->transform.pos);
						}
						else
						{
							rotSpeed = *g_randDatBufferPtr++ - 128;
							Nu3D::Particles::SpawnInstance(spawnPos.x, spawnPos.y, spawnPos.z, 0, -2, 0, 4 * actor->transform.angles.yaw, 0, rotSpeed, 89)
								->pitchAngle = 0;
							AudioManager::PlaySoundEffect(139, &actor->transform.pos);
						}
					}
				}

				if (ElevatorHop::g_bossFanSpeed > 1024 || Actor::IsInsideBounds(&actor->transform.pos, -31232, 31232, -31232, 31232))
				{
					int32_t boundaryY = actor->boundary.y;
					actor->actorFlags |= 0x10;
					bool isAnim1 = actor->primaryAnimIdx == 1;
					actor->motionTargetPos.y = boundaryY - 24576;

					if (isAnim1)
					{
						AudioManager::PlaySoundEffect(136, &actor->transform.pos);
						Actor::SetAnimation(actor, 2, 2);
					}
				}
				else
				{
					actor->actorFlags &= ~0x10;
					bool isAnim2 = actor->primaryAnimIdx == 2;
					actor->motionTargetPos.y = actor->boundary.y;

					if (isAnim2)
					{
						AudioManager::PlaySoundEffect(136, &actor->transform.pos);
						Actor::SetAnimation(actor, 1, 1);
					}
				}

				g_bossHealthBar = 54 * actor->actorPhase / 30;

				if (g_buzzActor.transform.pos.y <= -1844489)
				{
					*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				}
				else
				{
					g_hudWidgetTimers[7] = 90;

					if (! ElevatorHop::g_hitFlashTimer)
						*(uint8_t*)&actor->creatureRam->defenseMode = 7;
				}
			}
		}

		// FUNCTION: TOY2 0x004259B0
		void Mouse(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			if (actor->actorPhase == 102)
			{
				actor->unkShort4 -= Renderer::g_frameDelta;

				if (actor->unkShort4 <= 0)
				{
					actor->unkShort4 = (*g_randDatBufferPtr++ & 0x7F) + 90;
					AudioManager::PlaySoundEffect(142, &actor->transform.pos);
				}
			}

			if (actor->creatureRam->latSpeedNoTarget <= 0x7Fu)
			{
				actor->transform.angles.pitch = 3072;
				actor->rollAngle = 2048;
			}

			if ((actor->actorFlags & 0x200) != 0 && actor->actorPhase == 102)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(142, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x004282D0
		void GunsL_Level11(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			int32_t flash = (AlsPenthouse::g_tintBlink - 1) & 1;
			int32_t fired;
			int32_t yawAngle;
			int32_t count;
			Vector3IPSX spawnPos;

			AlsPenthouse::g_tintBlink = flash;

			if (actor->actorPhase != AlsPenthouse::g_lastBossPhase)
			{
				AlsPenthouse::g_lastBossPhase = actor->actorPhase;
				AlsPenthouse::g_hitFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				AudioManager::PlaySoundEffect(165, &actor->transform.pos);
				flash = AlsPenthouse::g_tintBlink;
			}

			if (AlsPenthouse::g_bossState != 2)
				goto LBL_CLEAR_TINT;

			AlsPenthouse::g_hitFlashTimer -= Renderer::g_frameDelta;

			if (AlsPenthouse::g_hitFlashTimer < 0)
			{
				AlsPenthouse::g_hitFlashTimer = 0;
				*(uint8_t*)&actor->creatureRam->defenseMode = 7;
			LBL_CLEAR_TINT:
				actor->useTint = 0;
				goto LBL_UPDATE_ATTACK;
			}

			if (! flash)
				goto LBL_CLEAR_TINT;

			actor->useTint = 1;
			actor->actorTint.r = 0x2000;
			actor->actorTint.g = 0x2000;
			actor->actorTint.b = 0x2000;
		LBL_UPDATE_ATTACK:
			if (g_buzzActor.transform.pos.y < 113825 || g_buzzActor.transform.pos.y > 140293)
			{
				actor->motionTargetPos.x = actor->boundary.x;
				actor->motionTargetPos.z = actor->boundary.z;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
			}
			else if (! AlsPenthouse::g_hitFlashTimer)
			{
				*(uint8_t*)&actor->creatureRam->defenseMode = 7;
			}

			int16_t shotTimer = actor->unkShort4;

			if (shotTimer)
			{
				fired = 0;

				if (shotTimer > 20)
				{
					fired = 1;
					memset(&spawnPos, 0, sizeof(spawnPos));
					Actor::ResolveBoneAttachmentPos(&spawnPos, actor, 15);
					actor->unkShort4 = 10;
					AudioManager::PlaySoundEffect(147, &actor->transform.pos);
				}

				actor->unkShort4 -= Renderer::g_frameDelta;

				if (actor->unkShort4 > 0)
				{
					if (! fired)
						goto LBL_UPDATE_FIGHT;
				}
				else
				{
					memset(&spawnPos, 0, sizeof(spawnPos));
					Actor::ResolveBoneAttachmentPos(&spawnPos, actor, 16);
					actor->unkShort4 = 0;
					AudioManager::PlaySoundEffect(148, &actor->transform.pos);
				}

				yawAngle = Nu3D::Math::CartesianToFixedAngle(g_buzzActor.transform.pos.x - spawnPos.x, g_buzzActor.transform.pos.z - spawnPos.z) & 0xFFF;

				if (((yawAngle - actor->transform.angles.yaw + 256) & 0xFFFu) > 0x200)
					yawAngle = actor->transform.angles.yaw;

				Nu3D::Particles::SpawnInstance(
					spawnPos.x,
					spawnPos.y,
					spawnPos.z,
					Numerics::g_sinCosLUT[yawAngle] >> 2,
					512,
					Numerics::g_sinCosLUT[(yawAngle + 1024) & 0xFFF] >> 2,
					0,
					0,
					0,
					97);

				if ((actor->actorFlags & 1) != 0)
				{
					count = 5;

					do
					{
						Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnFromPreset(spawnPos.x, spawnPos.y, spawnPos.z, 100, 15);
						particle->rotSpeed = *g_randDatBufferPtr - 128;
						--count;
						++g_randDatBufferPtr;
					} while (count);
				}
			}
		LBL_UPDATE_FIGHT:
			if (AlsPenthouse::g_bossState == 2)
			{
				g_bossHealthBar = 54 * (actor->actorPhase - 9) / 20;

				if (g_curSectorCopy1 == 2 && g_buzzActor.transform.pos.y < 140293)
					g_hudWidgetTimers[7] = 90;
			}

			if (actor->actorPhase < 10 && AlsPenthouse::g_bossState == 2)
			{
				actor->movementData = Actor::g_movementData[33] + 52;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				actor->actorFlags &= ~0x100;
				AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
				AlsPenthouse::g_bossState = 3;
				g_bossHealthBar = 0;
				actor->scriptWaitTimer = 0;
			}

			if (AlsPenthouse::g_bossState >= 2)
			{
				if (actor->transform.pos.z >= -374000)
				{
					actor->boundary.x = -689568;
					actor->boundary.z = -278464;
					actor->creatureRam->boundHalfX = 96;
					actor->creatureRam->boundHalfZ = 382;
				}
				else
				{
					actor->boundary.x = -643104;
					actor->boundary.z = -401472;
					actor->creatureRam->boundHalfX = 299;
					actor->creatureRam->boundHalfZ = 112;
				}
			}

			if (AlsPenthouse::g_bossState == 200)
			{
				actor->transform.pos.x = actor->boundary.x;
				actor->transform.pos.z = actor->boundary.z;
			}
		}

		// FUNCTION: TOY2 0x00428650
		void Rabid(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			actor->unkShort4 -= Renderer::g_frameDelta;

			if (actor->unkShort4 <= 0)
			{
				actor->unkShort4 = (*g_randDatBufferPtr++ & 0x7F) + 60;
				AudioManager::PlaySoundEffect(150, &actor->transform.pos);
			}

			if ((actor->actorFlags & 0x200) != 0 && actor->actorPhase == 102)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(150, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x0042BE60
		void ProsP_Level13(Toy2::CreatureActor::ActorBehaviourContext* l_actor)
		{
			Toy2::CreatureActor* actor = l_actor->actor;
			int32_t flash = (AirportInfiltration::g_tintBlink - 1) & 1;
			int32_t soundIndex;
			int32_t randValue;
			int32_t yawAngle;
			int32_t cosValue;

			AirportInfiltration::g_tintBlink = flash;

			if (actor->actorPhase != AirportInfiltration::g_lastBossPhase)
			{
				AirportInfiltration::g_lastBossPhase = actor->actorPhase;
				AirportInfiltration::g_hitFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				soundIndex = *g_randDatBufferPtr++ & 3;

				if (soundIndex == 3)
					soundIndex = 0;

				AudioManager::Preset::PlayOneShotSound2(soundIndex + 196, actor);
				flash = AirportInfiltration::g_tintBlink;
			}

			if (AirportInfiltration::g_bossState == 2)
			{
				AirportInfiltration::g_unk52FF30 -= Renderer::g_frameDelta;

				if (AirportInfiltration::g_unk52FF30 < 0)
				{
					randValue = *g_randDatBufferPtr++;
					AirportInfiltration::g_unk52FF30 = 2 * randValue + 400;
					AudioManager::Preset::PlayOneShotSound2(195, actor);
					flash = AirportInfiltration::g_tintBlink;
				}

				AirportInfiltration::g_hitFlashTimer -= Renderer::g_frameDelta;

				if (AirportInfiltration::g_hitFlashTimer >= 0)
				{
					if (flash)
					{
						actor->useTint = 1;
						actor->actorTint.r = 0x2000;
						actor->actorTint.g = 0x2000;
						actor->actorTint.b = 0x2000;
						goto LABEL_11;
					}
				}
				else
				{
					AirportInfiltration::g_hitFlashTimer = 0;
					*(uint8_t*)&actor->creatureRam->defenseMode = 6;
				}
			}

			actor->useTint = 0;
		LABEL_11:
			if ((l_actor->targetFlags & 1) != 0)
			{
				if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &actor->transform.pos, 200))
				{
					if (actor->primaryAnimIdx == 4)
					{
						actor->groundAnimSpeed = 0xD0;
						actor->airAnimSpeed = 0xD0;
						Actor::SetAnimation(actor, 3, 9);
						actor->creatureRam->speedTarget = 0;
						AirportInfiltration::g_unk52FEE8 = 44;

						if (! AudioManager::IsActorSoundPlaying((BuzzActor*)actor))
							AudioManager::Preset::PlayOneShotSound2(194, actor);
					}
				}
			}

			if (actor->primaryAnimIdx == 3 && (actor->primaryAnimTime & 0xFFFF0000) > 1376256)
			{
				actor->scriptWaitTimer = 0;
				actor->movementData = Actor::g_movementData[41] + 16;
				actor->creatureRam->speedTarget = 16;
				actor->actorFlags &= 0xFFF3;
			}

			if (AirportInfiltration::g_unk52FEE8)
			{
				AirportInfiltration::g_unk52FEE8 -= Renderer::g_frameDelta;

				if (AirportInfiltration::g_unk52FEE8 <= 0)
				{
					yawAngle = actor->transform.angles.yaw;
					cosValue = Numerics::g_sinCosLUT[(yawAngle + 1024) & 0xFFF];
					Nu3D::Particles::SpawnInstance(
						actor->transform.pos.x + (cosValue >> 3),
						actor->transform.pos.y - 2048,
						actor->transform.pos.z + (Numerics::g_sinCosLUT[(yawAngle - 2048) & 0xFFF] >> 3),
						Numerics::g_sinCosLUT[yawAngle] >> 2,
						0,
						cosValue >> 2,
						0,
						(2047 - yawAngle) & 0xFFF,
						0,
						104);
					AudioManager::PlaySoundEffect(166, &actor->transform.pos);
					AirportInfiltration::g_unk52FEE8 = 0;
				}
			}

			if (AirportInfiltration::g_bossState == 2)
			{
				g_hudWidgetTimers[7] = 90;
				g_bossHealthBar = 54 * (actor->actorPhase - 9) / 20;
			}

			if (actor->actorPhase < 10 && AirportInfiltration::g_bossState == 2)
			{
				actor->movementData = Actor::g_movementData[41] + 45;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				actor->actorFlags &= 0xFEF7;
				actor->scriptWaitTimer = 0;
				AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
				AirportInfiltration::g_bossState = 3;
				g_bossHealthBar = 0;
				AirportInfiltration::g_unk52FEE8 = 0;
				actor->creatureRam->speedTarget = 0;
			}
		}

		// FUNCTION: TOY2 0x0042C150
		void Pilot(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			actor->unkShort4 -= Renderer::g_frameDelta;

			if (actor->unkShort4 <= 0 && actor->actorPhase == 102)
			{
				actor->unkShort4 = (*g_randDatBufferPtr++ & 0x7F) + 90;
				AudioManager::PlaySoundEffect(107, &actor->transform.pos);
			}

			if ((actor->actorFlags & 0x200) != 0 && actor->actorPhase == 102)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(108, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x0042D3E0
		void Smith_Level14(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			int32_t flash = (TarmacTrouble::g_tintBlink - 1) & 1;
			int32_t throwTimer;
			Vector3IPSX spawnPos;

			TarmacTrouble::g_tintBlink = flash;

			if (actor->actorPhase != TarmacTrouble::g_lastBossPhase)
			{
				TarmacTrouble::g_lastBossPhase = actor->actorPhase;
				TarmacTrouble::g_hitFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				flash = TarmacTrouble::g_tintBlink;
			}

			if (TarmacTrouble::g_bossState != 2)
				goto LABEL_8;

			TarmacTrouble::g_hitFlashTimer -= Renderer::g_frameDelta;

			if (TarmacTrouble::g_hitFlashTimer < 0)
			{
				TarmacTrouble::g_hitFlashTimer = 0;
				*(uint8_t*)&actor->creatureRam->defenseMode = 6;
			LABEL_8:
				actor->useTint = 0;
				goto LABEL_9;
			}

			if (! flash)
				goto LABEL_8;

			actor->useTint = 1;
			actor->actorTint.r = 0x2000;
			actor->actorTint.g = 0x2000;
			actor->actorTint.b = 0x2000;
		LABEL_9:
			if ((context->targetFlags & 1) != 0 && Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &actor->transform.pos, 200)
				&& actor->primaryAnimIdx == 1)
			{
				Actor::SetAnimation(actor, 3, 24);
				throwTimer = 63;
				actor->creatureRam->speedTarget = 0;
				TarmacTrouble::g_unk52FFE8 = 63;
			}
			else
			{
				throwTimer = TarmacTrouble::g_unk52FFE8;
			}

			if (actor->primaryAnimIdx == 3 && (actor->primaryAnimTime & 0xFFFF0000) > 3014656)
			{
				actor->scriptWaitTimer = 0;
				actor->movementData = Actor::g_movementData[39] + 16;
				actor->creatureRam->speedTarget = 16;
				actor->actorFlags &= 0xFFF3;
				throwTimer = TarmacTrouble::g_unk52FFE8;
			}

			if (throwTimer)
			{
				TarmacTrouble::g_unk52FFE8 = throwTimer - Renderer::g_frameDelta;

				if (throwTimer - (int32_t)Renderer::g_frameDelta <= 0)
				{
					spawnPos.x = 180;
					spawnPos.y = -150;
					spawnPos.z = -50;
					Actor::ResolveBoneAttachmentPos(&spawnPos, actor, 4);
					Nu3D::Particles::SpawnInstance(spawnPos.x, spawnPos.y, spawnPos.z, 0, -2, 0, 4 * actor->transform.angles.yaw, 0, 0, 102)->pitchAngle = -1;
					TarmacTrouble::g_unk52FFE8 = 0;
					AudioManager::PlaySoundEffect(167, &actor->transform.pos);
				}
			}

			if (TarmacTrouble::g_bossState == 2)
			{
				g_hudWidgetTimers[7] = 90;
				g_bossHealthBar = 54 * (actor->actorPhase - 9) / 20;
			}

			if (actor->actorPhase < 10 && TarmacTrouble::g_bossState == 2)
			{
				actor->movementData = Actor::g_movementData[39] + 45;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				actor->actorFlags &= 0xFEF7;
				actor->scriptWaitTimer = 0;
				AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
				TarmacTrouble::g_bossState = 3;
				g_bossHealthBar = 0;
				TarmacTrouble::g_unk52FFE8 = 0;
				actor->creatureRam->speedTarget = 16;
			}
		}

		// FUNCTION: TOY2 0x0042D620
		void Luggage(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;

			if ((actor->actorFlags & Actor::ACTOR_PLAYER_TRIGGER) != 0 && actor->actorPhase == 102)
			{
				++g_collectionCount;
				Particles::SpawnCollectSparkle(actor->transform.pos.x, actor->transform.pos.y - 0x2000, actor->transform.pos.z, 50);
				AudioManager::PlaySoundEffect(31, &actor->transform.pos);
				Actor::Kill(actor, 2);
			}
		}

		// FUNCTION: TOY2 0x0042F310
		void Smith(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			int32_t flash = (FinalShowdown::g_blacksmithFlash - 1) & 1;
			Toy2::CreatureActor* actor = context->actor;
			int32_t throwTimer;
			Vector3IPSX spawnPos;

			FinalShowdown::g_blacksmithFlash = flash;

			if (actor->actorPhase != FinalShowdown::g_blacksmithLastPhase)
			{
				FinalShowdown::g_blacksmithLastPhase = actor->actorPhase;
				FinalShowdown::g_blacksmithFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				flash = FinalShowdown::g_blacksmithFlash;
			}

			if (FinalShowdown::g_blacksmithState != 2)
				goto LABEL_8;

			FinalShowdown::g_blacksmithFlashTimer -= Renderer::g_frameDelta;

			if (FinalShowdown::g_blacksmithFlashTimer < 0)
			{
				FinalShowdown::g_blacksmithFlashTimer = 0;
				*(uint8_t*)&actor->creatureRam->defenseMode = 6;
			LABEL_8:
				actor->useTint = 0;
				goto LABEL_9;
			}

			if (! flash)
				goto LABEL_8;

			actor->useTint = 1;
			actor->actorTint.r = 0x2000;
			actor->actorTint.g = 0x2000;
			actor->actorTint.b = 0x2000;
		LABEL_9:
			if ((context->targetFlags & 1) != 0 && Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &actor->transform.pos, 300)
				&& actor->primaryAnimIdx == 1)
			{
				Actor::SetAnimation(actor, 3, 24);
				throwTimer = 63;
				actor->creatureRam->speedTarget = 0;
				FinalShowdown::g_blacksmithAttackTimer = 63;
			}
			else
			{
				throwTimer = FinalShowdown::g_blacksmithAttackTimer;
			}

			if (actor->primaryAnimIdx == 3 && (actor->primaryAnimTime & 0xFFFF0000) > 3014656)
			{
				actor->scriptWaitTimer = 0;
				actor->movementData = Actor::g_movementData[39] + 16;
				actor->creatureRam->speedTarget = 16;
				actor->actorFlags &= 0xFFF3;
				throwTimer = FinalShowdown::g_blacksmithAttackTimer;
			}

			if (throwTimer)
			{
				FinalShowdown::g_blacksmithAttackTimer = throwTimer - Renderer::g_frameDelta;

				if (throwTimer - (int32_t)Renderer::g_frameDelta <= 0)
				{
					spawnPos.x = 180;
					spawnPos.y = -150;
					spawnPos.z = -50;
					Actor::ResolveBoneAttachmentPos(&spawnPos, actor, 4);
					Nu3D::Particles::SpawnInstance(spawnPos.x, spawnPos.y, spawnPos.z, 0, -2, 0, 4 * actor->transform.angles.yaw, 0, 0, 102)->pitchAngle = -1;
					FinalShowdown::g_blacksmithAttackTimer = 0;
					AudioManager::PlaySoundEffect(167, &actor->transform.pos);
				}
			}

			if (actor->actorPhase < 10 && FinalShowdown::g_blacksmithState == 2)
			{
				actor->movementData = Actor::g_movementData[39] + 45;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				actor->actorFlags &= 0xFEF7;
				actor->scriptWaitTimer = 0;
				AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
				FinalShowdown::g_blacksmithState = 3;

				if (++FinalShowdown::g_fightProgress == 3)
					FinalShowdown::g_lastDefeatedBoss = 0;

				FinalShowdown::g_blacksmithAttackTimer = 0;
				actor->creatureRam->speedTarget = 16;
			}
		}

		// FUNCTION: TOY2 0x0042F530
		void GunsL(Toy2::CreatureActor::ActorBehaviourContext* context)
		{
			Toy2::CreatureActor* actor = context->actor;
			int32_t flash = (FinalShowdown::g_gunslingerFlash - 1) & 1;
			int32_t fired;
			int32_t yawAngle;
			int32_t count;
			Vector3IPSX spawnPos;

			FinalShowdown::g_gunslingerFlash = flash;

			if (actor->actorPhase != FinalShowdown::g_gunslingerLastPhase)
			{
				FinalShowdown::g_gunslingerLastPhase = actor->actorPhase;
				FinalShowdown::g_gunslingerFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				AudioManager::PlaySoundEffect(193, &actor->transform.pos);
				flash = FinalShowdown::g_gunslingerFlash;
			}

			if (FinalShowdown::g_gunslingerState == 2)
			{
				FinalShowdown::g_gunslingerFlashTimer -= Renderer::g_frameDelta;

				if (FinalShowdown::g_gunslingerFlashTimer >= 0)
				{
					if (flash)
					{
						actor->useTint = 1;
						actor->actorTint.r = 0x2000;
						actor->actorTint.g = 0x2000;
						actor->actorTint.b = 0x2000;
						goto LBL_UPDATE_ATTACK;
					}
				}
				else
				{
					FinalShowdown::g_gunslingerFlashTimer = 0;
					*(uint8_t*)&actor->creatureRam->defenseMode = 7;
				}
			}

			actor->useTint = 0;
		LBL_UPDATE_ATTACK:
			int16_t shotTimer = actor->unkShort4;

			if (shotTimer)
			{
				fired = 0;

				if (shotTimer > 20)
				{
					fired = 1;
					memset(&spawnPos, 0, sizeof(spawnPos));
					Actor::ResolveBoneAttachmentPos(&spawnPos, actor, 15);
					actor->unkShort4 = 10;
				}

				actor->unkShort4 -= Renderer::g_frameDelta;

				if (actor->unkShort4 > 0)
				{
					if (! fired)
						goto LBL_CHECK_DEATH;
				}
				else
				{
					memset(&spawnPos, 0, sizeof(spawnPos));
					Actor::ResolveBoneAttachmentPos(&spawnPos, actor, 16);
					actor->unkShort4 = 0;
				}

				AudioManager::PlaySoundEffect(86, &actor->transform.pos);
				yawAngle = Nu3D::Math::CartesianToFixedAngle(g_buzzActor.transform.pos.x - spawnPos.x, g_buzzActor.transform.pos.z - spawnPos.z) & 0xFFF;

				if (((yawAngle - actor->transform.angles.yaw + 256) & 0xFFFu) > 0x200)
					yawAngle = actor->transform.angles.yaw;

				Nu3D::Particles::SpawnInstance(
					spawnPos.x,
					spawnPos.y,
					spawnPos.z,
					Numerics::g_sinCosLUT[yawAngle] >> 2,
					512,
					Numerics::g_sinCosLUT[(yawAngle + 1024) & 0xFFF] >> 2,
					0,
					0,
					0,
					97);

				if ((actor->actorFlags & 1) != 0)
				{
					count = 5;

					do
					{
						Nu3D::Particles::ParticleInstance* particle = Nu3D::Particles::SpawnFromPreset(spawnPos.x, spawnPos.y, spawnPos.z, 100, 15);
						particle->rotSpeed = *g_randDatBufferPtr - 128;
						--count;
						++g_randDatBufferPtr;
					} while (count);
				}
			}
		LBL_CHECK_DEATH:
			if (actor->actorPhase < 10 && FinalShowdown::g_gunslingerState == 2)
			{
				actor->movementData = Actor::g_movementData[33] + 52;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				actor->actorFlags &= ~0x100;
				AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
				FinalShowdown::g_gunslingerState = 3;

				if (++FinalShowdown::g_fightProgress == 3)
					FinalShowdown::g_lastDefeatedBoss = 1;

				actor->scriptWaitTimer = 0;
			}
		}

		// FUNCTION: TOY2 0x0042F7B0
		void ProsP(Toy2::CreatureActor::ActorBehaviourContext* l_actor)
		{
			Toy2::CreatureActor* actor = l_actor->actor;
			int32_t flash = (FinalShowdown::g_prospectorFlash - 1) & 1;
			int32_t soundIndex;
			int32_t randValue;
			int32_t yawAngle;
			int32_t cosValue;

			FinalShowdown::g_prospectorFlash = flash;

			if (actor->actorPhase != FinalShowdown::g_prospectorLastPhase)
			{
				FinalShowdown::g_prospectorLastPhase = actor->actorPhase;
				FinalShowdown::g_prospectorFlashTimer = 60;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				soundIndex = *g_randDatBufferPtr++ & 3;

				if (soundIndex == 3)
					soundIndex = 0;

				AudioManager::Preset::PlayOneShotSound2(soundIndex + 196, actor);
				flash = FinalShowdown::g_prospectorFlash;
			}

			if (FinalShowdown::g_prospectorState == 2)
			{
				FinalShowdown::g_prospectorTauntTimer -= Renderer::g_frameDelta;

				if (FinalShowdown::g_prospectorTauntTimer < 0)
				{
					randValue = *g_randDatBufferPtr++;
					FinalShowdown::g_prospectorTauntTimer = 2 * randValue + 400;
					soundIndex = *g_randDatBufferPtr++ % 6;

					if (! soundIndex)
						soundIndex = -4;

					AudioManager::Preset::PlayOneShotSound(soundIndex + 199, actor);
					flash = FinalShowdown::g_prospectorFlash;
				}

				FinalShowdown::g_prospectorFlashTimer -= Renderer::g_frameDelta;

				if (FinalShowdown::g_prospectorFlashTimer >= 0)
				{
					if (flash)
					{
						actor->useTint = 1;
						actor->actorTint.r = 0x2000;
						actor->actorTint.g = 0x2000;
						actor->actorTint.b = 0x2000;
						goto LABEL_13;
					}
				}
				else
				{
					FinalShowdown::g_prospectorFlashTimer = 0;
					*(uint8_t*)&actor->creatureRam->defenseMode = 6;
				}
			}

			actor->useTint = 0;
		LABEL_13:
			if ((l_actor->targetFlags & 1) != 0)
			{
				if (Nu3D::Math::IsWithinDistance(&g_buzzActor.transform.pos, &actor->transform.pos, 300))
				{
					if (actor->primaryAnimIdx == 4)
					{
						actor->groundAnimSpeed = 0xD0;
						actor->airAnimSpeed = 0xD0;
						Actor::SetAnimation(actor, 3, 9);
						actor->creatureRam->speedTarget = 0;
						FinalShowdown::g_prospectorAttackTimer = 44;

						if (! AudioManager::IsActorSoundPlaying((BuzzActor*)actor))
							AudioManager::Preset::PlayOneShotSound2(194, actor);
					}
				}
			}

			if (actor->primaryAnimIdx == 3 && (actor->primaryAnimTime & 0xFFFF0000) > 1376256)
			{
				actor->scriptWaitTimer = 0;
				actor->movementData = Actor::g_movementData[41] + 16;
				actor->creatureRam->speedTarget = 16;
				actor->actorFlags &= 0xFFF3;
			}

			if (FinalShowdown::g_prospectorAttackTimer)
			{
				FinalShowdown::g_prospectorAttackTimer -= Renderer::g_frameDelta;

				if (FinalShowdown::g_prospectorAttackTimer <= 0)
				{
					yawAngle = actor->transform.angles.yaw;
					cosValue = Numerics::g_sinCosLUT[(yawAngle + 1024) & 0xFFF];
					Nu3D::Particles::SpawnInstance(
						actor->transform.pos.x + (cosValue >> 3),
						actor->transform.pos.y - 2048,
						actor->transform.pos.z + (Numerics::g_sinCosLUT[(yawAngle - 2048) & 0xFFF] >> 3),
						Numerics::g_sinCosLUT[yawAngle] >> 2,
						0,
						cosValue >> 2,
						0,
						(2047 - yawAngle) & 0xFFF,
						0,
						104);
					FinalShowdown::g_prospectorAttackTimer = 0;
					AudioManager::PlaySoundEffect(166, &actor->transform.pos);
				}
			}

			if (actor->actorPhase < 10 && FinalShowdown::g_prospectorState == 2)
			{
				actor->movementData = Actor::g_movementData[41] + 45;
				*(uint8_t*)&actor->creatureRam->defenseMode = 4;
				actor->actorFlags &= 0xFEF7;
				actor->scriptWaitTimer = 0;
				AudioManager::PlaySoundEffect(-2, &actor->transform.pos);
				FinalShowdown::g_prospectorState = 3;

				if (++FinalShowdown::g_fightProgress == 3)
					FinalShowdown::g_lastDefeatedBoss = 2;

				FinalShowdown::g_prospectorAttackTimer = 0;
				actor->creatureRam->speedTarget = 16;
			}
		}

		// FUNCTION: TOY2 0x0043C070
		void RCCar_Method1(Toy2::CreatureActor* a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5)
		{
			int32_t boneIndex = CharacterLoader::g_creatureAnimFiles[a1->creatureId]->firstBone + a2;
			Vector3I16PSX* angles = (Vector3I16PSX*)&Collision::g_mathScratch.matrixA;

			angles->x = (uint16_t)a3;
			angles->y = (uint16_t)a4;
			angles->z = (int16_t)a5;
			Nu3D::Math::EulerToRotationMatrix(angles, (Matrix3I16*)CharacterLoader::g_boneTransforms[boneIndex].rotation);
			Actor::SetNodeAngle(a1, a2, a3, a4, a5);
		}
	}
}
