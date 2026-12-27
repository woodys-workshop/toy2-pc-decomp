#pragma once

#include "Common.h"
#include "Numerics.h"
#include "Toy2/Levels.h"

namespace Toy2
{
	struct BuzzActor
	{
		// common variables
		Transform transform;
		int16_t rollAngle;
		int16_t primaryAnimIdx;
		int16_t creatureId;
		int16_t secondaryAnimIdx;
		int32_t primaryAnimTime;
		int32_t secondaryAnimTime;
		int32_t surfaceClampY;

		// --- buzz actor ---

		// lighting
		Vector3I16 lightDirection;
		int16_t unusedLightParam;
		Vector3I16 scale;
		int16_t scaleControl;
		RGBA lightColor;

		// bounding / flags
		Vector3I16 boundingOffset;
		int16_t boundingSphereRadius;
		int16_t actorFlags;
		int16_t visibilityDistance;

		// extra angles
		int32_t unusedVar1;
		int16_t facingAngle;
		int16_t unusedVar2;

		// respawn / target
		Vector3I respawnPos;
		int32_t respawnYawAngle;
		Vector3I motionTargetPos;

		// velocity
		int32_t velX;
		int32_t gravityVel;
		int32_t velForward;
		int32_t localForwardSpeed;
		int32_t localStrafeSpeed;
		
		// animation position
		int32_t currentAnimTime;
		int32_t animTrackPos;

		// y positioning
		int32_t floorYPos;
		int32_t isOnWalkableFloor;
		int16_t jumpState;
		int16_t collisionFlags; // TODO: correctly type/name

		// animation states
		int16_t animState;
		int16_t prevAnimState;

		// buzz timers / health tracking
		int16_t stunTimer;
		int16_t health;
		int16_t inhibitMovementTimer;
		int16_t lives;
		int16_t supportGraceTimer;
		int16_t coinsCollected;
	};

	namespace Buzz
	{
		struct MovementParams
		{
			int32_t groundAccel;
			int32_t airAccel;
			int32_t turnSpeed;
			int32_t initialJumpVelocity;
			int32_t maxSpeed;
			int32_t maxAirSpeed;
			int32_t maxTurnRate;
		};

		void Respawn();
		void UpdateAnimationState();
		void HandleDamage(int32_t hitAngle, int32_t hitType);
		void CheckParticleCollisions();
		void Init(Toy2::BuzzActor* buzzActor, int32_t levelIndex);
		void HandleGameplay(Toy2::BuzzActor* buzzActor);
		void UpdateRespawnAnchor();
		void UpdateContactEffects();
		void ResetGravityBoots();
		void ActivateRocketBoots(Toy2::Levels::Type63* a1);
		void DeactivateRocketBoots();
		void CancelGrapple();
		void TickGadgets();

		extern int32_t g_fireChargeTimer;
		extern int32_t g_ledgeClimbTimer;
		extern int32_t g_fallTimer;
		extern int32_t g_poleState;
		extern int32_t g_poleRecordOffset;
		extern int32_t g_surfaceQuality;
		extern int32_t g_ziplineState;
		extern int32_t g_buzzSlipTimer;
		extern int32_t g_isJumpStartValid;
		extern int32_t g_spinCharge;
		extern int32_t g_spinTimer;
		extern int32_t g_groundSlamTicker;
		extern int32_t g_fireHoldTimer;
		extern int32_t g_swingTimer;
		extern int32_t g_isInUpdraft;
		extern int32_t g_slideState;
		extern int32_t g_buzzActionState;
		extern int32_t g_curMoveableObject;
		extern int32_t g_savedGravityVel;
		extern int32_t g_grabAngle;
		extern int32_t g_pushStopTimer;
		extern int32_t g_contactEffectFlags;
		extern int32_t g_idleAnimState;
		extern int32_t g_greenGunCharge;
		extern int32_t g_jumpOffCooldown;
		extern int32_t g_underwaterYLevel;
		extern int32_t g_prevBuzzY;
		extern int32_t g_footprintTimer;
		extern int32_t g_currentFluidType;

		STATIC_ASSERT(sizeof(BuzzActor) == 0xA0);
		STATIC_ASSERT(sizeof(MovementParams) == 0x1C);
	}
}