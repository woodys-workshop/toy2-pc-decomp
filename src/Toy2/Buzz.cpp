#include "Toy2/Buzz.h"
#include "Toy2/Actor.h"
#include "Toy2/Collision.h"
#include "Toy2/Platform.h"
#include "Nu3D/Collision.h"
#include "Nu3D/Math.h"
#include "Toy2/Shadow.h"
#include "Toy2/MoveableObject.h"
#include "Toy2/Toy2.h"
#include "Toy2/Animation.h"
#include "Toy2/Levels/EvilEmperorZurg.h"
#include "Nu3D/Particles.h"
#include "Toy2/Camera.h"
#include "Renderer/Renderer.h"
#include "Renderer/Effects.h"
#include "AudioManager/AudioManager.h"
#include "Nu3D/Link.h"
#include "CharacterLoader.h"
#include "InputManager.h"
#include "Random.h"

#include <string.h>
#include <stdlib.h>
#include <math.h>

namespace Toy2
{
	namespace Buzz
	{
		// one entry of g_buzzAnimTable, the animation of a Buzz state
		struct BuzzAnimEntry
		{
			uint8_t* track;
			int32_t primaryAnim;
			int32_t secondaryAnim;
			int32_t speed;
			int32_t unk10;
		};

		// GLOBAL: TOY2 0x0053C660
		int32_t g_ledgeClimbTimer;

		// GLOBAL: TOY2 0x0053C838
		int32_t g_fallTimer;

		// GLOBAL: TOY2 0x0053C668
		int32_t g_poleState;

		// GLOBAL: TOY2 0x0053C658
		int32_t g_jumpOffCooldown;

		// GLOBAL: TOY2 0x0053C5E4
		int32_t g_poleRecordOffset;

		// GLOBAL: TOY2 0x0053C5D4
		int32_t g_buzzSlipTimer;

		// GLOBAL: TOY2 0x0053C618
		int32_t g_ziplineState;

		// GLOBAL: TOY2 0x0053C600
		int32_t g_ziplineCooldown;

		// GLOBAL: TOY2 0x0053C610
		int32_t g_ziplineRecordOffset;

		// GLOBAL: TOY2 0x0053C83C
		int32_t g_spinCharge;

		// GLOBAL: TOY2 0x0053C650
		int32_t g_spinTimer;

		// GLOBAL: TOY2 0x0053C64C
		int32_t g_groundSlamTicker;

		// GLOBAL: TOY2 0x0053C828
		int32_t g_buzzActionState;

		// GLOBAL: TOY2 0x0053C620
		int32_t g_fireChargeTimer;

		// GLOBAL: TOY2 0x0053C840
		int32_t g_fireHoldTimer;

		// GLOBAL: TOY2 0x0053C648
		int32_t g_curMoveableObject;

		// GLOBAL: TOY2 0x0053C624
		int32_t g_grabAngle;

		// GLOBAL: TOY2 0x0053C66C
		int32_t g_swingTimer;

		// GLOBAL: TOY2 0x0053C834
		int32_t g_isKnockedBack;

		// GLOBAL: TOY2 0x0053C830
		int32_t g_flashCounter;

		// GLOBAL: TOY2 0x0052B81C
		int32_t g_surfaceQuality;

		// GLOBAL: TOY2 0x005281A4
		int32_t g_surfaceQualityOverride;

		// GLOBAL: TOY2 0x0053C634
		int32_t g_contactEffectFlags;

		// GLOBAL: TOY2 0x0053C5F0
		int32_t g_swingTargetX;

		// GLOBAL: TOY2 0x0053C5F4
		int32_t g_swingTargetY;

		// GLOBAL: TOY2 0x0053C5F8
		int32_t g_swingTargetZ;

		// GLOBAL: TOY2 0x0053C654
		int32_t g_swingYaw;

		// GLOBAL: TOY2 0x0053C604
		int32_t g_unk53C604;

		// GLOBAL: TOY2 0x0053C614
		int32_t g_ziplineProgress;

		// GLOBAL: TOY2 0x0053C5D8
		int32_t g_ziplineLength;

		// GLOBAL: TOY2 0x0053C638
		Vector3IPSX g_ziplineDirection;

		// GLOBAL: TOY2 0x0053C60C
		int32_t g_footprintTimer;

		// GLOBAL: TOY2 0x00830D30
		int32_t g_prevBuzzY;

		// GLOBAL: TOY2 0x0053C810
		int32_t g_savedGravityVel;

		// GLOBAL: TOY2 0x0053C628
		int32_t g_underwaterYLevel;

		// GLOBAL: TOY2 0x0053C5E8
		int32_t g_currentFluidType;

		// GLOBAL: TOY2 0x0053C62C
		int32_t g_hasFallenBelowLevel;

		// GLOBAL: TOY2 0x0053C824
		int32_t g_greenGunCharge;

		// GLOBAL: TOY2 0x0053C608
		int32_t g_isInUpdraft;

		// GLOBAL: TOY2 0x0053C818
		int32_t g_slideState;

		// GLOBAL: TOY2 0x0050A098
		int32_t g_idleAnimState;

		// GLOBAL: TOY2 0x0053C678
		int32_t g_turnTimer;

		// GLOBAL: TOY2 0x0053C5D0
		int32_t g_turnStartYaw;

		// GLOBAL: TOY2 0x0053C814
		int32_t g_slideYaw;

		// GLOBAL: TOY2 0x0053C674
		int32_t g_jumpStartY;

		// GLOBAL: TOY2 0x0053C61C
		int32_t g_isJumpStartValid;

		// GLOBAL: TOY2 0x0053C664
		int32_t g_unk53C664;

		// GLOBAL: TOY2 0x0053C5DC
		int32_t g_pushStopTimer;

		// GLOBAL: TOY2 0x0050A0A0
		Vector3I g_armLaserPos;

		// the event tracks of Buzz's animations, read by StepEventTrack
		// GLOBAL: TOY2 0x004DF040
		uint8_t g_buzzAnimTracks[944] = {
			0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x82, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x81, 0x13, 0x14, 0x15,
			0x16, 0x17, 0xFF, 0x1A, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13,
			0x14, 0x15, 0x16, 0x17, 0xFF, 0x18, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
			0xFF, 0x10, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0xFF, 0x01, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0xFF, 0x01, 0x0C, 0x0D, 0x0E, 0x0F,
			0xFE, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0xFF, 0x01, 0x00, 0x01, 0x02, 0x03,
			0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0xFF, 0x18, 0x00, 0x00,
			0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
			0x18, 0xFF, 0x01, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13,
			0x14, 0x15, 0x16, 0x17, 0xFF, 0x18, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
			0x10, 0x11, 0x12, 0x13, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
			0x10, 0x11, 0x12, 0x13, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x86, 0x0C, 0x0D, 0x0E,
			0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x86, 0xFF, 0x1A, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
			0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0xFF, 0x18, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
			0x08, 0x09, 0x0A, 0x0B, 0xFF, 0x0C, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
			0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
			0x28, 0x29, 0xFF, 0x01, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0xFF, 0x01,
			0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0xFF, 0x08, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
			0xFF, 0x0C, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13,
			0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0xFF, 0x1E, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
			0xFF, 0x0C, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0xFF, 0x0C, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03,
			0x83, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0xFF, 0x0A, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x83,
			0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0xFF, 0x0B, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
			0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
			0x20, 0x21, 0x22, 0x23, 0x24, 0xFE, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
			0x10, 0xFF, 0x01, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0xFF, 0x01, 0x00, 0x00, 0x01, 0x02, 0x03,
			0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D,
			0x0E, 0x0F, 0x10, 0x11, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0xFF, 0x01, 0x00, 0x09, 0x0A, 0x0B, 0x0C,
			0x0D, 0x0E, 0x0F, 0x10, 0x11, 0xFF, 0x01, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
			0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0xFF, 0x1E, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
			0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03,
			0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B,
			0x1C, 0x1D, 0x1E, 0x1F, 0xFF, 0x01, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x84, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E,
			0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,
			0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x85, 0x36, 0x37, 0x38, 0x39, 0xFE, 0x00, 0x00, 0x00,
			0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
			0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
			0xFE, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13,
			0x14, 0x15, 0x16, 0xFF, 0x0B, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
			0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0xFF, 0x18, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
			0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0xFF, 0x0A
		};

		// GLOBAL: TOY2 0x004DF3F0
		BuzzAnimEntry g_buzzAnimTable[33] = {
			{ &g_buzzAnimTracks[0x0], 0, 1, -48, 0 },		{ &g_buzzAnimTracks[0x38], 2, 3, 16384, 1 },	{ &g_buzzAnimTracks[0x4C], 4, 5, 16384, 0 },
			{ &g_buzzAnimTracks[0x54], 4, 5, 16384, 0 },	{ &g_buzzAnimTracks[0x5C], 4, 5, 32768, 0 },	{ &g_buzzAnimTracks[0x64], 6, 6, 32768, 0 },
			{ &g_buzzAnimTracks[0x1C], 24, 25, -48, 0 },	{ &g_buzzAnimTracks[0x90], 8, 8, 16384, 0 },	{ &g_buzzAnimTracks[0x230], 22, 27, 32768, 0 },
			{ &g_buzzAnimTracks[0x140], 10, 10, 32768, 0 }, { &g_buzzAnimTracks[0x1DC], 17, 17, 32768, 0 }, { &g_buzzAnimTracks[0x1F0], 18, 18, 32768, 0 },
			{ &g_buzzAnimTracks[0x1CC], 15, 15, 32768, 0 }, { &g_buzzAnimTracks[0x208], 16, 16, 32768, 0 }, { &g_buzzAnimTracks[0xF8], 19, 19, 32768, 0 },
			{ &g_buzzAnimTracks[0x114], 20, 20, 32768, 0 }, { &g_buzzAnimTracks[0x130], 21, 21, 32768, 0 }, { &g_buzzAnimTracks[0x1BC], 14, 14, 32768, 0 },
			{ &g_buzzAnimTracks[0x244], 23, 23, 32768, 0 }, { &g_buzzAnimTracks[0x180], 11, 11, 32768, 0 }, { &g_buzzAnimTracks[0x74], 7, 7, 32768, 0 },
			{ &g_buzzAnimTracks[0xAC], 9, 9, 32768, 0 },	{ &g_buzzAnimTracks[0x254], 26, 26, 32768, 0 }, { &g_buzzAnimTracks[0x278], 12, 12, 32768, 0 },
			{ &g_buzzAnimTracks[0x284], 12, 12, 32768, 0 }, { &g_buzzAnimTracks[0x290], 13, 13, -100, 0 },	{ &g_buzzAnimTracks[0x2B0], 28, 28, 21845, 0 },
			{ &g_buzzAnimTracks[0x2CC], 31, 31, 16384, 0 }, { &g_buzzAnimTracks[0x2F0], 29, 29, 32768, 0 }, { &g_buzzAnimTracks[0x330], 30, 30, 16384, 0 },
			{ &g_buzzAnimTracks[0x364], 32, 32, 24576, 0 }, { &g_buzzAnimTracks[0x380], 33, 33, 32768, 0 }, { &g_buzzAnimTracks[0x39C], 34, 34, 32768, 0 }
		};

		// FUNCTION: TOY2 0x00414110
		void Respawn()
		{
			if (g_levelFileIndex == 12)
				EvilEmperorZurg::BuzzRespawn();

			g_buzzActor.transform.pos = g_buzzActor.respawnPos;
			g_buzzActor.motionTargetPos = g_buzzActor.respawnPos;
			g_buzzActor.floorYPos = g_buzzActor.respawnPos.y;

			--g_buzzActor.lives;
			g_buzzActor.transform.angles.pitch = 0;
			g_buzzActor.transform.angles.yaw = g_buzzActor.respawnYawAngle;
			g_buzzActor.rollAngle = 0;
			g_buzzActor.facingAngle = g_buzzActor.respawnYawAngle;
			g_buzzActor.velX = 0;
			g_buzzActor.gravityVel = 0;
			g_buzzActor.velForward = 0;
			g_buzzActor.localForwardSpeed = 0;
			g_buzzActor.localStrafeSpeed = 0;
			g_buzzActor.currentAnimTime = 0;
			g_buzzActor.animTrackPos = 0;
			g_buzzActor.surfaceClampY = 0x80000000;
			g_buzzActor.inhibitMovementTimer = 0;
			g_buzzActor.jumpState = 0;
			g_buzzActor.collisionFlags = 0;
			g_buzzActor.supportGraceTimer = 0;
			g_buzzActor.animState = 0;
			g_buzzActor.prevAnimState = 0;
			g_buzzActor.actorFlags = 0x20;
			g_buzzActor.stunTimer = 65376;
			g_buzzActor.health = 14;

			g_surfaceQuality = -1;
			g_surfaceQualityOverride = -1;
			Camera::InitGameplayCamera(&Camera::g_gameplayCameraState, &g_buzzActor);
			Nu3D::Particles::Init();
			RespawnCosmicShield();
			g_curSequencePlayer = 0;
			memset(g_soundSequencePlayers, 0, 160);
			g_vibrationTimerA = 0;
			g_vibrationTimerB = 0;
			g_vibrationStrength = 0;
			g_hudWidgetTimers[0] = 180;
			g_hudWidgetPositions[0] = 1024;
			ResetBuzzState();
		}

		// FUNCTION: TOY2 0x004011D0
		void UpdateAnimationState()
		{
			int32_t idleSoundTimer;
			int32_t animationState;
			int32_t animTableIndex;
			int32_t trackAdvance;
			uint32_t trackFrame;
			uint8_t* eventTrack;
			uint16_t trackFraction;
			int32_t secondaryFrame;
			int32_t primaryFrame;
			int32_t secondaryAnim;
			int32_t primaryAnim;
			int32_t groundHeight;
			Transform probePos;

			do
			{
				for (;;)
				{
					idleSoundTimer = g_idleSoundTimer - Renderer::g_frameDelta;
					g_idleSoundTimer -= Renderer::g_frameDelta;

					if (g_idleSoundTimer <= 0)
					{
						idleSoundTimer = 0;
						g_idleSoundTimer = 0;
					}

					if (! g_buzzActor.supportGraceTimer)
					{
						animationState = g_buzzActor.animState;
						g_idleAnimState = 0;

						switch (g_buzzActor.animState)
						{
							case 0xA:
							case 0xB:
								animationState = 0;
								break;

							case 2:
								if (g_buzzActor.gravityVel <= 0)
									goto LBL_CHECK_FALL_STATE;

								animationState = 3;
								break;

							case 5:
								animationState = 4;
								break;

							default:
								goto LBL_CHECK_FALL_STATE;
						}

						g_buzzActor.animState = animationState;

					LBL_CHECK_FALL_STATE:
						if (g_fallTimer == 80)
						{
							animationState = 12;
							goto LBL_STORE_ANIMATION_STATE;
						}

						goto LBL_APPLY_ACTION_ANIMATIONS;
					}

					animationState = g_buzzActor.animState;

					if (g_buzzActor.animState == 3)
					{
						animationState = 4;
						g_buzzActor.animState = 4;
					}

					if (g_buzzActor.localForwardSpeed < 512 && abs(g_buzzActor.localStrafeSpeed) < 512
						&& ((InputManager::g_directionInputState & (DIR_UP | DIR_RIGHT | DIR_DOWN | DIR_LEFT)) == 0 || g_unk53C664 == 30))
					{
						if (animationState == 4)
						{
							g_idleAnimState = 0;
							goto LBL_APPLY_ACTION_ANIMATIONS;
						}

						animationState = g_idleAnimState;

						if (g_idleAnimState)
							goto LBL_CHECK_IDLE_STATE;

						animationState = 1;
						g_idleAnimState = 1;

						if (((g_buzzActor.actorFlags & 0x100) != 0 && g_currentFluidType >= 2) || g_buzzActor.floorYPos - g_buzzActor.transform.pos.y <= 4096
							|| g_buzzActor.floorYPos == 0x80000000)
						{
						LBL_SELECT_IDLE_VARIATION:
							if ((g_buzzActor.animTrackPos & 0xFFFF0000) == 0xE0000)
							{
								uint8_t roll = *g_randDatBufferPtr & 3;
								uint8_t* next = ++g_randDatBufferPtr;

								if (! roll)
								{
									animationState = (*next & 1) + 28;
									g_idleAnimState = animationState;
									g_randDatBufferPtr = next + 1;

									if (! idleSoundTimer)
									{
										g_idleSoundTimer = 1800;

										if (g_fireChargeTimer <= 0 && ! g_spinCharge && ! g_spinTimer && (Camera::g_scriptedCameraState.inCutscene & 1) == 0)
										{
											g_idleSoundIndex = (g_idleSoundIndex != 207) + 206;
											AudioManager::Preset::PlayOneShotSound(g_idleSoundIndex, (CreatureActor*)&g_buzzActor);
											animationState = g_idleAnimState;
										}
									}

									goto LBL_CANCEL_IDLE_VARIATION;
								}
							}
						}
						else
						{
							probePos.pos.y = g_buzzActor.transform.pos.y;
							probePos.pos.x = g_buzzActor.transform.pos.x + (Numerics::g_sinCosLUT[g_buzzActor.transform.angles.yaw & 0xFFF] >> 2);
							probePos.pos.z = g_buzzActor.transform.pos.z + (Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw + 1024) & 0xFFF] >> 2);

							groundHeight = Nu3D::Collision::GetGroundHeight(&probePos, 0);

							if (groundHeight - g_buzzActor.transform.pos.y > 4096 && groundHeight != 0x80000000)
							{
								animationState = 10;
								goto LBL_STORE_IDLE_STATE;
							}

							probePos.pos.x = g_buzzActor.transform.pos.x + (Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw - 2048) & 0xFFF] >> 2);
							probePos.pos.z = g_buzzActor.transform.pos.z + (Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw - 1024) & 0xFFF] >> 2);

							groundHeight = Nu3D::Collision::GetGroundHeight(&probePos, 0);

							if (groundHeight - g_buzzActor.transform.pos.y > 4096 && groundHeight != 0x80000000)
							{
								animationState = 11;
								goto LBL_STORE_IDLE_STATE;
							}

							animationState = g_idleAnimState;

						LBL_CHECK_IDLE_STATE:
							if (animationState == 1)
							{
								idleSoundTimer = g_idleSoundTimer;
								goto LBL_SELECT_IDLE_VARIATION;
							}

						LBL_CANCEL_IDLE_VARIATION:
							if (animationState >= 28 && (g_fireChargeTimer > 0 || g_spinCharge || g_spinTimer))
							{
								animationState = 1;
							LBL_STORE_IDLE_STATE:
								g_idleAnimState = animationState;
							}
						}

						if ((Camera::g_scriptedCameraState.inCutscene & 1) != 0)
						{
							animationState = 1;
							g_idleAnimState = 1;
						}

						g_buzzActor.animState = animationState;

						if (g_buzzSlipTimer)
						{
							animationState = 18;
						LBL_STORE_ANIMATION_STATE:
							g_buzzActor.animState = animationState;
							goto LBL_APPLY_ACTION_ANIMATIONS;
						}

						goto LBL_APPLY_ACTION_ANIMATIONS;
					}

					animationState = 0;
					g_idleAnimState = 0;
					g_buzzActor.animState = 0;

					if (g_buzzSlipTimer)
					{
						animationState = 18;
						goto LBL_STORE_ANIMATION_STATE;
					}

				LBL_APPLY_ACTION_ANIMATIONS:
					if (g_swingTimer && animationState != 8)
					{
						animationState = 26;
						g_buzzActor.animState = 26;
					}

					if (g_curMoveableObject)
					{
						animationState = 25;
						g_buzzActor.animState = 25;
					}

					if (g_ziplineState == 2)
					{
						animationState = 17;
						g_buzzActor.animState = 17;
					}

					if (g_grappleState == 2 && g_grappleProgress >= 10)
					{
						animationState = 30;
						g_buzzActor.animState = 30;
					}

					if (g_gravityBootsDuration)
					{
						animationState = 31;
						g_buzzActor.animState = 31;
					}

					if (g_isInUpdraft)
					{
						animationState = 19;
						g_buzzActor.animState = 19;
					}

					if (g_slideState && (g_buzzActor.supportGraceTimer || ! animationState))
					{
						animationState = 32;
						g_buzzActor.animState = 32;
					}

					if (g_spinCharge < 0)
					{
						animationState = (g_spinCharge > -120) + 19;
						g_buzzActor.animState = animationState;
					}

					if (g_poleState > 0)
					{
						animationState = 15;
						g_buzzActor.animState = 15;

						if ((g_poleState & 2) != 0)
						{
							animationState = 14;
							g_buzzActor.animState = 14;
						}

						if ((g_poleState & 4) != 0)
						{
							g_buzzActor.animState = 16;
							AudioManager::PlaySoundEffect(35, &g_buzzActor.transform.pos);
							animationState = g_buzzActor.animState;
						}
					}

					if (g_ledgeClimbTimer)
					{
						animationState = 9;
						g_buzzActor.animState = 9;
					}

					if (g_groundSlamTicker > 0)
					{
						animationState = 23;
						g_buzzActor.animState = 23;
					}

					if (g_groundSlamTicker < -14)
					{
						animationState = 24;
						g_buzzActor.animState = 24;
					}

					if (g_fallTimer < 0)
					{
						animationState = 13;
						g_buzzActor.animState = 13;
					}

					if (g_rocketBootsDuration)
					{
						animationState = 10;
						g_buzzActor.animState = 10;
					}

					if (g_buzzActor.stunTimer > 0)
					{
						if (g_buzzActor.stunTimer <= 67)
						{
							g_buzzActor.actorFlags |= 0x20;
						}
						else
						{
							animationState = 5;
							g_buzzActor.animState = 5;
						}
					}

					if (g_levelTransition == 2)
					{
						animationState = 7;
					}
					else
					{
						if (g_levelTransition != 1)
							goto LBL_SELECT_EVENT_TRACK;

						animationState = 27;
					}

					g_buzzActor.animState = animationState;

				LBL_SELECT_EVENT_TRACK:
					animTableIndex = animationState;
					eventTrack = g_buzzAnimTable[animationState].track;

					if (animationState != g_buzzActor.prevAnimState)
					{
						trackFraction = 0;
						g_buzzActor.animTrackPos = 0;
						g_buzzActor.prevAnimState = animTableIndex;
						trackFrame = *eventTrack;
						goto LBL_EVALUATE_ANIMATION;
					}

					trackAdvance = Renderer::g_frameDelta * g_buzzAnimTable[animationState].speed;

					if (trackAdvance < 0)
					{
						trackAdvance = -(
							trackAdvance * (int32_t)sqrt((double)(g_buzzActor.localForwardSpeed * g_buzzActor.localForwardSpeed + g_buzzActor.localStrafeSpeed * g_buzzActor.localStrafeSpeed)));

						if (trackAdvance < 0)
						{
							trackAdvance = 0;
							break;
						}
					}

					if (trackAdvance <= 0xFFFF)
						break;

					for (;;)
					{
						trackAdvance -= 0x10000;
						g_buzzActor.animTrackPos += 0x10000;

						if (Animation::StepEventTrack(eventTrack) == -1)
							break;

						if (trackAdvance <= 0xFFFF)
							goto LBL_ADVANCE_EVENT_TRACK;
					}
				}

			LBL_ADVANCE_EVENT_TRACK:
				g_buzzActor.animTrackPos += trackAdvance;
				trackFrame = Animation::StepEventTrack(eventTrack);
			} while (trackFrame == -1);

			trackFraction = (uint16_t)g_buzzActor.animTrackPos;

		LBL_EVALUATE_ANIMATION:
			secondaryFrame = (trackFrame << 16) + trackFraction;

			g_buzzActor.currentAnimTime = secondaryFrame;

			primaryFrame = secondaryFrame;
			secondaryAnim = g_buzzAnimTable[animTableIndex].secondaryAnim;
			primaryAnim = g_buzzAnimTable[animTableIndex].primaryAnim;

			if (g_spinTimer > 0)
			{
				if (primaryAnim == secondaryAnim)
				{
					g_spinTimer = 0;
				}
				else
				{
					primaryAnim = 9;
					primaryFrame = (48 - g_spinTimer) << 15;
				}
			}

			if (g_fireChargeTimer > 0)
			{
				if (primaryAnim != secondaryAnim || Camera::g_cameraState == 4)
				{
					primaryAnim = 26;
					primaryFrame = ((g_fireChargeTimer & 1) + 2 * g_buzzAnimTracks[0x254 + g_fireChargeTimer / 2]) << 15;
				}
				else
				{
					g_fireChargeTimer = 0;
				}
			}

			g_buzzActor.primaryAnimIdx = primaryAnim;
			g_buzzActor.primaryAnimTime = primaryFrame;
			g_buzzActor.secondaryAnimIdx = secondaryAnim;
			g_buzzActor.secondaryAnimTime = secondaryFrame;

			if (primaryAnim == secondaryAnim)
				g_buzzActor.secondaryAnimTime = primaryFrame;
			else
				Animation::EvaluateClip(*(int16_t**)(CharacterLoader::g_unk547CD4[0] + 4 * secondaryAnim + 8), secondaryFrame, 0, 0);

			Animation::g_unk546D70 = 1;

			Animation::EvaluateClip(*(int16_t**)(CharacterLoader::g_unk547CD4[0] + 4 * primaryAnim + 8), primaryFrame, 0, 1);

			Animation::g_unk546D70 = 0;

			if (Camera::g_cameraState)
			{
				g_armLaserPos.x = 20480;
				g_armLaserPos.y = 5376;
				g_armLaserPos.z = -14336;

				Nu3D::Link::TransformVectorInt3x3(47, &g_armLaserPos);

				g_armLaserPos.x += g_buzzActor.transform.pos.x;
				g_armLaserPos.y = g_armLaserPos.y + g_buzzActor.transform.pos.y - 12288;
				g_armLaserPos.z += g_buzzActor.transform.pos.z;
			}
			else
			{
				g_armLaserPos.x = -133;
				g_armLaserPos.y = -211;
				g_armLaserPos.z = -6;

				Actor::ResolveBoneAttachmentPos(&g_armLaserPos, (CreatureActor*)&g_buzzActor, 15);
			}

			int32_t absVelZ = abs(g_buzzActor.localStrafeSpeed);

			if (((absVelZ > g_buzzActor.localForwardSpeed && absVelZ > 256) || g_buzzActor.localForwardSpeed < -256) && g_buzzActor.supportGraceTimer
				&& (g_buzzActor.actorFlags & 4) == 0 && ! g_fallTimer)
				g_contactEffectFlags |= 4;

			if (! g_buzzActor.localForwardSpeed && ! g_buzzActor.localStrafeSpeed)
				g_contactEffectFlags |= 8;
		}

		// FUNCTION: TOY2 0x004071E0 [MATCHED]
		void HandleDamage(int32_t hitAngle, int32_t hitType)
		{
			if (g_buzzActor.health < 0 || (Camera::g_scriptedCameraState.inCutscene & 1) != 0)
				return;

			if (Camera::g_cameraState)
				Camera::g_cameraState = 5;

			if ((hitType & 1) != 0)
			{
				g_buzzActor.velX = Numerics::g_sinCosLUT[hitAngle & 0xFFF] / 16;
				g_buzzActor.velForward = Numerics::g_sinCosLUT[(hitAngle + 1024) & 0xFFF] / 16;
			}

			if ((hitType & 2) != 0)
			{
				if (g_buzzActor.stunTimer > 0)
				{
					hitType &= ~2;
				}
				else
				{
					g_buzzActor.actorFlags |= 2;

					if (! g_buzzActor.inhibitMovementTimer)
					{
						if (g_levelTransition == 1 || g_levelTransition == 5 || g_ledgeClimbTimer)
						{
							g_buzzActor.stunTimer = -60;
							hitType &= ~2;
						}
					}
					else
					{
						if (g_buzzActor.inhibitMovementTimer >= 0)
						{
							g_buzzActor.stunTimer = -60;
						}
						else if (! g_buzzActor.stunTimer)
						{
							++g_buzzActor.inhibitMovementTimer;
							g_buzzActor.stunTimer = -60;
						}

						hitType &= ~2;
					}
				}
			}

			if ((hitType & 4) != 0)
			{
				if (g_levelTransition != 2)
				{
					if (Camera::g_cameraState)
						Camera::g_cameraState = 5;

					AudioManager::Preset::PlayOneShotSound2(21, (CreatureActor*)&g_buzzActor);

					if (g_vibrationTimerA < 14)
						g_vibrationTimerA = 14;

					g_buzzActor.actorFlags |= 0x14;
					g_levelTransition = 2;
					g_levelTransitionTimer = 46;
					g_buzzActor.stunTimer = -90;
					g_hudWidgetTimers[0] = 180;
				}
			}
			else if ((hitType & 2) != 0)
			{
				--g_buzzActor.health;

				g_isJumpStartValid = 0;
				g_buzzActor.jumpState = 5;
				g_buzzActor.gravityVel = -512;
				g_buzzActor.collisionFlags = 0;
				g_buzzActor.supportGraceTimer = 0;

				ResetBuzzState();
				g_isKnockedBack = 1;
				g_hudWidgetTimers[1] = 180;

				if (g_buzzActor.health < 0)
				{
					if (g_levelTransition != 2)
					{
						if (Camera::g_cameraState)
							Camera::g_cameraState = 5;

						AudioManager::Preset::PlayOneShotSound2(21, (CreatureActor*)&g_buzzActor);

						if (g_vibrationTimerA < 14)
							g_vibrationTimerA = 14;

						g_buzzActor.actorFlags |= 4;

						g_hudWidgetTimers[0] = 180;
						g_levelTransition = 2;
						g_levelTransitionTimer = 120;

						g_buzzActor.stunTimer = -90;
					}
				}
				else
				{
					g_buzzActor.stunTimer = 90;

					if (! AudioManager::IsActorSoundPlaying(&g_buzzActor))
						AudioManager::Preset::PlayOneShotSound2(26, (CreatureActor*)&g_buzzActor);

					if (g_vibrationTimerA < 14)
						g_vibrationTimerA = 14;
				}
			}
		}

		// FUNCTION: TOY2 0x004100F0
		void CheckParticleCollisions()
		{
			int32_t hitType = 0;
			int16_t coinsCollected;
			int16_t hitAngle;
			int32_t collisionFlags = 0;
			Nu3D::Particles::ParticleInstance* hitInstance;
			int32_t remaining = 64;
			int32_t x = g_buzzActor.transform.pos.x;
			int32_t y = g_buzzActor.transform.pos.y - 7360;
			int32_t z = g_buzzActor.transform.pos.z;

			Nu3D::Particles::ParticleInstance* instance = Nu3D::Particles::g_particleInstances;

			do
			{
				if (instance->lifetime > 0 && (instance->renderFlags & 2) != 0)
				{
					int32_t distZ = (z - instance->pos.z) << 8 >> 13;

					if (((x - instance->pos.x) << 8 >> 13) * ((x - instance->pos.x) << 8 >> 13)
							+ ((y - instance->pos.y) << 7 >> 13) * ((y - instance->pos.y) << 7 >> 13) + distZ * distZ
						< (instance->width + 100) * (instance->width + 100))
					{
						int32_t soundId = 0;

						switch (instance->spriteSheet)
						{
							case 0:
							case 1:
							case 0x13:
								goto LBL_SET_CONTACT_HIT;

							case 4:
							case 0x33:
							case 0x34:
								hitType = 2;
								collisionFlags = (int8_t)instance->collisionFlags;
								goto LBL_CLEAR_HIT_SOUND;

							case 5:
								hitType = 2;
								collisionFlags = (int8_t)instance->collisionFlags;
								goto LBL_CLEAR_HIT_SOUND;

							case 7:
								if (! g_buzzActor.supportGraceTimer)
									break;

							LBL_SET_CONTACT_HIT:
								hitType = 1;
								goto LBL_CLEAR_HIT_RESPONSE;

							case 0x10:
								coinsCollected = g_buzzActor.coinsCollected;
								soundId = -1;
								collisionFlags = 5;
								g_hudWidgetTimers[2] = 180;

								if (g_buzzActor.coinsCollected < 99)
									coinsCollected = ++g_buzzActor.coinsCollected;

								if (coinsCollected == 50)
									AudioManager::PlaySoundEffect(79, 0);

								break;

							case 0x15:
								collisionFlags = 4;
								soundId = 0;
								hitType = 1;
								goto LBL_RECORD_HIT_PARTICLE;

							case 0x16:
								if (g_buzzActor.collisionFlags)
									g_surfaceQualityOverride = (instance->unkByte1 >> 1) - 90;

								break;

							case 0x35:
								if (g_buzzActor.supportGraceTimer)
									goto LBL_SET_FLAGGED_CONTACT_HIT;

								break;

							case 0x36:
							LBL_SET_FLAGGED_CONTACT_HIT:
								hitType = 1;
								collisionFlags = (int8_t)instance->collisionFlags;
								goto LBL_CLEAR_HIT_SOUND;

							case 0x37:
								hitType = 2;

							LBL_CLEAR_HIT_RESPONSE:
								collisionFlags = 0;

							LBL_CLEAR_HIT_SOUND:
								soundId = 0;

							LBL_RECORD_HIT_PARTICLE:
								hitInstance = instance;

								break;

							default:
								break;
						}

						if ((g_spinTimer > 20 || g_spinCharge <= -120) && hitType == 2)
						{
							hitAngle =
								Nu3D::Math::CartesianToFixedAngle(g_buzzActor.transform.pos.x - instance->pos.x, g_buzzActor.transform.pos.z - instance->pos.z);

							((uint8_t*)&instance->renderFlags)[0] &= 0xF5;
							int32_t knockbackIdx = (hitAngle + 3072) & 0xFFF;
							instance->velY = -1024;
							instance->yawAngle = 48;
							instance->lifetime = 50;
							instance->velX = Numerics::g_sinCosLUT[(hitAngle + 2048) & 0xFFF] / 16;
							hitType = 0;
							instance->velZ = Numerics::g_sinCosLUT[knockbackIdx] / 16;
							AudioManager::PlaySoundEffect(7, &instance->pos);
						}
						else
						{
							if (collisionFlags > 0)
							{
								instance->collisionFlags = collisionFlags;
								instance->lifetime = 1;
							}

							if (collisionFlags < 0)
								instance->lifetime = 1;

							if (soundId)
								AudioManager::PlaySoundEffect(soundId, &instance->pos);
						}
					}
				}

				++instance;
				--remaining;
			} while (remaining);

			if (hitType)
			{
				hitAngle =
					Nu3D::Math::CartesianToFixedAngle(g_buzzActor.transform.pos.x - hitInstance->pos.x, g_buzzActor.transform.pos.z - hitInstance->pos.z);

				HandleDamage(hitAngle, 3);
			}

			if (g_surfaceQualityOverride != -1)
				g_surfaceQuality = g_surfaceQualityOverride;
		}

		// FUNCTION: TOY2 0x004340D0
		void UpdateJumpAndGravity(Toy2::BuzzActor* buzzActor, int32_t initialJumpVelocity, int32_t forceJump)
		{
			int32_t gravityScale;
			int32_t maxFallSpeed;
			int32_t jumpState;
			int32_t groundSlamTimer;
			int32_t fallenHeight;
			int32_t velocity;

			if ((g_buzzActor.actorFlags & 0x100) != 0)
			{
				gravityScale = 4;

				if (g_currentFluidType == 1)
				{
					maxFallSpeed = 1024;
				}
				else
				{
					maxFallSpeed = 64;

					if (buzzActor->gravityVel >= 0)
						buzzActor->supportGraceTimer = 6;
				}
			}
			else
			{
				gravityScale = 2;
				maxFallSpeed = 2048;
			}

			if ((InputManager::g_directionInputState & DIR_CAM_FLAG2) == 0 || forceJump)
			{
				if (buzzActor->collisionFlags)
					buzzActor->jumpState = 0;

				if (buzzActor->jumpState == 1)
				{
					velocity = buzzActor->gravityVel;

					if (velocity < 0)
					{
						if (velocity < -800 / gravityScale)
							buzzActor->gravityVel = velocity + 384 / (gravityScale * gravityScale);

						buzzActor->gravityVel = buzzActor->gravityVel / 2 - 256 / (gravityScale * gravityScale);
					}

					buzzActor->jumpState = 2;
				}

				if (buzzActor->jumpState == 5)
					buzzActor->jumpState = 6;
			}
			else
			{
				jumpState = buzzActor->jumpState;
				groundSlamTimer = g_fallTimer;

				if ((jumpState == 2 && buzzActor->gravityVel > -1024 && g_spinCharge >= 0 && ! buzzActor->supportGraceTimer && buzzActor->inhibitMovementTimer <= 0
					 && g_fallTimer >= 0)
					|| (! jumpState && g_fallTimer == 80))
				{
					g_fallTimer = 0;
					fallenHeight = g_jumpStartY - buzzActor->transform.pos.y;

					if (fallenHeight > 0 && g_isJumpStartValid)
					{
						velocity = (int32_t)-sqrt((double)(2 * (27264 - fallenHeight) * (256 / (gravityScale * gravityScale))));
						buzzActor->gravityVel = velocity;

						if (velocity < -1868)
							buzzActor->gravityVel = -1868;

						if (buzzActor->gravityVel > -554)
							buzzActor->gravityVel = -554;
					}
					else
					{
						buzzActor->gravityVel = -2304 / gravityScale;
					}

					buzzActor->jumpState = 5;
					buzzActor->animState = 8;
					AudioManager::PlaySoundEffect(16, &g_buzzActor.transform.pos);
					groundSlamTimer = g_fallTimer;
				}

				jumpState = buzzActor->jumpState;

				if (jumpState == 1 || jumpState >= 4)
				{
					if (buzzActor->collisionFlags)
					{
						buzzActor->jumpState = 5;
					}
					else if (jumpState == 6)
					{
						buzzActor->jumpState = 3;
					}
				}
				else if (! buzzActor->supportGraceTimer || g_groundSlamTicker || groundSlamTimer == 80)
				{
					if (jumpState == 2)
						buzzActor->jumpState = 3;
				}
				else
				{
					if (! AudioManager::IsActorSoundPlaying(buzzActor))
						AudioManager::Preset::PlayOneShotSound2(25, (CreatureActor*)buzzActor);

					g_buzzActor.jumpState = 1;
					g_buzzActor.collisionFlags = 0;
					g_buzzActor.supportGraceTimer = 0;
					g_buzzActor.animState = 2;
					g_buzzActor.gravityVel = initialJumpVelocity;
					g_curMoveableObject = 0;
					g_buzzSlipTimer = 0;
					g_isJumpStartValid = 0;
					fallenHeight = buzzActor->transform.pos.y;
					g_isJumpStartValid = 1;
					g_jumpStartY = fallenHeight;
				}
			}

			if (! buzzActor->collisionFlags)
				buzzActor->gravityVel += ((int32_t)Renderer::g_frameDelta << 8) / (gravityScale * gravityScale);

			if (buzzActor->gravityVel > maxFallSpeed)
				buzzActor->gravityVel = maxFallSpeed;
		}

		// FUNCTION: TOY2 0x004343D0
		int32_t UpdateHorizontalMovement(Toy2::BuzzActor* buzzActor, Toy2::Buzz::MovementParams* movementParams, int32_t flag)
		{
			uint16_t yaw = buzzActor->transform.angles.yaw;
			int32_t velX = buzzActor->velX;
			int16_t* cosEntry = &Numerics::g_sinCosLUT[(yaw + 1024) & 0xFFF];
			int32_t sinValue = Numerics::g_sinCosLUT[(yaw - 2048) & 0xFFF] >> 2;
			int32_t cosValue = *cosEntry >> 2;
			int32_t sideways = (cosValue * velX + sinValue * buzzActor->velForward) / 4096;
			int32_t forward = (cosValue * buzzActor->velForward - sinValue * velX) / 4096;
			int32_t maxSpeed;
			int32_t maxAirSpeed;
			int32_t result;

			if ((buzzActor->actorFlags & 0x200) != 0)
			{
				if (buzzActor->collisionFlags)
					buzzActor->actorFlags &= 0xFDFF;

				goto LABEL_23;
			}

			// both speeds slow down to 0
			if (sideways < 0)
			{
				sideways += movementParams->groundAccel;

				if (sideways > 0)
					sideways = 0;
			}
			else if (sideways > 0)
			{
				sideways -= movementParams->groundAccel;

				if (sideways < 0)
					sideways = 0;
			}

			if (forward < 0)
			{
				forward += movementParams->airAccel;

				if (forward > 0)
					forward = 0;
			}
			else if (forward > 0)
			{
				forward -= movementParams->airAccel;

				if (forward < 0)
					forward = 0;
			}

			// the stick speeds it up
			if (flag > 0)
			{
				if (forward < movementParams->maxSpeed)
					forward += movementParams->airAccel + movementParams->turnSpeed;
			}

			if (flag < 0 && forward > -movementParams->maxSpeed)
				forward -= movementParams->airAccel + movementParams->turnSpeed;

		LABEL_23:
			maxSpeed = movementParams->maxSpeed;

			if (sideways > maxSpeed)
				sideways = movementParams->maxSpeed;

			if (sideways < -maxSpeed)
				sideways = -maxSpeed;

			maxAirSpeed = movementParams->maxAirSpeed;

			if (forward > maxAirSpeed)
				forward = movementParams->maxAirSpeed;

			if (forward < -maxAirSpeed)
				forward = -maxAirSpeed;

			buzzActor->localForwardSpeed = forward;
			buzzActor->localStrafeSpeed = sideways;

			sinValue = Numerics::g_sinCosLUT[buzzActor->transform.angles.yaw] >> 2;
			cosValue = *cosEntry >> 2;
			buzzActor->velX = (sinValue * forward + cosValue * sideways) / 4096;
			result = (cosValue * forward - sinValue * sideways) / 4096;
			buzzActor->velForward = result;

			return result;
		}

		// FUNCTION: TOY2 0x004346C0
		int32_t UpdateFacing(Toy2::BuzzActor* buzzActor, Toy2::Buzz::MovementParams* movementParams)
		{
			int32_t flag = 0;
			int32_t turnDiff;
			int32_t turnRate;
			int16_t facingAngle;
			uint16_t yawAngle;
			int32_t angleDiff;
			bool slipping;

			if ((InputManager::g_directionInputState & (DIR_UP | DIR_RIGHT | DIR_DOWN | DIR_LEFT)) != 0)
			{
				if (g_turnTimer != -1)
				{
					if (! g_turnTimer)
					{
						g_turnStartYaw = buzzActor->transform.angles.yaw;
						goto LBL_ADVANCE_TURN_TIMER;
					}

					if (g_turnTimer < 16)
					{
					LBL_ADVANCE_TURN_TIMER:
						g_turnTimer += Renderer::g_frameDelta;

						if (g_turnTimer >= 16)
							g_turnTimer = 16;
					}
				}

				if (! Camera::g_freezeBuzz)
					flag = 1;

				movementParams->maxSpeed = (movementParams->maxSpeed * Camera::CalculateMaxTurnAngle(InputManager::g_directionInputState)) >> 14;
			}
			else
			{
				if (g_turnTimer > 0 && g_turnTimer < 16 && buzzActor->supportGraceTimer)
				{
					angleDiff = (g_turnStartYaw - buzzActor->facingAngle) & 0xFFF;

					if (angleDiff > 2048)
						angleDiff -= 4095;

					if ((Camera::g_scriptedCameraState.inCutscene & 1) == 0)
						buzzActor->facingAngle = (g_turnStartYaw - (angleDiff * g_turnTimer) / 16) & 0xFFF;

					g_turnTimer = -1;
				}

				if (g_buzzActor.localForwardSpeed < 512 && abs(g_buzzActor.localStrafeSpeed) < 512 && buzzActor->supportGraceTimer)
					g_turnTimer = 0;
			}

			facingAngle = buzzActor->facingAngle;
			yawAngle = buzzActor->transform.angles.yaw;
			turnDiff = (yawAngle - facingAngle) & 0xFFF;

			if (turnDiff <= 0x800)
			{
				if (((buzzActor->transform.angles.yaw - facingAngle) & 0xFFFu) > 0x5DC && ! g_slideState)
				{
					buzzActor->transform.angles.yaw = facingAngle;
					g_turnStartYaw = facingAngle;
					slipping = (g_buzzActionState & 0xFF481) == 1;

				LBL_CHECK_SLIP:
					if (slipping)
					{
						g_buzzSlipTimer = 26;
						buzzActor->prevAnimState = -1;
						AudioManager::PlaySoundEffect(18, &buzzActor->transform.pos);
					}

					goto LBL_WRAP_YAW;
				}

				if (turnDiff > movementParams->maxTurnRate)
					turnDiff = movementParams->maxTurnRate;

				buzzActor->transform.angles.yaw = yawAngle - turnDiff * (int32_t)Renderer::g_frameDelta / 8;
			}
			else
			{
				turnRate = 4096 - turnDiff;

				if (4096 - turnDiff > 1500 && ! g_slideState)
				{
					buzzActor->transform.angles.yaw = facingAngle;
					g_turnStartYaw = facingAngle;

					slipping = (g_buzzActionState & 0xFF481) == 1;
					goto LBL_CHECK_SLIP;
				}

				if (turnRate > movementParams->maxTurnRate)
					turnRate = movementParams->maxTurnRate;

				buzzActor->transform.angles.yaw = yawAngle + turnRate * (int32_t)Renderer::g_frameDelta / 8;
			}

		LBL_WRAP_YAW:
			buzzActor->transform.angles.yaw &= 0xFFF;

			if (g_curMoveableObject)
			{
				if (((g_grabAngle - buzzActor->facingAngle + 1024) & 0xFFFu) > 0x800)
				{
					g_curMoveableObject = 0;

					return flag;
				}

				buzzActor->transform.angles.yaw = g_grabAngle;
			}

			return flag;
		}

		// FUNCTION: TOY2 0x004A4960
		void FireDiscLauncher(int16_t pitch)
		{
			int32_t closestDist = 0x7FFFFFFF;
			Toy2::CreatureActor* closestActor;
			Toy2::CreatureActor* targetActor;
			Nu3D::Particles::ParticleInstance* disc;
			uint32_t velY;

			if (g_discLauncherAmmo > 0)
			{
				if (Camera::g_cameraState < 3)
				{
					Toy2::CreatureActor* actor = Actor::g_activeActors[0];

					if (actor)
					{
						Toy2::CreatureActor** nextActor = Actor::g_activeActors;

						do
						{
							if ((uint8_t)actor->creatureRam->defenseMode)
							{
								if (actor->killTimer >= 0 && (actor->actorFlags & (Actor::ACTOR_CUTSCENE_MOVE | Actor::ACTOR_VISIBLE_ACTIVE)) == 3)
								{
									int32_t deltaX = (actor->transform.pos.x - g_buzzActor.transform.pos.x) >> 5;
									int32_t deltaYSq = ((actor->transform.pos.y - g_buzzActor.transform.pos.y) >> 5)
										* ((actor->transform.pos.y - g_buzzActor.transform.pos.y) >> 5);
									int32_t distance = deltaX * deltaX + deltaYSq
										+ ((actor->transform.pos.z - g_buzzActor.transform.pos.z) >> 5)
											* ((actor->transform.pos.z - g_buzzActor.transform.pos.z) >> 5);

									if (closestDist > distance)
									{
										closestDist = distance;
										closestActor = actor;
									}
								}
							}

							actor = *++nextActor;
						} while (*nextActor);

						if (closestDist < 0x1000000)
						{
							targetActor = closestActor;
							goto LABEL_16;
						}
					}
				}
				else if (Camera::g_lockOnActorIdx != -1 && Camera::g_lockOnActorIdx < 1000)
				{
					targetActor = &g_levelActors[Camera::g_lockOnActorIdx];

				LABEL_16:
					disc = Nu3D::Particles::SpawnInstance(
						g_armLaserPos.x, g_armLaserPos.y, g_armLaserPos.z, 0, -2, 0, 4 * g_buzzActor.transform.angles.yaw, 0, 0, 71);

					// the target actor is stored in the velY field
					disc->velY = (int32_t)targetActor;
					disc->pitchAngle = pitch & 0xFFF;

				LABEL_18:
					AudioManager::PlaySoundEffect(84, &g_buzzActor.transform.pos);
					--g_discLauncherAmmo;
					--g_discLauncherTimer;

					return;
				}

				int32_t cosPitch = Numerics::g_sinCosLUT[(pitch + 1024) & 0xFFF];
				int32_t sinPitch = Numerics::g_sinCosLUT[pitch & 0xFFF];

				// signed division by -3
				velY = (((1431655765i64 * sinPitch) >> 32) - sinPitch) >> 1;

				Nu3D::Particles::SpawnInstance(
					g_armLaserPos.x,
					g_armLaserPos.y,
					g_armLaserPos.z,
					((cosPitch * Numerics::g_sinCosLUT[g_buzzActor.transform.angles.yaw & 0xFFF]) >> 14) / 3,
					(velY >> 31) + velY,
					((cosPitch * Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw + 1024) & 0xFFF]) >> 14) / 3,
					0,
					0,
					0,
					72);

				goto LABEL_18;
			}
		}

		// FUNCTION: TOY2 0x004A5370
		uint32_t FireGrapple(int32_t unusedYaw, int32_t unusedPitch)
		{
			int32_t dominantDist;
			Transform direction;

			AudioManager::PlaySoundEffect(81, &g_buzzActor.transform.pos);

			int32_t lockOnIdx = Camera::g_lockOnActorIdx - 1000;
			int32_t targetX = Levels::g_recordData[59]->data[lockOnIdx].x;
			int32_t targetZ = Levels::g_recordData[59]->data[lockOnIdx].z;
			int32_t targetY = Levels::g_recordData[59]->data[lockOnIdx].y;

			g_grappleTargetPos.pos.x = g_buzzActor.transform.pos.x;
			direction.pos.y = 32 * (targetY - 192) - (g_buzzActor.transform.pos.y - 11264);
			g_grappleTargetPos.pos.y = g_buzzActor.transform.pos.y - 11264;
			g_grappleTargetPos.pos.z = g_buzzActor.transform.pos.z;

			direction.pos.x = 32 * targetX - g_buzzActor.transform.pos.x;
			direction.pos.z = 32 * targetZ - g_buzzActor.transform.pos.z;

			g_grappleState = Nu3D::Collision::SweepAndSlide(&g_grappleTargetPos, &direction, 0x8000, 0, 256) != 0 ? 3 : 1;

			g_grappleTargetPos.pos.x += direction.pos.x;
			direction.pos.x = (g_grappleTargetPos.pos.x - g_armLaserPos.x) >> 2;
			g_grappleTargetPos.pos.y += direction.pos.y;
			g_grappleTargetPos.pos.z += direction.pos.z;

			direction.pos.y = (g_grappleTargetPos.pos.y - g_armLaserPos.y) >> 2;
			direction.pos.z = (g_grappleTargetPos.pos.z - g_armLaserPos.z) >> 2;

			Nu3D::Math::NormalizeToFixedPoint(&direction.pos, &direction.pos);

			int32_t dominantVel = direction.pos.x >> 1;

			if (abs(direction.pos.x >> 1) <= abs(direction.pos.y >> 1))
			{
				dominantVel = direction.pos.y >> 1;
				dominantDist = g_grappleTargetPos.pos.y - g_buzzActor.transform.pos.y + 5632;
			}
			else
			{
				dominantDist = g_grappleTargetPos.pos.x - g_buzzActor.transform.pos.x;
			}

			if (abs(dominantVel) <= abs(direction.pos.z >> 1))
			{
				dominantVel = direction.pos.z >> 1;
				dominantDist = g_grappleTargetPos.pos.z - g_buzzActor.transform.pos.z;
			}

			if (! dominantVel)
				dominantVel = 1;

			g_buzzActor.actorFlags |= 4;
			g_grappleProgress = 0;

			uint32_t result = abs(dominantDist / dominantVel);
			InputManager::g_directionInputState &= 0x309;
			g_grappleDistance = result;

			return result;
		}

		// FUNCTION: TOY2 0x00434990
		void TickGunFire(Transform* muzzlePos)
		{
			int32_t chargeTimer;
			int32_t holdTimer;
			int32_t newChargeTimer;
			int16_t yaw;
			Transform* shotPos;
			int32_t pitch;
			int32_t autoAim;
			Transform headOffset;
			Transform origin;

			if ((g_buzzActionState & 0xFBE3C) != 0)
			{
				chargeTimer = 0;
				holdTimer = 0;
				g_fireChargeTimer = 0;
				g_fireHoldTimer = 0;
			}
			else
			{
				chargeTimer = g_fireChargeTimer;

				if (g_fireChargeTimer)
				{
					holdTimer = g_fireHoldTimer;
				}
				else
				{
					holdTimer = 0;
					g_fireHoldTimer = 0;
				}
			}

			int32_t shotKind = 0;
			int32_t shotType = 0;

			if (InputManager::g_directionInputState < 0 && (InputManager::g_prevDirectionInputState & 0x8000) == 0 && (g_buzzActionState & 0xFBEFE) == 0)
			{
				g_fireHoldTimer = 0;
				g_spinCharge = 0;
				g_spinTimer = 0;
				g_buzzActionState |= 0x80u;

				goto LBL_RESET_CHARGE_TIMER;
			}

			if (! chargeTimer)
				return;

			if (chargeTimer < 12)
			{
				if (chargeTimer != -1)
				{
				LBL_ADVANCE_INITIAL_CHARGE:
					g_fireChargeTimer = Renderer::g_frameDelta + chargeTimer;

					if ((int32_t)(Renderer::g_frameDelta + chargeTimer) < 12)
						return;

					shotType = 1;

					goto LBL_APPLY_GREEN_CHARGE;
				}

			LBL_RESET_CHARGE_TIMER:
				chargeTimer = 0;

				goto LBL_ADVANCE_INITIAL_CHARGE;
			}

			newChargeTimer = Renderer::g_frameDelta + chargeTimer;
			g_fireChargeTimer = newChargeTimer;

			if (InputManager::g_directionInputState < 0)
			{
				int32_t newHoldTimer = Renderer::g_frameDelta + holdTimer;
				g_fireHoldTimer = newHoldTimer;

				if (g_discLauncherTimer)
				{
					if (newHoldTimer < 14)
						goto LBL_WRAP_CHARGE_TIMER;

				LBL_QUEUE_REPEAT_SHOT:
					shotKind = 1;
					g_fireHoldTimer = 0;
					shotType = 1;

				LBL_WRAP_CHARGE_TIMER:
					if (newChargeTimer >= 52)
					{
						newChargeTimer -= 40;
						g_fireChargeTimer = newChargeTimer;
					}

					goto LBL_FINISH_CHARGE_TIMER;
				}

				if (g_greenGunCharge)
				{
					if (newHoldTimer < 6)
						goto LBL_WRAP_CHARGE_TIMER;

					goto LBL_QUEUE_REPEAT_SHOT;
				}

				if (newHoldTimer >= 64)
				{
					newHoldTimer = 64;
					g_fireHoldTimer = 64;
				}

				if (InputManager::g_prevDirectionInputState < 0 || (g_buzzActionState & 0xFBE7E) != 0)
				{
					if (newChargeTimer < 52)
						goto LBL_PLAY_CHARGE_SOUND;

					newChargeTimer -= 40;
				}
				else
				{
					if (newChargeTimer <= 52)
					{
						shotKind = 1;
						shotType = 1;

						goto LBL_PLAY_CHARGE_SOUND;
					}

					newChargeTimer = 64 - newChargeTimer;
				}

				g_fireChargeTimer = newChargeTimer;

			LBL_PLAY_CHARGE_SOUND:
				if (newHoldTimer > 12)
				{
					AudioManager::g_pitchArray[3] = 80 * newHoldTimer + 2048;
					AudioManager::PlaySoundEffect(39, &muzzlePos->pos);
					newChargeTimer = g_fireChargeTimer;
				}

				goto LBL_FINISH_CHARGE_TIMER;
			}

			if (holdTimer > 36)
			{
				newChargeTimer = 52;
				g_fireChargeTimer = 52;
			}

			if (holdTimer == 64)
			{
				shotKind = 2;
				shotType = 2;
			}

			g_fireHoldTimer = 0;

			if (g_greenGunCharge)
				g_fireHoldTimer = 6;

			if (g_discLauncherTimer)
				g_fireHoldTimer = 14;

		LBL_FINISH_CHARGE_TIMER:
			if (newChargeTimer >= 64)
				g_fireChargeTimer = 0;

			if (shotKind)
			{
				if (shotKind != 1)
				{
				LBL_FIRE_SHOT:
					g_fireChargeTimer = 12;

					if (Camera::g_cameraState == 4)
					{
						yaw = Camera::g_gameplayCameraState.angles.yaw;
						shotPos = muzzlePos;
						pitch = -Camera::g_gameplayCameraState.angles.pitch;
						autoAim = 0;
					}
					else
					{
						shotPos = muzzlePos;
						pitch = 0;
						autoAim = 1;
						yaw = muzzlePos->angles.yaw;
					}

					origin.pos.x = shotPos->pos.x;
					origin.pos.y = shotPos->pos.y - 11264;
					origin.pos.z = shotPos->pos.z;
					headOffset.pos.x = g_armLaserPos.x - shotPos->pos.x;
					headOffset.pos.z = g_armLaserPos.z - shotPos->pos.z;
					headOffset.pos.y = g_armLaserPos.y - (shotPos->pos.y - 11264);

					if (g_grappleTimer && Camera::g_cameraState >= 3 && Camera::g_isLockedOn && Camera::g_lockOnActorIdx >= 1000)
					{
						FireGrapple(yaw, pitch);
					}
					else if (g_discLauncherTimer)
					{
						FireDiscLauncher(pitch);
					}
					else
					{
						if (shotType == 1)
							AudioManager::PlaySoundEffect(2, &g_buzzActor.transform.pos);
						else
							AudioManager::PlaySoundEffect(6, &g_buzzActor.transform.pos);

						// quirk: the auto aim parameter is a flag here (0 or 1), not an actor
						BeamShot* beamShot = SpawnBeamShot(shotType - 1, yaw, pitch, &origin, &headOffset, 4, (Toy2::CreatureActor*)autoAim);

						if (beamShot)
						{
							memset(&headOffset, 0, 12);

							int16_t followUpYaw = yaw + 4 * *g_randDatBufferPtr + 1536;
							Vector3I* beamOrigin = &beamShot->originPos;
							int16_t followUpPitch = (4 * *g_randDatBufferPtr - 512) & 0xFFF;
							g_randDatBufferPtr += 2;

							SpawnBeamShot(shotType - 1, followUpYaw & 0xFFF, followUpPitch, (Transform*)&beamShot->originPos, &headOffset, 4, 0);
							AudioManager::PlaySoundEffect(7, beamOrigin);
						}
					}

					return;
				}

			LBL_APPLY_GREEN_CHARGE:
				if (g_greenGunCharge)
				{
					shotType = 3;
					g_greenGunCharge -= 10;

					if (g_greenGunCharge < 0)
						g_greenGunCharge = 0;
				}

				goto LBL_FIRE_SHOT;
			}
		}

		// FUNCTION: TOY2 0x00434D20
		int32_t TickGroundSlam(Toy2::BuzzActor* actor)
		{
			int32_t ticker;

			if ((InputManager::g_directionInputState & DIR_CAM_FLAG3) != 0 && (InputManager::g_prevDirectionInputState & 0x2000) == 0
				&& (g_buzzActionState & 0xFFF7F) == 0 && ! g_spinCharge && ! g_spinTimer)
			{
				if (actor->jumpState == 1 || actor->jumpState == 2 || actor->animState == 8)
				{
					g_groundSlamTicker = 1;
					AudioManager::PlaySoundEffect(23, &actor->transform.pos);
				}
			}

			if (! g_groundSlamTicker)
				return 0;

			g_buzzActionState |= 0x40u;

			if (g_groundSlamTicker <= 0)
			{
				ticker = Renderer::g_frameDelta + g_groundSlamTicker;
				g_groundSlamTicker = ticker;

				if (ticker <= 0)
				{
					if (ticker >= -14)
						return 0;

					if (! actor->collisionFlags)
						actor->gravityVel += ((int32_t)Renderer::g_frameDelta << 8) / 4;

					if (actor->gravityVel > 2048)
						actor->gravityVel = 2048;

					return 5;
				}

				g_groundSlamTicker = 0;

				return 0;
			}

			if (actor->collisionFlags)
			{
				g_groundSlamTicker = -40;
				Camera::g_cameraShakeTimer = 40;
				Nu3D::Particles::SpawnFromPreset(actor->transform.pos.x, actor->transform.pos.y - 1024, actor->transform.pos.z, 18, 11);
				Nu3D::Particles::SpawnFromPreset(actor->transform.pos.x, actor->transform.pos.y - 1024, actor->transform.pos.z, 19, 12);
				AudioManager::PlaySoundEffect(15, &g_buzzActor.transform.pos);

				return 0;
			}

			g_groundSlamTicker += Renderer::g_frameDelta;

			if (g_groundSlamTicker <= 14)
				return 7;

			actor->gravityVel = 2048;
			g_groundSlamTicker = 14;

			return 5;
		}

		// FUNCTION: TOY2 0x00434EB0
		void TickSpinHover(Toy2::BuzzActor* buzz)
		{
			int32_t v1 = g_spinTimer;
			int32_t v3;
			int32_t v5;
			int32_t v6;
			int32_t v7;

			if (g_spinTimer > 0)
			{
				v1 = g_spinTimer - Renderer::g_frameDelta;
				g_spinTimer = v1;

				if (v1 < 0)
				{
					v1 = 0;
					g_spinTimer = 0;
				}

				if (g_tickState[2] && v1 > 20)
				{
					int32_t v2 = *g_randDatBufferPtr++ & 1;

					Nu3D::Particles::SpawnFromPreset(buzz->transform.pos.x, buzz->transform.pos.y, buzz->transform.pos.z, v2 + 22, 2)->groundAlignRot =
						(-g_spinTimer & 0xF) << 7;
					v1 = g_spinTimer;
				}
			}

			if ((InputManager::g_directionInputState & 0x2000) == 0 || (InputManager::g_prevDirectionInputState & 0x2000) != 0)
			{
				v3 = g_spinCharge;
			}
			else
			{
				v3 = g_spinCharge;

				if ((g_buzzActionState & 0xFFF7F) == 1 && ! g_spinCharge && ! v1 && ! g_buzzSlipTimer)
				{
					g_spinTimer = 48;

					if (g_fireChargeTimer)
					{
						g_fireChargeTimer = 0;
						g_buzzActionState &= 0xFF7Fu;
					}

					g_spinCharge = 1;
					AudioManager::PlaySoundEffect(17, &buzz->transform.pos);
				}

				v3 = g_spinCharge;
			}

			if ((InputManager::g_directionInputState & 0x2000) != 0 && (g_buzzActionState & 0xFFFFE) == 0 && v3 > 0)
			{
				v5 = Renderer::g_frameDelta + v3;
				g_spinCharge = v5;

				if (v5 <= 60)
				{
					if (v5 <= 12)
						return;
				}
				else
				{
					v5 = 60;
					g_spinCharge = 60;
				}

				AudioManager::g_pitchArray[3] = 80 * v5 + 2048;
				AudioManager::PlaySoundEffect(39, &buzz->transform.pos);

				return;
			}

			if (v3 < 0)
			{
				g_spinCharge = Renderer::g_frameDelta + v3;

				if ((int32_t)(Renderer::g_frameDelta + v3) <= -120)
				{
					AudioManager::PlaySoundEffect(38, &buzz->transform.pos);

					if (g_tickState[2])
					{
						v7 = (*g_randDatBufferPtr++ & 1) + 20;
						Nu3D::Particles::SpawnFromPreset(buzz->transform.pos.x, buzz->transform.pos.y - 12288, buzz->transform.pos.z, v7, 2)->groundAlignRot =
							192 * (-g_spinCharge & 0xF);
					}
				}
				else
				{
					if (v3 <= -120)
						AudioManager::PlaySoundEffect(24, &buzz->transform.pos);

					buzz->actorFlags |= 4;
				}

				if (g_isInUpdraft || g_spinCharge >= 0)
				{
					g_spinCharge = 0;
					buzz->actorFlags &= ~4;
				}
			}
			else if (v3 < 60 || (v6 = g_buzzActionState, (g_buzzActionState & 0xFFF7E) != 0))
			{
				g_spinCharge = 0;
			}
			else
			{
				g_buzzActionState = v6 | 2;
				g_spinCharge = -300;
			}
		}

		// FUNCTION: TOY2 0x00435100
		int32_t HandleSwing(Toy2::BuzzActor* buzz)
		{
			int32_t result = 0;
			int32_t v2;
			int32_t v16;
			Vector3I* data;
			Vector3IPSX dir;
			int32_t v9;
			int32_t v24;
			int32_t v23;
			int32_t records;
			int32_t i;

			dir.y = 0;

			if (! Levels::g_recordData[60])
				return result;

			if ((g_buzzActionState & 0xFFB7E) != 0 || g_isKnockedBack)
			{
				g_swingTimer = 0;
				g_buzzActionState &= ~0x400;

				return result;
			}

			v2 = g_swingTimer;

			if (! g_swingTimer)
			{
				data = Levels::g_recordData[60]->data;
				i = 0;
				records = Levels::g_recordData[60]->recordCount;

				if ((records & 0xFFFE) != 0)
				{
					do
					{
						int32_t heightDiff = buzz->transform.pos.y - data->y;

						if (heightDiff > 0 && heightDiff < 0x4000)
						{
							v24 = (data[1].x - data->x) >> 5;
							dir.x = v24;
							v23 = (data[1].z - data->z) >> 5;
							dir.z = v23;
							Nu3D::Math::NormalizeToFixedPoint(&dir, &dir);

							v9 = (dir.x * ((buzz->transform.pos.x - data->x) >> 5) + dir.z * ((buzz->transform.pos.z - data->z) >> 5)) >> 12;

							if (v9 > 0 && v9 <= (v24 * dir.x + v23 * dir.z) >> 12)
							{
								int32_t offX = ((buzz->transform.pos.x - data->x) >> 5) - ((dir.x * v9) >> 12);
								int32_t offZ = ((buzz->transform.pos.z - data->z) >> 5) - ((dir.z * v9) >> 12);

								if (offX * offX + offZ * offZ < 4096)
								{
									AudioManager::PlaySoundEffect(27, &buzz->transform.pos);
									g_swingTimer = 69;
									buzz->animState = 26;
									buzz->prevAnimState = -1;
									g_swingTargetX = data->x + ((dir.x * v9) >> 7);
									g_swingTargetY = data->y + 0x4000;
									g_swingTargetZ = data->z + ((dir.z * v9) >> 7);
									g_swingYaw = (Nu3D::Math::CartesianToFixedAngle(dir.x, dir.z) + 1024) & 0xFFF;

									if (((g_swingYaw - buzz->transform.angles.yaw + 1024) & 0xFFFu) > 0x800)
										g_swingYaw = (g_swingYaw - 2048) & 0xFFF;

									g_buzzActionState |= 0x400;
								}
							}
						}

						data += 2;
						++i;
					} while (i < (Levels::g_recordData[60]->recordCount >> 1));
				}

				v2 = g_swingTimer;
				result = 0;

				if (! g_swingTimer)
					return result;
			}

			v16 = v2 - Renderer::g_frameDelta;
			g_swingTimer = v16;

			if ((int32_t)Renderer::g_frameDelta + v16 > 15 && v16 <= 15)
			{
				g_isJumpStartValid = 0;
				buzz->gravityVel = -1536;
				buzz->velX = Numerics::g_sinCosLUT[buzz->transform.angles.yaw] >> 1;
				buzz->velForward = Numerics::g_sinCosLUT[(buzz->transform.angles.yaw + 1024) & 0xFFF] >> 1;

				if ((InputManager::g_directionInputState & 0x4000) == 0)
					buzz->jumpState = 2;

				AudioManager::Preset::PlayOneShotSound2(25, (Toy2::CreatureActor*)buzz);
				result = 1;
			}

			if (g_swingTimer >= 0)
			{
				if (g_swingTimer > 15)
				{
					buzz->transform.pos.x -= (int32_t)Renderer::g_frameDelta * (buzz->transform.pos.x - g_swingTargetX) / 16;
					buzz->transform.pos.y -= (int32_t)Renderer::g_frameDelta * (buzz->transform.pos.y - g_swingTargetY) / 16;
					v16 = (int32_t)Renderer::g_frameDelta * (buzz->transform.pos.z - g_swingTargetZ);
					buzz->velX = 0;
					buzz->gravityVel = 0;
					buzz->velForward = 0;
					buzz->transform.pos.z -= v16 / 16;

					int32_t turn = (buzz->transform.angles.yaw - g_swingYaw) & 0xFFF;

					if (turn >= 0x800)
						turn -= 4096;

					buzz->transform.angles.yaw -= (turn * (int32_t)Renderer::g_frameDelta) / 16;
					Camera::g_gameplayCameraState.orbitYaw = (Camera::g_gameplayCameraState.orbitYaw - (turn * (int32_t)Renderer::g_frameDelta) / 16) & 0xFFF;
					buzz->transform.angles.yaw &= 0xFFFu;
					buzz->facingAngle = buzz->transform.angles.yaw;

					return 2;
				}
			}
			else
			{
				if (buzz->animState == 26)
					buzz->animState = 3;

				g_swingTimer = 0;
			}

			return result;
		}

		// FUNCTION: TOY2 0x004354E0
		int32_t HandlePoleClimb(Toy2::BuzzActor* buzz)
		{
			int32_t* data;
			int32_t v2 = 0;
			int32_t v3;
			int32_t v4;
			int32_t v11;
			int32_t v24;
			int32_t* pole;

			if (! Levels::g_recordData[61])
				return 0;

			if (g_isKnockedBack)
				return 0;

			data = (int32_t*)Levels::g_recordData[61]->data;

			if ((g_buzzActionState & 0xFFF6E) != 0)
				return 0;

			if (! g_poleState)
			{
				v3 = 0;
				v4 = Levels::g_recordData[61]->recordCount >> 1;

				if (! v4)
					return 0;

				for (pole = data;; pole += 6)
				{
					if (pole[3] != 3)
					{
						int32_t dz = (buzz->transform.pos.z - pole[2]) >> 8;
						int32_t dx = (buzz->transform.pos.x - pole[0]) >> 8;

						if (dx * dx + dz * dz < 512)
						{
							int32_t dy = pole[1] - buzz->transform.pos.y;

							if (dy >= -7680 && dy <= pole[4] - 13824)
								break;
						}
					}

					if (++v3 >= v4)
						return 0;
				}

				g_poleState = 8;
				g_jumpOffCooldown = 10;
				g_poleRecordOffset = 6 * v3;
				buzz->transform.pos.x -= (buzz->transform.pos.x - data[g_poleRecordOffset]) >> 2;
				buzz->transform.pos.z -= (buzz->transform.pos.z - data[g_poleRecordOffset + 2]) >> 2;
				buzz->gravityVel = 0;
				v11 = g_poleRecordOffset;
				v2 = 0;
			}
			else if (g_poleState <= 0)
			{
				v11 = g_poleRecordOffset;

				int32_t dz = (buzz->transform.pos.z - data[g_poleRecordOffset + 2]) >> 5;
				int32_t dx = (buzz->transform.pos.x - data[g_poleRecordOffset]) >> 5;

				if (dx * dx + dz * dz > 33792)
				{
					g_poleState = 0;
					g_poleRecordOffset = 0;

					return 0;
				}
			}
			else
			{
				v11 = g_poleRecordOffset;

				int32_t dy = data[g_poleRecordOffset + 1] - buzz->transform.pos.y;

				if (dy < -7680)
				{
					g_poleState = -1;
					buzz->jumpState = 5;
					buzz->animState = 3;
					g_isJumpStartValid = 0;

					return 1;
				}

				if (dy >= data[g_poleRecordOffset + 4] - 13824)
				{
					buzz->gravityVel = 0;
					v2 = 2;
					buzz->transform.pos.y = (data[g_poleRecordOffset + 1] - data[g_poleRecordOffset + 4]) + 13824;
					v11 = g_poleRecordOffset;
				}
			}

			if (g_poleState <= 0)
				return 0;

			buzz->transform.pos.x -= (buzz->transform.pos.x - data[v11]) >> 2;
			buzz->velX = 0;
			buzz->velForward = 0;
			buzz->transform.pos.z -= (buzz->transform.pos.z - data[g_poleRecordOffset + 2]) >> 2;

			if (data[g_poleRecordOffset + 3] == 2)
			{
				g_poleState = 1;

				if (buzz->supportGraceTimer)
				{
					g_poleState = -1;

					return 1;
				}

				buzz->gravityVel = (((int32_t)Renderer::g_frameDelta << 6) / 4) + buzz->gravityVel;

				if (buzz->gravityVel > 2048)
					buzz->gravityVel = 2048;

				g_poleState |= 4;
			}
			else if (g_poleState != 8 || (InputManager::g_directionInputState & 0x40) == 0)
			{
				g_poleState = 1;

				if ((InputManager::g_directionInputState & 0x10) != 0)
				{
					buzz->collisionFlags = 0;
					buzz->supportGraceTimer = 0;

					if (v2 != 2)
					{
						buzz->gravityVel = -256;
						g_poleState |= 2u;
					}
				}
				else if ((InputManager::g_directionInputState & 0x40) != 0)
				{
					if (buzz->supportGraceTimer)
					{
						g_poleState = -1;

						return 1;
					}

					buzz->gravityVel = (((int32_t)Renderer::g_frameDelta << 7) / 4) + buzz->gravityVel;

					if (buzz->gravityVel > 1024)
						buzz->gravityVel = 1024;

					buzz->transform.angles.yaw += (int32_t)Renderer::g_frameDelta * buzz->gravityVel / 16;
					g_poleState |= 4;
				}
				else
				{
					if (buzz->gravityVel > 0)
						buzz->gravityVel = buzz->gravityVel - (((int32_t)Renderer::g_frameDelta << 8) / 4);

					if (buzz->gravityVel < 0)
						buzz->gravityVel = 0;
				}
			}

			if ((InputManager::g_directionInputState & DIR_LEFT) != 0)
				buzz->transform.angles.yaw += -64 * (int32_t)Renderer::g_frameDelta / 2;

			if ((InputManager::g_directionInputState & DIR_RIGHT) != 0)
				buzz->transform.angles.yaw += ((int32_t)Renderer::g_frameDelta << 6) / 2;

			buzz->transform.angles.yaw &= 0xFFFu;
			buzz->facingAngle = buzz->transform.angles.yaw;

			if (v2 != 2 || (v24 = 1, data[g_poleRecordOffset + 3] != 1))
				v24 = 0;

			if ((InputManager::g_directionInputState & 0x4000) == 0 || (InputManager::g_prevDirectionInputState & 0x4000) != 0)
			{
				if (! v24)
					return 2;
			}
			else if (! v24)
			{
				if (g_jumpOffCooldown)
					return 2;

				buzz->gravityVel = -1024;

				if ((InputManager::g_directionInputState & (DIR_UP | DIR_RIGHT | DIR_DOWN | DIR_LEFT)) != 0)
				{
					Camera::CalculateMaxTurnAngle((uint16_t)InputManager::g_directionInputState);
					buzz->transform.angles.yaw = buzz->facingAngle;
				}

				buzz->velX = Numerics::g_sinCosLUT[buzz->transform.angles.yaw & 0xFFF] >> 1;
				buzz->velForward = Numerics::g_sinCosLUT[(buzz->transform.angles.yaw + 1024) & 0xFFF] >> 1;
				buzz->jumpState = 1;
				g_isJumpStartValid = 0;
				AudioManager::Preset::PlayOneShotSound2(25, (Toy2::CreatureActor*)buzz);

				g_poleState = -1;
				buzz->collisionFlags = 0;
				buzz->supportGraceTimer = 0;
				buzz->animState = 2;
				buzz->facingAngle = buzz->transform.angles.yaw;

				return 1;
			}

			buzz->actorFlags |= 0x200;
			buzz->gravityVel = -1536;
			buzz->velX = 0;
			buzz->velForward = 0;
			buzz->jumpState = 2;
			AudioManager::Preset::PlayOneShotSound2(25, (Toy2::CreatureActor*)buzz);
			g_isJumpStartValid = 0;

			g_poleState = -1;
			buzz->collisionFlags = 0;
			buzz->supportGraceTimer = 0;
			buzz->animState = 2;
			buzz->facingAngle = buzz->transform.angles.yaw;

			return 1;
		}

		// FUNCTION: TOY2 0x004359D0
		int32_t HandleZipline(Toy2::BuzzActor* actor)
		{
			Vector3I* data;
			int32_t v1;
			int32_t i;
			int32_t v4;
			int32_t v6;
			int32_t v9;
			int32_t v10;
			int32_t v11;
			int32_t v12;
			int32_t v13;
			int32_t v14;
			int32_t v21;
			int32_t v26;
			int32_t v29;
			int32_t v31;
			int32_t v32;
			int32_t v34;
			Vector3I* segment;

			if (! Levels::g_recordData[62] || g_isKnockedBack)
				return 0;

			v1 = g_ziplineCooldown;
			data = Levels::g_recordData[62]->data;

			if (g_ziplineCooldown > 0)
			{
				v1 = g_ziplineCooldown - Renderer::g_frameDelta;
				g_ziplineCooldown = v1;

				if (v1 < 0)
				{
					v1 = 0;
					g_ziplineCooldown = 0;
				}
			}

			if ((g_buzzActionState & 0xFFF7F) == 0 && ! v1)
			{
				i = 0;

				if ((Levels::g_recordData[62]->recordCount & 0xFFFE) != 0)
				{
					do
					{
						v4 = data[1].x - data->x;

						if (v4 < 0)
						{
							if ((uint32_t)(actor->transform.pos.x - data[1].x + 2048) > (uint32_t)(4096 - v4))
								goto next;
						}
						else
						{
							if ((uint32_t)(actor->transform.pos.x - data->x + 2048) > (uint32_t)(v4 + 4096))
								goto next;
						}

						v6 = data[1].z - data->z;

						if (v6 < 0)
						{
							if ((uint32_t)(actor->transform.pos.z - data[1].z + 2048) > (uint32_t)(4096 - v6))
								goto next;
						}
						else
						{
							if ((uint32_t)(actor->transform.pos.z - data->z + 2048) > (uint32_t)(v6 + 4096))
								goto next;
						}

						v9 = data[1].y - data->y;

						if (v9 < 0)
						{
							if ((uint32_t)(actor->transform.pos.y - data[1].y + 4096) > (uint32_t)(19968 - v9))
								goto next;
						}
						else
						{
							if ((uint32_t)(actor->transform.pos.y - data->y + 4096) > (uint32_t)(v9 + 19968))
								goto next;
						}

						v26 = v4 >> 5;
						v31 = (actor->transform.pos.z - data->z) >> 5;
						v10 = (actor->transform.pos.x - data->x) >> 5;
						v11 = v9 >> 5;
						v12 = v6 >> 5;

						if (abs(v10) >= abs(v31))
						{
							v13 = v4 >> 5;
						}
						else
						{
							v10 = v31;
							v13 = v12;
						}

						v32 = v26 * v10 / v13;
						v29 = v11 * v10 / v13;
						v14 = v12 * v10 / v13;
						v34 = v14;
						v21 = v14 + ((data->z - actor->transform.pos.z) >> 5);

						if (v21 * v21 + (v32 + ((data->x - actor->transform.pos.x) >> 5)) * (v32 + ((data->x - actor->transform.pos.x) >> 5)) < 0x2000)
						{
							int32_t v16 = data->y + 32 * (v29 + 496) - actor->transform.pos.y;

							if (v16 > -4096 && v16 < 15872)
							{
								g_ziplineState = 1;
								g_ziplineRecordOffset = 2 * i;
								g_unk53C604 = data->y + 32 * v29;
								g_ziplineDirection.x = v4 >> 5;
								g_ziplineDirection.y = v11;
								g_ziplineDirection.z = v12;
								Nu3D::Math::NormalizeToFixedPoint(&g_ziplineDirection, &g_ziplineDirection);
								g_ziplineLength = (int32_t)sqrt((double)(v26 * v26 + v12 * v12 + v11 * v11));
								g_ziplineProgress = (int32_t)sqrt((double)(v32 * v32 + v29 * v29 + v34 * v34));

								if (g_ziplineLength - g_ziplineProgress >= 200)
									break;

								g_ziplineState = 0;
							}
						}

					next:
						data += 2;
						++i;
					} while (i < (Levels::g_recordData[62]->recordCount >> 1));
				}
			}

			if (g_ziplineState != 1)
			{
				if (g_ziplineState != 2)
					return 0;
			}
			else
			{
				if (g_unk53C604 - actor->transform.pos.y + 15872 >= 0)
				{
					actor->velX = 0;
					actor->velForward = 0;

					if (g_ziplineState != 2)
						return 0;
				}
				else
				{
					g_ziplineState = 2;
					g_unk53C604 = 0;
					g_jumpOffCooldown = 10;
				}
			}

			AudioManager::PlaySoundEffect(35, &actor->transform.pos);
			segment = &Levels::g_recordData[62]->data[g_ziplineRecordOffset];
			g_unk53C604 += Renderer::g_frameDelta;

			if (g_unk53C604 > 48)
				g_unk53C604 = 48;

			actor->transform.pos.x = segment->x + ((g_ziplineDirection.x * g_ziplineProgress) >> 7);
			actor->transform.pos.y = ((g_ziplineDirection.y * g_ziplineProgress) >> 7) + segment->y + 15872;
			v1 = g_ziplineDirection.z * g_ziplineProgress;
			v21 = segment->z;
			actor->velX = 0;
			actor->gravityVel = 0;
			actor->transform.pos.z = v21 + (v1 >> 7);
			actor->velForward = 0;

			v21 = (actor->transform.angles.yaw - Nu3D::Math::CartesianToFixedAngle(g_ziplineDirection.x, g_ziplineDirection.z)) & 0xFFF;

			if (v21 >= 2048)
				v21 -= 4096;

			actor->transform.angles.yaw = (actor->transform.angles.yaw - (int32_t)Renderer::g_frameDelta * (v21 >> 3) / 2) & 0xFFF;
			actor->facingAngle = actor->transform.angles.yaw;

			g_ziplineProgress += Renderer::g_frameDelta * g_unk53C604;

			if (g_ziplineProgress < g_ziplineLength
				&& ((InputManager::g_directionInputState & 0x4000) == 0 || (InputManager::g_prevDirectionInputState & 0x4000) != 0 || g_jumpOffCooldown))
			{
				return 2;
			}

			g_ziplineState = 0;
			g_ziplineCooldown = 30;
			actor->velX = g_unk53C604 * (Numerics::g_sinCosLUT[actor->transform.angles.yaw & 0xFFF] >> 5);
			actor->velForward = g_unk53C604 * (Numerics::g_sinCosLUT[(actor->transform.angles.yaw + 1024) & 0xFFF] >> 5);
			actor->gravityVel = -1472;
			actor->jumpState = 1;
			g_isJumpStartValid = 0;
			actor->collisionFlags = 0;
			actor->supportGraceTimer = 0;
			actor->animState = 3;

			if ((InputManager::g_directionInputState & 0x4000) != 0)
				AudioManager::Preset::PlayOneShotSound2(25, (Toy2::CreatureActor*)actor);

			return 1;
		}

		// FUNCTION: TOY2 0x004863A0
		int32_t UpdateFloorHeight(Toy2::BuzzActor* buzzActor)
		{
			int32_t triangleCount = Collision::g_candidateTriangleCount;
			Transform transform;

			Nu3D::Collision::GatherTrianglesAtXZ(&buzzActor->transform);

			transform.pos.x = buzzActor->transform.pos.x;
			transform.pos.z = buzzActor->transform.pos.z;
			transform.angles = buzzActor->transform.angles;
			transform.pos.y = buzzActor->transform.pos.y - 1024;

			Nu3D::Collision::ResolveGroundCeiling(&transform, 0x10000);

			int32_t floorY = transform.pos.y;

			Collision::g_floorPlatformIdx = -1;

			if (Collision::g_collisionMeshInstances[Collision::g_groundContactMeshIdx].typeFlags == 8)
			{
				int32_t platformIdx = Collision::g_collisionMeshInstances[Collision::g_groundContactMeshIdx].platformIdx;
				int16_t flags;
				int32_t buzzY;

				Collision::g_floorPlatformIdx = platformIdx;
				flags = Platform::g_platformDescriptors[platformIdx].flags;

				if ((flags & 8) == 8)
				{
					buzzY = Toy2::g_buzzActor.transform.pos.y;

					if (buzzY > transform.pos.y + 512 && buzzY < transform.pos.y + 24576)
					{
						buzzY = transform.pos.y - 448;
						Toy2::g_buzzActor.transform.pos.y = transform.pos.y - 448;

						if (Collision::g_floorSlope.y >= (int16_t)0xE000)
						{
							Toy2::g_buzzActor.velX = 3 * Toy2::g_buzzActor.velX / 4;
							Toy2::g_buzzActor.velForward = 3 * Toy2::g_buzzActor.velForward / 4;
						}
					}
				}
				else
					buzzY = Toy2::g_buzzActor.transform.pos.y;

				if (transform.pos.y - buzzY < 512 && transform.pos.y - buzzY > -1024 && Collision::g_floorSlope.y < (int16_t)0xE000)
				{
					Platform::g_platformDescriptors[platformIdx].flags = flags | 0x12;
					Collision::g_buzzCollisionStates[0].platformIdx = (int16_t)platformIdx;

					if (Toy2::g_buzzActor.jumpState == 0)
					{
						Toy2::g_buzzActor.collisionFlags |= 1;
						Toy2::g_buzzActor.gravityVel += 32;
					}
				}
			}

			Collision::g_floorSlopePrev.z = Collision::g_floorSlope.z;
			Collision::g_floorSlopePrev.x = Collision::g_floorSlope.x;
			Collision::g_floorSlopePrev.y = Collision::g_floorSlope.y;
			Collision::g_candidateTriangleCount = triangleCount;

			return floorY;
		}

		// FUNCTION: TOY2 0x00484380
		void ResolveCollisions(Toy2::BuzzActor* buzzActor, Vector3I* velocity, uint8_t* flags, int32_t index, int32_t halfStep)
		{
			int32_t savedIndex;
			int32_t speed;
			int16_t x;
			int16_t y;
			int16_t z;
			int16_t surfaceY;
			Vector3I16 velocity16;
			Vector3I16 angles16;
			int16_t* surfaceData;
			int32_t contactSurfaceIndex;
			int32_t platformIdx;
			int32_t divisor;
			int32_t radius;
			int32_t posX;
			int32_t posY;
			int32_t posZ;
			int32_t doubleRadius;
			int32_t meshCount;
			int32_t listCount;
			int32_t platformMeshCount;
			int32_t cellX;
			int32_t cellY;
			int32_t cellZ;
			int32_t listIdx;
			int32_t i;
			int32_t j;
			int32_t mask;
			int32_t nodeMargin;
			int32_t platformRadius;
			int32_t platformX;
			int32_t platformY;
			int32_t platformZ;
			int32_t localX;
			int32_t localY;
			int32_t localZ;
			int32_t rotatedX;
			int32_t rotatedY;
			int32_t rotatedZ;
			int32_t minCellX;
			int32_t minCellZ;
			int32_t maxCellX;
			int32_t maxCellZ;
			int32_t blockStart;
			int32_t blockEnd;
			int32_t count;
			int32_t steps;
			int32_t substepResult;
			int32_t platformResult;
			int32_t stuck;
			int16_t meshId;
			int16_t* meshList;
			int16_t* platformList;
			uint8_t* edgeNode;
			int32_t* edgeBlock;
			int32_t* edgePoint;
			Platform::PlatformDescriptor* platform;
			Collision::CollisionMeshInstance* mesh;
			Collision::CollisionTreeNode* node;
			Collision::CollisionTriangle* triangle;
			Collision::ResolvedVelocity resolvedVelocity;
			Transform vectorAngles;
			int16_t stepCount;
			Matrix3I16* rotation = &Collision::g_mathScratch.matrixA;

			savedIndex = index;
			buzzActor->transform.pos.y += -192 - Collision::g_buzzCollisionStates[index].floorOffset;

			Collision::g_buzzCollisionStates[index].platformIdx = -1;
			Collision::g_buzzCollisionStates[index].pushbackVel.x = 0;
			Collision::g_buzzCollisionStates[index].pushbackVel.y = 0;
			Collision::g_buzzCollisionStates[index].pushbackVel.z = 0;

			Collision::g_wallSegmentPointCount = 0;
			Collision::g_candidateTriangleCount = 0;
			Collision::g_unk72D2A8 = 0;
			Collision::g_unk7291D8 = 0;

			x = (int16_t)velocity->x;

			if (Collision::g_buzzCollisionStates[index].wasGroundedLastFrame == 1)
			{
				y = (int16_t)velocity->y;
			}
			else
			{
				x += Collision::g_buzzCollisionStates[index].pushbackVel.x;
				y = (int16_t)velocity->y + Collision::g_buzzCollisionStates[index].pushbackVel.y;
			}

			velocity16.x = x;
			z = (int16_t)velocity->z;
			velocity16.y = y;
			velocity16.z = z;

			if (halfStep)
			{
				x /= 2;
				velocity16.x = x;

				y /= 2;
				velocity16.y = y;

				z /= 2;
				velocity16.z = z;
			}

			Collision::g_nearbyPlatformCount = 0;
			Collision::g_buzzCollisionStates[index].unkWord20 = 0;

			speed = (int32_t)sqrt((double)(x * x + y * y + z * z));

			// sliding down the surface Buzz is standing on
			if (flags[1] != 1)
				goto LABEL_28;

			contactSurfaceIndex = Collision::g_buzzCollisionStates[index].contactSurfaceIndex;

			if (Collision::g_collisionMeshInstances[contactSurfaceIndex & 0x7FF].typeFlags != 8
				|| (platformIdx = Collision::g_collisionMeshInstances[contactSurfaceIndex & 0x7FF].platformIdx,
					(Platform::g_platformDescriptors[platformIdx].flags & 8) == 0))
			{
				surfaceData = (int16_t*)Collision::g_buzzCollisionStates[index].contactSurfaceData;

				if ((contactSurfaceIndex & 0x4000) != 0)
				{
					surfaceY = surfaceData[20];

					if (surfaceY <= -12000)
						goto LABEL_28;

					if (surfaceY < -4096)
					{
						velocity->x += -4096 * surfaceData[19] / ((speed + 3200) * surfaceY / 32);
						velocity->z += -4096 * surfaceData[21] / ((speed + 3200) * surfaceData[20] / 32);

						goto LABEL_28;
					}

					divisor = ((speed + 3200) << 12) / 32;
					velocity->x += (surfaceData[19] << 12) / divisor;
					velocity->z += (surfaceData[21] << 12) / divisor;
				}
				else
				{
					surfaceY = surfaceData[17];

					if (surfaceY <= -12000)
						goto LABEL_28;

					if (surfaceY < -4096)
					{
						velocity->x += -4096 * surfaceData[16] / ((speed + 3200) * surfaceY / 32);
						velocity->z += -4096 * surfaceData[18] / ((speed + 3200) * surfaceData[17] / 32);

						goto LABEL_28;
					}

					divisor = ((speed + 3200) << 12) / 32;
					velocity->x += (surfaceData[16] << 12) / divisor;
					velocity->z += (surfaceData[18] << 12) / divisor;
				}

				goto LABEL_28;
			}

			// the surface belongs to a rotated platform, the normal is rotated
			platform = &Platform::g_platformDescriptors[platformIdx];

			angles16.x = platform->rotAngle.x >> 2;
			angles16.y = platform->rotAngle.y >> 2;
			angles16.z = platform->rotAngle.z >> 2;

			Nu3D::Math::EulerToRotationMatrix(&angles16, rotation);

			surfaceData = (int16_t*)Collision::g_buzzCollisionStates[index].contactSurfaceData;

			if ((Collision::g_buzzCollisionStates[index].contactSurfaceIndex & 0x4000) != 0)
			{
				rotatedX = (surfaceData[20] * rotation->m[0][1] + rotation->m[0][0] * surfaceData[19] + rotation->m[0][2] * surfaceData[21]) / 4096;
				rotatedY = (surfaceData[20] * rotation->m[1][1] + rotation->m[1][0] * surfaceData[19] + rotation->m[1][2] * surfaceData[21]) / 4096;
				rotatedZ = (surfaceData[20] * rotation->m[2][1] + rotation->m[2][0] * surfaceData[19] + rotation->m[2][2] * surfaceData[21]) / 4096;
			}
			else
			{
				rotatedX = (rotation->m[0][0] * surfaceData[16] + rotation->m[0][2] * surfaceData[18] + rotation->m[0][1] * surfaceData[17]) / 4096;
				rotatedY = (rotation->m[1][0] * surfaceData[16] + rotation->m[1][2] * surfaceData[18] + rotation->m[1][1] * surfaceData[17]) / 4096;
				rotatedZ = (rotation->m[2][0] * surfaceData[16] + rotation->m[2][2] * surfaceData[18] + rotation->m[2][1] * surfaceData[17]) / 4096;
			}

			if (rotatedY > -12000)
			{
				divisor = speed + 3200;

				if (rotatedY >= -4096)
				{
					divisor = (divisor << 12) / 128;
					velocity->x += (rotatedX << 12) / divisor;
					velocity->z += (rotatedZ << 12) / divisor;
				}
				else
				{
					divisor = rotatedY * divisor / 128;
					velocity->x += -4096 * rotatedX / divisor;
					velocity->z += -4096 * rotatedZ / divisor;
				}
			}

		LABEL_28:
			radius = speed + 8000 * Collision::g_buzzCollisionStates[index].floorOffset / 4096 + 6272;

			if (! index)
				Platform::UpdateBuzzPlatformMotion(0, halfStep);

			meshCount = 0;
			doubleRadius = 2 * radius;
			posX = radius + buzzActor->transform.pos.x;
			nodeMargin = (radius + 15) / 16;
			posZ = radius + buzzActor->transform.pos.z;
			posY = radius + buzzActor->transform.pos.y;

			meshList = Collision::g_mathScratch.meshList;

			// the meshes of the grid cells that overlap the area
			for (i = 0; i < Collision::g_unk729120; i++)
			{
				Collision::CollisionGridCell* cell = &Collision::g_collisionGrid[i];

				if ((uint32_t)(posX - cell->minX) < (uint32_t)(cell->extX + doubleRadius)
					&& (uint32_t)(posZ - cell->minZ) < (uint32_t)(doubleRadius + cell->extZ))
				{
					for (j = 0; j < cell->count; j++)
						meshList[meshCount + j] = Collision::g_collisionMeshList[cell->start + j];

					meshCount += cell->count;
				}
			}

			listCount = 0;

			if (meshCount > 0)
			{
				listCount = meshCount;

				for (i = 0; i < meshCount; i++)
				{
					meshId = meshList[i];
					mesh = &Collision::g_collisionMeshInstances[meshId];

					if ((uint32_t)(posX - mesh->boundsMin.x) < (uint32_t)(doubleRadius + mesh->boundsExt.x)
						&& (uint32_t)(posY - mesh->boundsMin.y) < (uint32_t)(doubleRadius + mesh->boundsExt.y)
						&& (uint32_t)(posZ - mesh->boundsMin.z) < (uint32_t)(doubleRadius + mesh->boundsExt.z))
					{
						if (mesh->typeFlags)
						{
							if ((mesh->flags & 0x100) == 0)
							{
								cellY = (posY - mesh->origin.y) / 32;
								node = (Collision::CollisionTreeNode*)mesh->collisionTree;

								cellX = (posX - mesh->origin.x) / 32;
								cellZ = (posZ - mesh->origin.z) / 32;

								while (node->flag >= 0)
								{
									count = node->count;
									triangle = (Collision::CollisionTriangle*)(node + 1);

									if ((uint32_t)(cellX - node->minX) >= (uint32_t)(nodeMargin + node->extX)
										|| (uint32_t)(cellZ - node->minZ) >= (uint32_t)(nodeMargin + node->extZ))
									{
										node = (Collision::CollisionTreeNode*)(triangle + count);
									}
									else
									{
										for (j = 0; j < count; j++)
										{
											if ((uint32_t)(cellX - triangle->minX) < (uint32_t)(nodeMargin + triangle->extX)
												&& (uint32_t)(cellZ - (triangle->minZByte << 6) - triangle->v0z)
													< (uint32_t)(nodeMargin + (triangle->extZByte << 6))
												&& (uint32_t)(cellY - (triangle->minYByte << 6) - triangle->v0y)
													< (uint32_t)(nodeMargin + (triangle->extYByte << 6)))
											{
												if (Collision::g_candidateTriangleCount < 240)
												{
													Collision::g_candidateTris[Collision::g_candidateTriangleCount] = triangle;
													Collision::g_candidateMeshIdx[Collision::g_candidateTriangleCount + 1] = meshId;
													Collision::g_candidateTriangleCount++;
												}
											}

											triangle++;
										}

										node = (Collision::CollisionTreeNode*)triangle;
									}
								}
							}
						}
					}
				}
			}

			// the platforms, only for Buzz himself
			if (! index)
			{
				platformRadius = radius + 1024;
				platformMeshCount = Collision::g_unk7284A2;
				platformList = Collision::g_mathScratch.meshList + listCount;

				for (j = 0; j < platformMeshCount; j++)
					platformList[j] = Collision::g_collisionMeshList[Collision::g_unk7284A0 + j];

				for (i = 0; i < platformMeshCount; i++)
				{
					meshId = platformList[i];
					mesh = &Collision::g_collisionMeshInstances[meshId];
					platform = &Platform::g_platformDescriptors[mesh->platformIdx];

					platformIdx = mesh->platformIdx;

					radius = platformRadius + abs(platform->linVel.x) + abs(platform->linVel.y) + abs(platform->linVel.z);

					doubleRadius = 2 * radius;
					nodeMargin = (radius + 15) / 16;

					if ((platform->flags & 8) != 0)
					{
						angles16.x = platform->rotAngle.x >> 2;
						angles16.y = platform->rotAngle.y >> 2;
						angles16.z = platform->rotAngle.z >> 2;

						Nu3D::Math::EulerToRotationMatrix(&angles16, rotation);

						localY = (buzzActor->transform.pos.y - mesh->origin.y) >> 5;
						localX = (buzzActor->transform.pos.x - mesh->origin.x) >> 5;
						localZ = (buzzActor->transform.pos.z - mesh->origin.z) >> 5;

						platformX = radius + mesh->origin.x + (localZ * rotation->m[2][0] + localY * rotation->m[1][0] + localX * rotation->m[0][0]) / 128;
						platformY = radius + mesh->origin.y + (localZ * rotation->m[2][1] + localY * rotation->m[1][1] + localX * rotation->m[0][1]) / 128;
						platformZ = radius + mesh->origin.z + (localZ * rotation->m[2][2] + localY * rotation->m[1][2] + localX * rotation->m[0][2]) / 128;
					}
					else
					{
						platformX = radius + buzzActor->transform.pos.x;
						platformY = radius + buzzActor->transform.pos.y;
						platformZ = radius + buzzActor->transform.pos.z;
					}

					if ((uint32_t)(platformX - mesh->boundsMin.x) >= (uint32_t)(doubleRadius + mesh->boundsExt.x)
						|| (uint32_t)(platformZ - mesh->boundsMin.z) >= (uint32_t)(doubleRadius + mesh->boundsExt.z))
					{
						// out of reach, the platform catches up with the motion of this frame
						mesh->origin.x += platform->prevLinVel.x;
						mesh->origin.y += platform->prevLinVel.y;
						mesh->origin.z += platform->prevLinVel.z;
						mesh->boundsMin.x += platform->prevLinVel.x;
						mesh->boundsMin.z += platform->prevLinVel.z;

						platform->prevLinVel.x = 0;
						Platform::g_platformDescriptors[mesh->platformIdx].prevLinVel.y = 0;
						Platform::g_platformDescriptors[mesh->platformIdx].prevLinVel.z = 0;
						Platform::g_platformDescriptors[mesh->platformIdx].rotAngle.x += Platform::g_platformDescriptors[mesh->platformIdx].prevAngVel.x;
						Platform::g_platformDescriptors[mesh->platformIdx].rotAngle.y += Platform::g_platformDescriptors[mesh->platformIdx].prevAngVel.y;
						Platform::g_platformDescriptors[mesh->platformIdx].rotAngle.z += Platform::g_platformDescriptors[mesh->platformIdx].prevAngVel.z;
						Platform::g_platformDescriptors[mesh->platformIdx].prevAngVel.x = 0;
						Platform::g_platformDescriptors[mesh->platformIdx].prevAngVel.y = 0;
						Platform::g_platformDescriptors[mesh->platformIdx].prevAngVel.z = 0;
					}
					else
					{
						Collision::g_nearbyPlatformIdx[Collision::g_nearbyPlatformCount] = (int16_t)mesh->platformIdx;
						Collision::g_nearbyPlatformCount++;

						if (mesh->typeFlags)
						{
							if ((mesh->flags & 0x100) == 0)
							{
								cellY = (platformY - mesh->origin.y) / 32;
								node = (Collision::CollisionTreeNode*)mesh->collisionTree;
								cellX = (platformX - mesh->origin.x) / 32;
								cellZ = (platformZ - mesh->origin.z) / 32;

								while (node->flag >= 0)
								{
									count = node->count;
									triangle = (Collision::CollisionTriangle*)(node + 1);

									if ((uint32_t)(cellX - node->minX) >= (uint32_t)(nodeMargin + node->extX)
										|| (uint32_t)(cellZ - node->minZ) >= (uint32_t)(nodeMargin + node->extZ))
									{
										node = (Collision::CollisionTreeNode*)(triangle + count);
									}
									else
									{
										for (j = 0; j < count; j++)
										{
											if ((uint32_t)(cellX - triangle->minX) < (uint32_t)(nodeMargin + triangle->extX)
												&& (uint32_t)(cellZ - (triangle->minZByte << 6) - triangle->v0z)
													< (uint32_t)(nodeMargin + (triangle->extZByte << 6))
												&& (uint32_t)(cellY - (triangle->minYByte << 6) - triangle->v0y)
													< (uint32_t)(nodeMargin + (triangle->extYByte << 6)))
											{
												if (Collision::g_candidateTriangleCount < 240)
												{
													Collision::g_candidateTris[Collision::g_candidateTriangleCount] = triangle;
													Collision::g_candidateTriangleCount++;
													Collision::g_candidateMeshIdx[Collision::g_candidateTriangleCount] = platformList[i];
												}

												if ((platform->flags & 8) != 0)
												{
													Collision::g_unk7286A0[Collision::g_unk72D2A8] = triangle;
													Collision::g_unk729134[Collision::g_unk72D2A8] = platformList[i];
													Collision::g_unk72D2A8++;
												}
											}

											triangle++;
										}

										node = (Collision::CollisionTreeNode*)triangle;
									}
								}
							}
						}
					}
				}

				posZ = radius + buzzActor->transform.pos.z;
				posX = radius + buzzActor->transform.pos.x;
			}

			// the wall segments, a list of nodes of 16 points each
			minCellX = (posX - doubleRadius) / 32;
			minCellZ = (posZ - doubleRadius) / 32;
			maxCellX = posX / 32;
			maxCellZ = posZ / 32;

			edgeNode = (uint8_t*)Collision::g_terrainListHeads[1];

			if (edgeNode)
			{
				count = Collision::g_wallSegmentPointCount;

				do
				{
					blockStart = 0;
					blockEnd = *(uint16_t*)edgeNode;

					if (blockEnd)
					{
						edgeBlock = (int32_t*)(edgeNode + 8);

						do
						{
							if (edgeBlock[0] == 0x80000000)
							{
								mask = blockEnd;
							}
							else if (
								(uint32_t)(maxCellX - edgeBlock[0]) >= (uint32_t)(nodeMargin + edgeBlock[3])
								|| (uint32_t)(maxCellZ - edgeBlock[6]) >= (uint32_t)(nodeMargin + edgeBlock[9]))
							{
								mask = 0;
							}
							else
							{
								mask = blockStart + 16;
							}

							if (blockStart < mask)
							{
								edgePoint = edgeBlock + 1;

								for (steps = mask - blockStart; steps; steps--)
								{
									if (((edgePoint[-2] >= minCellX && edgePoint[1] <= maxCellX) || (edgePoint[1] >= minCellX && edgePoint[-2] <= maxCellX))
										&& ((edgePoint[0] >= minCellZ && edgePoint[3] <= maxCellZ) || (edgePoint[3] >= minCellZ && edgePoint[0] <= maxCellZ))
										&& count < 32)
									{
										Collision::g_wallSegmentPoints[3 * count] = edgePoint[-2];
										Collision::g_wallSegmentPoints[3 * count + 1] = edgePoint[-1];
										Collision::g_wallSegmentPoints[3 * count + 2] = edgePoint[0];
										count++;
										Collision::g_wallSegmentPointCount = count;

										Collision::g_wallSegmentPoints[3 * count] = edgePoint[1];
										Collision::g_wallSegmentPoints[3 * count + 1] = edgePoint[2];
										Collision::g_wallSegmentPoints[3 * count + 2] = edgePoint[3];
										count++;
										Collision::g_wallSegmentPointCount = count;
									}

									edgePoint += 3;
								}
							}

							blockStart += 16;
							blockEnd = *(uint16_t*)edgeNode;
							edgeBlock += 48;
						} while (blockStart < blockEnd);
					}

					edgeNode = *(uint8_t**)(edgeNode - 4);
				} while (edgeNode);
			}

			*flags = 0;
			Collision::g_buzzCollisionStates[index].wasGroundedLastFrame = 0;
			Collision::g_buzzCollisionStates[index].collisionQuality = 255;

			stuck = 0;

			if (Collision::g_candidateTriangleCount > 0 || Collision::g_wallSegmentPointCount > 0)
			{
				memcpy(&vectorAngles, &buzzActor->transform, sizeof(vectorAngles));
				Collision::g_unk72D298 = 0;

				resolvedVelocity.vel.x = (int16_t)velocity->x;
				resolvedVelocity.vel.y = (int16_t)velocity->y;
				resolvedVelocity.vel.z = (int16_t)velocity->z;

				if (index)
				{
					resolvedVelocity.platformVel.x = 0;
					resolvedVelocity.platformVel.y = 0;
					resolvedVelocity.platformVel.z = 0;
				}
				else
				{
					resolvedVelocity.platformVel.x = Collision::g_buzzCollisionStates[0].pushbackVel.x;
					resolvedVelocity.platformVel.y = Collision::g_buzzCollisionStates[0].pushbackVel.y;
					resolvedVelocity.platformVel.z = Collision::g_buzzCollisionStates[0].pushbackVel.z;
				}

				if (halfStep)
				{
					resolvedVelocity.vel.x = (int16_t)velocity->x / 2;
					resolvedVelocity.vel.y = (int16_t)velocity->y / 2;
					resolvedVelocity.vel.z = (int16_t)velocity->z / 2;
					resolvedVelocity.platformVel.x = resolvedVelocity.platformVel.x / 2;
					resolvedVelocity.platformVel.y = resolvedVelocity.platformVel.y / 2;
					resolvedVelocity.platformVel.z = resolvedVelocity.platformVel.z / 2;
				}

				stepCount = (Collision::g_candidateTriangleCount <= 10) + 3;

				do
				{
					if (stepCount <= 0)
						break;

					if (flags[1] == 1)
					{
						platformResult =
							Collision::ResolvePlatformFooting(&resolvedVelocity, &vectorAngles, velocity, &Collision::g_buzzCollisionStates[savedIndex]);

						if (platformResult == 1)
							*flags = 1;
					}
					else
					{
						platformResult = 0;
					}

					substepResult = Collision::ResolveSubstep(
						&resolvedVelocity,
						&vectorAngles,
						velocity,
						&Collision::g_buzzCollisionStates[savedIndex],
						(uint16_t*)&Collision::g_candidateMeshIdx[1],
						(int32_t*)Collision::g_candidateTris,
						Collision::g_candidateTriangleCount,
						1);

					if (substepResult == 2)
					{
						flags[1] = 0;
						stuck = 1;
					}
					else if (platformResult == 1 || substepResult == 1)
					{
						*flags = 1;
						flags[1] = 1;
					}
					else
					{
						flags[1] = 0;
					}

					--stepCount;
				} while (substepResult > 0);

				memcpy(&buzzActor->transform, &vectorAngles, sizeof(vectorAngles));

				if (! index)
				{
					Collision::g_buzzCollisionStates[0].pushbackVel.x = 3 * resolvedVelocity.platformVel.x / 4;
					Collision::g_buzzCollisionStates[0].pushbackVel.y = 3 * resolvedVelocity.platformVel.y / 4;
					Collision::g_buzzCollisionStates[0].pushbackVel.z = 3 * resolvedVelocity.platformVel.z / 4;
				}
			}
			else
			{
				Platform::AdvancePartialMotion(100, 0, 0);
				Platform::AdvancePartialMotion(100, 0, 1);

				flags[1] = 0;

				if (halfStep)
				{
					buzzActor->transform.pos.x += velocity->x / 2;
					buzzActor->transform.pos.y += velocity->y / 2;
					buzzActor->transform.pos.z += velocity->z / 2;
				}
				else
				{
					buzzActor->transform.pos.x += velocity->x;
					buzzActor->transform.pos.y = velocity->y + buzzActor->transform.pos.y;
					buzzActor->transform.pos.z = velocity->z + buzzActor->transform.pos.z;
				}

				Collision::g_buzzCollisionStates[index].pushbackVel.x = 0;
				Collision::g_buzzCollisionStates[index].pushbackVel.y = 0;
				Collision::g_buzzCollisionStates[index].pushbackVel.z = 0;
			}

			posY = Collision::g_buzzCollisionStates[index].floorOffset + 192 + buzzActor->transform.pos.y;
			posX = buzzActor->transform.pos.x;
			buzzActor->transform.pos.y = posY;

			if (posX == Toy2::g_buzzActor.motionTargetPos.x && posY == Toy2::g_buzzActor.motionTargetPos.y
				&& buzzActor->transform.pos.z == Toy2::g_buzzActor.motionTargetPos.z && stuck > 0)
				Collision::g_buzzCollisionStates[index].stuckTimer += Renderer::g_frameDelta;
			else
				Collision::g_buzzCollisionStates[index].stuckTimer = 0;

			if (Collision::g_buzzCollisionStates[index].stuckTimer > 20)
			{
				Collision::g_buzzCollisionStates[index].stuckTimer = 20;
				*flags = 1;
			}

			Collision::g_buzzCollisionStates[index].responseVel.x = 0;
			Collision::g_buzzCollisionStates[index].responseVel.y = 0;
			Collision::g_buzzCollisionStates[index].responseVel.z = 0;
		}

		// FUNCTION: TOY2 0x004855F0
		void HandleCollisions(Toy2::BuzzActor* buzzActor, Vector3I* velocity, uint8_t* flags, int32_t index)
		{
			if (velocity->z * velocity->z + velocity->y * velocity->y + velocity->x * velocity->x <= 0x400000)
			{
				ResolveCollisions(buzzActor, velocity, flags, index, 0);
			}
			else
			{
				ResolveCollisions(buzzActor, velocity, flags, index, 1);

				uint8_t newFlags = flags[0] | flags[1];

				ResolveCollisions(buzzActor, velocity, flags, index, 2);

				flags[1] |= newFlags;
			}
		}

		// FUNCTION: TOY2 0x00434550
		void ResolveFooting(Toy2::BuzzActor* buzzActor)
		{
			int32_t velX = buzzActor->velX;
			int32_t gravityVel = buzzActor->gravityVel;
			int32_t velForward = buzzActor->velForward;
			int32_t surfaceQuality;
			int32_t previousQuality;

			HandleCollisions(buzzActor, (Vector3I*)&buzzActor->velX, (uint8_t*)&buzzActor->collisionFlags, 0);

			buzzActor->floorYPos = UpdateFloorHeight(buzzActor);
			buzzActor->isOnWalkableFloor = Nu3D::Collision::IsFloorWalkable();

			surfaceQuality = g_surfaceQualityOverride;

			if (g_surfaceQualityOverride == -1)
			{
				previousQuality = g_surfaceQuality;
				surfaceQuality = Nu3D::Collision::GetSurfaceQuality(0);
				g_surfaceQuality = surfaceQuality;

				if (! buzzActor->collisionFlags && buzzActor->supportGraceTimer)
				{
					surfaceQuality = previousQuality;
					g_surfaceQuality = surfaceQuality;
				}
			}
			else
			{
				g_surfaceQuality = surfaceQuality;
			}

			g_surfaceQualityOverride = -1;

			if (surfaceQuality >= 0 && ! g_levelTransition)
			{
				if (surfaceQuality >> 2)
				{
					if (surfaceQuality >> 2 == 4)
					{
						HandleDamage(0, 4);

						buzzActor->transform.pos.x = velX + buzzActor->motionTargetPos.x;
						buzzActor->gravityVel = gravityVel;
						buzzActor->velX = velX;
						buzzActor->velForward = velForward;
						buzzActor->transform.pos.y = gravityVel + buzzActor->motionTargetPos.y;
						buzzActor->transform.pos.z = velForward + buzzActor->motionTargetPos.z;
						buzzActor->collisionFlags = 0;
						buzzActor->supportGraceTimer = 0;

						surfaceQuality = g_surfaceQuality;
					}
				}
				else if (! buzzActor->inhibitMovementTimer && ! buzzActor->stunTimer)
				{
					HandleDamage(0, 2);

					surfaceQuality = g_surfaceQuality;
				}
			}

			if (g_slideState)
			{
				if (surfaceQuality != 13 && buzzActor->supportGraceTimer)
					g_slideState = 0;
				else
					goto LABEL_19;
			}

			if (surfaceQuality == 13 && buzzActor->supportGraceTimer)
				g_slideState = 2;

		LABEL_19:
			if (abs(buzzActor->gravityVel) < 2)
				buzzActor->gravityVel = 0;
		}

		// FUNCTION: TOY2 0x004A4910
		void RefreshDiscAmm()
		{
			int32_t ammo = 6;
			g_discLauncherAmmo = 6;

			if (g_discLauncherTimer != 0)
			{
				for (int32_t i = 0; i < 64; ++i)
				{
					Nu3D::Particles::ParticleInstance* particle = &Nu3D::Particles::g_particleInstances[i];

					if ((particle->typeId == 71 || particle->typeId == 72) && particle->lifetime > 0)
						--ammo;
				}

				g_discLauncherAmmo = ammo;

				if (ammo < 0)
					g_discLauncherAmmo = 0;
			}
		}

		// FUNCTION: TOY2 0x004A4E60
		void DeactivateRocketBoots()
		{
			int32_t i;

			if (g_rocketBootsDuration)
			{
				g_rocketBootsDuration = 0;

				for (i = 0; i < 64; ++i)
				{
					if (Nu3D::Particles::g_particleInstances[i].typeId == 47)
						Nu3D::Particles::g_particleInstances[i].lifetime = 1;
				}

				Nu3D::Link::SetScaleFromFixedOffsets(g_rocketBootsPickup->props.linkId, 4096, 4096, 4096);
				g_rocketBootsPickup->pos.y = g_rocketBootsPickupY;
			}
		}

		// FUNCTION: TOY2 0x00436220
		void HandleGameplay(Toy2::BuzzActor* buzzActor)
		{
			MovementParams movementParams;
			int32_t frameDelta = Renderer::g_frameDelta;
			int32_t turnSpeed;
			int32_t speedMultiplier;
			int32_t actorFlags;
			int32_t turnDelta;
			int32_t turnStep;
			int32_t angleDiff;
			int32_t newYaw;
			int32_t actionState;
			int32_t stunTimer;
			int32_t inhibitMovementTimer;
			int32_t gunFlags;
			int32_t ziplineResult;
			int32_t swingResult;
			int32_t poleResult;
			int32_t moveFlags;
			int32_t facingResult;
			int32_t groundSlamTimer;
			int32_t y;
			int32_t z;
			int32_t gravityVel;
			int32_t velForward;

			g_contactEffectFlags = 0;

			RefreshDiscAmm();

			movementParams.maxSpeed = 896;
			movementParams.maxAirSpeed = 1024;
			movementParams.initialJumpVelocity = -1536;
			movementParams.maxTurnRate = 768;
			movementParams.groundAccel = (frameDelta << 9) / 4;
			movementParams.airAccel = 192 * frameDelta / 4;

			turnSpeed = 160 * frameDelta / 4;
			movementParams.turnSpeed = turnSpeed;

			if (g_rocketBootsDuration)
				movementParams.initialJumpVelocity = -1600;

			if (buzzActor->inhibitMovementTimer > 0)
			{
				movementParams.initialJumpVelocity = -960;
				movementParams.groundAccel = (frameDelta << 6) / 4;
				movementParams.airAccel = 32 * frameDelta / 4;
				turnSpeed = 80 * frameDelta / 4;
				movementParams.turnSpeed = turnSpeed;
			}

			buzzActor->actorFlags &= ~0x100;
			actorFlags = buzzActor->actorFlags;

			if (g_currentFluidType)
			{
				if (g_currentFluidType == 1)
				{
					if (buzzActor->transform.pos.y <= g_underwaterYLevel + 0x2000)
						goto LBL_APPLY_SURFACE_ACCELERATION;

					goto LBL_SET_FLUID_FLAG;
				}

				if (g_currentFluidType > 1 && g_currentFluidType <= 3 && buzzActor->transform.pos.y > g_underwaterYLevel)
				{
				LBL_SET_FLUID_FLAG:
					actorFlags |= 0x100;
					buzzActor->actorFlags = actorFlags;
				}
			}

		LBL_APPLY_SURFACE_ACCELERATION:
			if ((g_surfaceQuality & ~3) == 4)
			{
				movementParams.groundAccel = (frameDelta << 6) / 4;
				movementParams.airAccel = 32 * frameDelta / 4;
				turnSpeed = 80 * frameDelta / 4;
				movementParams.turnSpeed = turnSpeed;
			}

			if (g_slideState)
			{
				g_buzzActor.actorFlags &= ~4;
				movementParams.maxTurnRate = 0;
				turnDelta = g_slideYaw - buzzActor->transform.angles.yaw;

				movementParams.groundAccel = 16 * frameDelta / 4;
				movementParams.airAccel = movementParams.groundAccel;

				if (((turnDelta + 1024) & 0xFFFu) <= 0x800)
					turnStep = 5 * frameDelta;
				else
					turnStep = -frameDelta;

				turnSpeed = 8 * turnStep / 4;
				movementParams.turnSpeed = turnSpeed;

				if ((InputManager::g_directionInputState & (DIR_UP | DIR_RIGHT | DIR_DOWN | DIR_LEFT)) != 0)
				{
					movementParams.maxTurnRate = 256;
				}
				else
				{
					angleDiff = turnDelta & 0xFFF;

					if (angleDiff > 2048)
						angleDiff -= 4096;

					newYaw = (buzzActor->transform.angles.yaw + (angleDiff >> 3)) & 0xFFF;
					buzzActor->transform.angles.yaw = newYaw;
					buzzActor->facingAngle = newYaw;
				}

				if (buzzActor->supportGraceTimer)
					g_contactEffectFlags |= 4;
			}

			if (g_curMoveableObject)
				movementParams.maxSpeed = 384;

			actorFlags = buzzActor->actorFlags;
			buzzActor->surfaceClampY = 0x80000000;

			if ((actorFlags & 0x100) == 0)
				goto LBL_SET_FRAME_MULTIPLIER;

			if (g_currentFluidType != 1)
			{
				if (g_currentFluidType >= 2)
				{
					movementParams.maxSpeed = 256;
					movementParams.initialJumpVelocity = -768;
					movementParams.groundAccel = (frameDelta << 6) / 4;
					movementParams.airAccel = 32 * frameDelta / 4;
					movementParams.turnSpeed = 80 * frameDelta / 4;

					buzzActor->surfaceClampY = g_underwaterYLevel;
				}

			LBL_SET_FRAME_MULTIPLIER:
				speedMultiplier = frameDelta;
				goto LBL_UPDATE_ACTION_FLAGS;
			}

			speedMultiplier = frameDelta;
			movementParams.maxSpeed = 640;
			movementParams.initialJumpVelocity = -768;
			movementParams.groundAccel = (frameDelta << 9) / 16;
			movementParams.airAccel = (frameDelta << 7) / 16;

			if (turnSpeed >= 0)
				movementParams.turnSpeed = 160 * frameDelta / 16;

		LBL_UPDATE_ACTION_FLAGS:
			g_buzzActionState = buzzActor->supportGraceTimer != 0;

			if (g_spinCharge < 0)
				g_buzzActionState |= 0x2;

			if (g_ledgeClimbTimer)
				g_buzzActionState |= 0x4;

			if (g_ziplineState)
				g_buzzActionState |= 0x8;

			if (g_poleState > 0)
				g_buzzActionState |= 0x10;

			if (g_fallTimer < 0 || g_fallTimer == 80)
				g_buzzActionState |= 0x20;

			if (g_groundSlamTicker)
				g_buzzActionState |= 0x40;

			if (g_fireChargeTimer)
				g_buzzActionState |= 0x80;

			if (Camera::g_cameraState)
				g_buzzActionState |= 0x100;

			if (g_curMoveableObject)
				g_buzzActionState |= 0x200;

			if (g_swingTimer > 15)
				g_buzzActionState |= 0x400;

			if (buzzActor->inhibitMovementTimer > 0)
				g_buzzActionState |= 0x800;

			if (g_rocketBootsDuration)
				g_buzzActionState |= 0x1000;

			if (g_grappleState)
				g_buzzActionState |= 0x2000;

			if (g_gravityBootsDuration)
				g_buzzActionState |= 0x4000;

			if (g_isInUpdraft)
				g_buzzActionState |= 0x8000;

			if (g_slideState)
				g_buzzActionState |= 0x10000;

			if (buzzActor->supportGraceTimer)
			{
				if (g_isInUpdraft)
				{
					g_isInUpdraft = 0;
					g_buzzActionState &= ~0x8000;
				}
			}
			else
			{
				movementParams.airAccel = (speedMultiplier << 6) / 4;
			}

			if (g_buzzSlipTimer > 0)
			{
				g_buzzSlipTimer -= speedMultiplier;

				if (g_buzzSlipTimer < 0)
					g_buzzSlipTimer = 0;

				if ((InputManager::g_directionInputState & (DIR_UP | DIR_RIGHT | DIR_DOWN | DIR_LEFT)) != 0)
				{
					movementParams.airAccel = 16 * speedMultiplier / 4;
					movementParams.groundAccel = (speedMultiplier << 6) / 4;
				}
			}

			if (buzzActor->stunTimer)
			{
				if (buzzActor->collisionFlags)
				{
					*(uint8_t*)&buzzActor->actorFlags &= 0xFD;
					speedMultiplier = frameDelta;
				}

				actorFlags = buzzActor->actorFlags;

				if ((actorFlags & 0x2) != 0)
				{
					movementParams.groundAccel = 0;
					movementParams.airAccel = 0;
				}

				stunTimer = buzzActor->stunTimer;

				if (stunTimer > 0)
				{
					stunTimer = stunTimer - speedMultiplier;
					buzzActor->stunTimer = stunTimer;

					if (stunTimer <= 0)
					{
						buzzActor->stunTimer = 0;
						buzzActor->actorFlags = actorFlags & 0xFFDF;
					}

					speedMultiplier = frameDelta;
				}

				stunTimer = buzzActor->stunTimer;

				if (stunTimer < 0)
				{
					stunTimer = speedMultiplier + stunTimer;
					buzzActor->stunTimer = stunTimer;

					if (stunTimer >= 0)
					{
						*(uint8_t*)&buzzActor->actorFlags &= 0xDF;
						buzzActor->stunTimer = 0;
					}
				}
			}

			actorFlags = buzzActor->actorFlags;

			if ((actorFlags & 0x20) != 0)
			{
				if (++g_flashCounter < 3)
				{
					*(uint8_t*)&buzzActor->actorFlags |= 1;
				}
				else
				{
					g_flashCounter = 0;
					*(uint8_t*)&buzzActor->actorFlags &= 0xFE;
				}
			}
			else
			{
				actorFlags |= 1;
				buzzActor->actorFlags = actorFlags;
			}

			actorFlags = buzzActor->actorFlags;

			if ((actorFlags & 0x40) != 0)
			{
				if (buzzActor->collisionFlags)
				{
					actorFlags &= 0xFFBB;
					buzzActor->actorFlags = actorFlags;
				}
				else
				{
					movementParams.groundAccel = 0;
					movementParams.maxSpeed = 2944;
					movementParams.maxAirSpeed = 2944;
					movementParams.airAccel = 0;
				}
			}

			inhibitMovementTimer = buzzActor->inhibitMovementTimer;

			if (inhibitMovementTimer > 0)
			{
				inhibitMovementTimer = inhibitMovementTimer - frameDelta;
				buzzActor->inhibitMovementTimer = inhibitMovementTimer;

				if (inhibitMovementTimer <= 0)
				{
					RespawnCosmicShield();
					buzzActor->inhibitMovementTimer = 0;
				}
			}

			if (buzzActor->supportGraceTimer || (buzzActor->stunTimer <= 0 && buzzActor->health >= 0))
				g_isKnockedBack = 0;

			g_jumpOffCooldown -= frameDelta;

			if (g_jumpOffCooldown < 0)
				g_jumpOffCooldown = 0;

			if ((InputManager::g_directionInputState & INPUT_VISOR_TOGGLE) != 0 && (InputManager::g_prevDirectionInputState & 0x400) == 0
				&& (g_buzzActionState & 0xFFF7F) == 1)
			{
				Camera::g_cameraState = 3;
				g_buzzActionState |= 0x100;
				InputManager::g_prevDirectionInputState |= 0x400;

				buzzActor->velX = 0;
				buzzActor->gravityVel = 0;
				buzzActor->velForward = 0;

				g_spinCharge = 0;
			}

			gunFlags = Camera::g_cameraState != 0 ? 8 : 0;

			TickGunFire(&buzzActor->transform);

			moveFlags = gunFlags | TickGroundSlam(buzzActor);

			TickSpinHover(buzzActor);

			ziplineResult = HandleZipline(buzzActor) - 1;

			if (! ziplineResult)
				goto LBL_UPDATE_FACING;

			if (ziplineResult == 1)
				goto LBL_RESOLVE_MOVEMENT;

			swingResult = HandleSwing(buzzActor) - 1;

			if (! swingResult)
				goto LBL_UPDATE_FACING;

			if (swingResult == 1)
				goto LBL_RESOLVE_MOVEMENT;

			poleResult = HandlePoleClimb(buzzActor) - 1;

			if (! poleResult)
				goto LBL_UPDATE_FACING;

			if (poleResult == 1)
				goto LBL_RESOLVE_MOVEMENT;

			moveFlags = Camera::HandleLedgeClimb(buzzActor) | moveFlags;

			if (g_fallTimer < 0)
			{
				*(uint8_t*)&buzzActor->actorFlags |= 4;
				g_fallTimer += frameDelta;

				if (g_fallTimer >= 0)
				{
					g_fallTimer = 0;
					*(uint8_t*)&buzzActor->actorFlags &= 0xFB;
				}
			}

			if (g_grappleState == 2)
			{
				moveFlags = (moveFlags & 0xFFFFFF00) | 16;
				goto LBL_APPLY_MOVEMENT_FLAGS;
			}

			if (! moveFlags)
			{
				if (g_pushStopTimer > 0)
				{
					g_pushStopTimer -= frameDelta;
					buzzActor->velX = 0;
					buzzActor->velForward = 0;
				}

				if (g_gravityBootsDuration)
					Camera::UpdateGravityBoots(buzzActor);
				else
					UpdateJumpAndGravity(buzzActor, movementParams.initialJumpVelocity, 0);

			LBL_UPDATE_FACING:
				if (g_rocketBootsDuration)
					facingResult = Camera::UpdateRocketBoots(buzzActor, &movementParams);
				else
					facingResult = UpdateFacing(buzzActor, &movementParams);

				goto LBL_UPDATE_HORIZONTAL_MOVEMENT;
			}

		LBL_APPLY_MOVEMENT_FLAGS:
			if ((moveFlags & 1) != 0)
				buzzActor->velX = 0;

			if ((moveFlags & 2) != 0)
				buzzActor->gravityVel = 0;

			if ((moveFlags & 4) != 0)
				buzzActor->velForward = 0;

			if ((moveFlags & 8) != 0)
			{
				facingResult = 0;

				UpdateJumpAndGravity(buzzActor, movementParams.initialJumpVelocity, 0);

			LBL_UPDATE_HORIZONTAL_MOVEMENT:
				if (g_slideState)
				{
					if (movementParams.turnSpeed)
					{
						facingResult = 1;

						if (movementParams.turnSpeed < 0)
						{
							facingResult = -1;
							movementParams.turnSpeed = -movementParams.turnSpeed;
						}
					}
				}

				UpdateHorizontalMovement(buzzActor, &movementParams, facingResult);
			}

		LBL_RESOLVE_MOVEMENT:
			y = buzzActor->transform.pos.y;
			z = buzzActor->transform.pos.z;
			buzzActor->motionTargetPos.x = buzzActor->transform.pos.x;
			gravityVel = buzzActor->gravityVel;
			buzzActor->motionTargetPos.y = y;
			buzzActor->motionTargetPos.z = z;
			g_savedGravityVel = gravityVel;

			velForward = buzzActor->velForward;
			buzzActor->velX *= frameDelta;
			buzzActor->gravityVel *= frameDelta;
			buzzActor->velForward = frameDelta * velForward;

			MoveableObject::Update(buzzActor);
			ResolveFooting(buzzActor);

			buzzActor->velX /= frameDelta;
			buzzActor->gravityVel /= frameDelta;
			buzzActor->velForward /= frameDelta;

			if (buzzActor->collisionFlags == 0)
			{
				// Contact and fluid handling refresh this support countdown.
				int16_t supportGraceTimer = buzzActor->supportGraceTimer;

				if (supportGraceTimer > 0)
				{
					supportGraceTimer = supportGraceTimer - frameDelta;
					buzzActor->supportGraceTimer = supportGraceTimer;

					if (supportGraceTimer <= 0)
						buzzActor->supportGraceTimer = 0;
				}
			}
			else
			{
				buzzActor->supportGraceTimer = 6;
			}

			Shadow::QueueStretchedForBuzz(buzzActor->transform.pos.x, buzzActor->floorYPos, buzzActor->transform.pos.z, 100);

			if (g_slideState && buzzActor->collisionFlags && abs(buzzActor->floorYPos - buzzActor->transform.pos.y) < 4096)
				g_slideYaw = Nu3D::Math::CartesianToFixedAngle(Collision::g_floorSlope.x, Collision::g_floorSlope.z) & 0xFFF;

			if ((g_buzzActionState & 0x18010) != 0)
			{
				groundSlamTimer = 0;
				g_fallTimer = 0;
			}
			else
			{
				groundSlamTimer = g_fallTimer;

				if (g_fallTimer < 0)
					goto LBL_CHECK_BELOW_LEVEL_LIMIT;
			}

			if (buzzActor->gravityVel <= 128 || buzzActor->collisionFlags)
			{
				if (buzzActor->supportGraceTimer)
				{
					if (groundSlamTimer == 80)
					{
						g_fallTimer = -70;
						g_contactEffectFlags |= 0x10;

						AudioManager::PlaySoundEffect(47, &buzzActor->transform.pos);

						buzzActor->velX = 0;
						buzzActor->gravityVel = 0;
						buzzActor->velForward = 0;

						groundSlamTimer = g_fallTimer;
					}

					if (groundSlamTimer > 0)
					{
						g_fallTimer = 0;
						g_contactEffectFlags |= 0x10;
					}
				}
				else if (groundSlamTimer != 80)
				{
					g_fallTimer = 0;
				}
			}
			else
			{
				g_fallTimer = frameDelta + groundSlamTimer;

				if (frameDelta + groundSlamTimer > 60)
				{
					AudioManager::PlaySoundEffect(22, &buzzActor->transform.pos);
					g_buzzActor.actorFlags &= ~4;
					g_fallTimer = 80;
					g_spinCharge = 0;
					g_groundSlamTicker = 0;
					DeactivateRocketBoots();
				}
			}

		LBL_CHECK_BELOW_LEVEL_LIMIT:
			if (buzzActor->collisionFlags)
				g_hasFallenBelowLevel = 0;

			if (buzzActor->transform.pos.y > Collision::g_worldMaxY + 0x2000 && ! g_levelTransition)
			{
				if (g_hasFallenBelowLevel < 1)
				{
					++g_hasFallenBelowLevel;

					if (buzzActor->lives < 9)
						buzzActor->lives = buzzActor->lives + 1;
				}

				HandleDamage(0, 4);
			}
		}

		// FUNCTION: TOY2 0x00433D50
		void Init(Toy2::BuzzActor* buzzActor, int32_t levelIndex)
		{
			int16_t lives = buzzActor->lives;
			int16_t health = buzzActor->health;

			memset(buzzActor, 0, sizeof(BuzzActor));

			SpawnLocation* spawnLocation = &g_spawnLocations[levelIndex];

			buzzActor->transform.pos.x = spawnLocation->x;
			buzzActor->transform.pos.y = spawnLocation->y;
			buzzActor->transform.pos.z = spawnLocation->z;

			int32_t floorY = UpdateFloorHeight(buzzActor);

			floorY -= 256;

			buzzActor->motionTargetPos.x = buzzActor->transform.pos.x;
			buzzActor->transform.pos.y = floorY;
			buzzActor->motionTargetPos.y = floorY;
			buzzActor->motionTargetPos.z = buzzActor->transform.pos.z;

			buzzActor->respawnPos.y = floorY;
			buzzActor->respawnPos.x = buzzActor->transform.pos.x;
			buzzActor->respawnYawAngle = (int16_t)spawnLocation->rotation;

			buzzActor->transform.angles.yaw = (uint16_t)spawnLocation->rotation;
			buzzActor->facingAngle = (int16_t)spawnLocation->rotation;
			buzzActor->surfaceClampY = 0x80000000;
			buzzActor->lives = lives;
			buzzActor->health = health;
			buzzActor->respawnPos.z = buzzActor->transform.pos.z;
			buzzActor->isOnWalkableFloor = 0;
			buzzActor->primaryAnimIdx = -1;
			buzzActor->secondaryAnimIdx = -1;
			buzzActor->visibilityDistance = 1280;

			g_ledgeClimbTimer = 0;
			g_fallTimer = 0;
			g_poleState = 0;
			g_jumpOffCooldown = 0;
			g_poleRecordOffset = 0;
			g_buzzSlipTimer = 0;
			g_ziplineState = 0;
			g_ziplineCooldown = 0;
			g_ziplineRecordOffset = 0;
			g_spinCharge = 0;
			g_spinTimer = 0;
			g_groundSlamTicker = 0;
			g_buzzActionState = 0;
			g_fireChargeTimer = 0;
			g_fireHoldTimer = 0;
			g_curMoveableObject = 0;
			g_grabAngle = 0;
			g_swingTimer = 0;
			g_isKnockedBack = 0;
			g_flashCounter = 0;
			g_surfaceQuality = -1;
			g_surfaceQualityOverride = -1;
			g_contactEffectFlags = 0;
			g_footprintTimer = 0;
			g_savedGravityVel = 0;
			g_underwaterYLevel = 0;
			g_currentFluidType = 0;
			g_hasFallenBelowLevel = 0;
			g_greenGunCharge = 0;
			g_isInUpdraft = 0;
			g_slideState = 0;
			InputManager::g_directionInputState2Frames = 0;
			InputManager::g_directionInputState3Frames = 0;
			g_idleAnimState = 0;
			g_turnTimer = 0;
			g_turnStartYaw = 0;
			g_jumpStartY = buzzActor->transform.pos.y;
			g_isJumpStartValid = 0;
			g_unk53C664 = 0;
			g_pushStopTimer = 0;
		}

		// FUNCTION: TOY2 0x004A28F0 [MATCHED]
		void UpdateRespawnAnchor()
		{
			g_buzzActor.actorFlags &= ~8;

			if (g_buzzActor.collisionFlags && ! g_levelTransitionTimer && Collision::IsSafeFooting(0, (uint8_t*)&g_buzzActor.collisionFlags)
				&& (g_surfaceQuality & 0xFFFFFFFC) != 0)
			{
				g_buzzActor.actorFlags |= 8;
				g_buzzActor.respawnPos = g_buzzActor.transform.pos;
				g_buzzActor.respawnYawAngle = g_buzzActor.transform.angles.yaw;
			}
		}

		// FUNCTION: TOY2 0x004A2D80
		void UpdateContactEffects()
		{
			int32_t inFluid;
			int32_t flags;
			int32_t stepSound;
			int32_t stepDX = 0;
			int32_t stepDZ = 0;
			int32_t spawnX;
			int32_t spawnZ;
			int32_t v6;
			int32_t v7;
			int32_t fluidType;
			int32_t surfaceY;
			int32_t blend;
			int32_t presetIdx;
			int32_t altIdx;
			int32_t spriteBase;
			int32_t count;
			int32_t i;
			int32_t bandIdx;
			int32_t bubbleIdx;
			int32_t soundIdx;
			Nu3D::Particles::ParticleInstance* particle;
			Vector3IPSX soundPos;

			inFluid = g_currentFluidType && g_buzzActor.transform.pos.y > g_underwaterYLevel;

			// the charge orb on Buzz's hand
			if (! g_fireChargeTimer || (Camera::g_lockOnActorIdx >= 1000 && Camera::g_cameraState) || g_discLauncherTimer)
			{
				if (g_fireChargeParticle != (Nu3D::Particles::ParticleInstance*)-1)
				{
					g_fireChargeParticle->lifetime = 0;
					g_fireChargeParticle->spriteSheet = 0;
					g_fireChargeParticle = (Nu3D::Particles::ParticleInstance*)-1;
				}
			}
			else
			{
				particle = g_fireChargeParticle;

				if (g_fireChargeParticle == (Nu3D::Particles::ParticleInstance*)-1)
				{
					particle = Nu3D::Particles::SpawnFromPreset(g_armLaserPos.x, g_armLaserPos.y, g_armLaserPos.z, 9, 5);
					g_fireChargeParticle = particle;
				}

				particle->lifetime = 10000;
				g_fireChargeParticle->pos.x = g_armLaserPos.x;
				g_fireChargeParticle->pos.y = g_armLaserPos.y;
				g_fireChargeParticle->pos.z = g_armLaserPos.z;

				if (g_greenGunCharge)
				{
					if (g_fireChargeTimer < 16)
						g_fireChargeParticle->colourG = 8 * g_fireChargeTimer;

					if (g_fireChargeTimer > 52)
						g_fireChargeParticle->colourG = -8 * g_fireChargeTimer;

					g_fireChargeParticle->colourR = 0;
				}
				else
				{
					if (g_fireChargeTimer < 16)
						g_fireChargeParticle->colourR = 8 * g_fireChargeTimer;

					if (g_fireChargeTimer > 52)
						g_fireChargeParticle->colourR = -8 * g_fireChargeTimer;

					if (g_fireHoldTimer <= 0)
						g_fireChargeParticle->colourG = 0;
					else
						g_fireChargeParticle->colourG = 2 * g_fireHoldTimer;
				}
			}

			// footstep effects, g_contactEffectFlags holds the foot (1 and 2) and the surface (4, 8 and 16) Buzz is standing on
			flags = g_contactEffectFlags;
			stepSound = 0;

			if ((flags & 1) != 0)
			{
				stepSound = 1;
				stepDX = Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw + 1024) & 0xFFF] >> 4;
				stepDZ = Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw - 2048) & 0xFFF] >> 4;
			}

			if ((flags & 2) != 0)
			{
				stepSound = 1;
				stepDX = Numerics::g_sinCosLUT[(g_buzzActor.transform.angles.yaw - 1024) & 0xFFF] >> 4;
				stepDZ = Numerics::g_sinCosLUT[g_buzzActor.transform.angles.yaw & 0xFFF] >> 4;
			}

			if (! inFluid)
			{
				v6 = 0;
				v7 = g_tickState[6];
				spawnX = stepDX;
				spawnZ = stepDZ;

				if (flags == 1)
				{
					v7 = 1;
					v6 = 1;
				}
				else if (flags == 2)
				{
					v7 = 1;
					v6 = 1;
				}
				else
				{
					spawnX = 4 * *g_randDatBufferPtr++ - 512;
					spawnZ = 4 * *g_randDatBufferPtr++ - 512;
				}

				if ((flags & 4) != 0)
					v7 = g_tickState[4];

				if ((flags & 8) != 0)
					v7 = g_tickState[9];

				if ((flags & 0x10) != 0)
					v6 = 1;

				if (((flags & 0x10) != 0 || v7) && g_buzzActor.supportGraceTimer)
				{
					switch (g_surfaceQuality)
					{
						case -1:
						case 13:
							if (g_footprintTimer > 0 && flags > 0 && flags <= 3)
							{
								particle = Nu3D::Particles::SpawnFromPreset(
									g_buzzActor.transform.pos.x + spawnX,
									g_buzzActor.transform.pos.y,
									g_buzzActor.transform.pos.z + spawnZ,
									(g_footprintTimer & 0xFFFF) + 30,
									2);
								particle->groundAlignRot = (-1024 - g_buzzActor.transform.angles.yaw) & 0xFFF;
								flags = g_contactEffectFlags;
							}

							if ((flags & 4) != 0)
							{
								i = 0;

								if (g_tickState[2])
								{
									do
									{
										Nu3D::Particles::SpawnFromPreset(
											g_buzzActor.transform.pos.x, g_buzzActor.transform.pos.y, g_buzzActor.transform.pos.z, 2, 2);
										++i;
									} while (i < g_tickState[2]);
								}
							}
							break;
						case 0:
							g_footprintTimer = 0xB40001;

							if (! v6)
							{
								Nu3D::Particles::SpawnFromPreset(
									g_buzzActor.transform.pos.x + spawnX, g_buzzActor.transform.pos.y, g_buzzActor.transform.pos.z + spawnZ, 30, 4);
							}
							else
							{
								count = 4;

								do
								{
									Nu3D::Particles::SpawnFromPreset(
										g_buzzActor.transform.pos.x + spawnX, g_buzzActor.transform.pos.y, g_buzzActor.transform.pos.z + spawnZ, 30, 4);
									--count;
								} while (count);
							}
							break;
						case 4:
							g_footprintTimer = 0xB40002;
							Nu3D::Particles::SpawnFromPreset(
								g_buzzActor.transform.pos.x + spawnX, g_buzzActor.transform.pos.y, g_buzzActor.transform.pos.z + spawnZ, v6 + 27, 2);
							break;
						case 5:
							g_footprintTimer = 11796483;

							if (v6)
							{
								count = 4;

								do
								{
									Nu3D::Particles::SpawnFromPreset(
										g_buzzActor.transform.pos.x + spawnX, g_buzzActor.transform.pos.y, g_buzzActor.transform.pos.z + spawnZ, 29, 4);
									--count;
								} while (count);
							}
							else if ((flags & 4) != 0)
							{
								Nu3D::Particles::SpawnFromPreset(
									g_buzzActor.transform.pos.x + spawnX, g_buzzActor.transform.pos.y, g_buzzActor.transform.pos.z + spawnZ, 29, 4);
							}
							break;
						default:
							break;
					}
				}
			}

			if (g_footprintTimer > 0)
			{
				g_footprintTimer += -65536 * Renderer::g_frameDelta;

				if (g_footprintTimer < 0)
					g_footprintTimer = 0;
			}

			// splash, water tint and the bubbles of the fluid Buzz is in
			if (g_tickState[4])
			{
				fluidType = g_currentFluidType;

				if (g_currentFluidType != 1)
				{
				LABEL_93:
					surfaceY = g_underwaterYLevel;
					goto LABEL_95;
				}

				surfaceY = g_underwaterYLevel;

				if (g_underwaterYLevel - Camera::g_activeCameraTransform.pos.y >= 0)
					goto LABEL_83;

				i = (*g_randDatBufferPtr - 128) << 8;
				g_randDatBufferPtr += 2;
				Nu3D::Particles::SpawnFromPreset(g_buzzActor.transform.pos.x + i, g_underwaterYLevel, i + g_buzzActor.transform.pos.z, 57, 2);
			}

			fluidType = g_currentFluidType;

			if (g_currentFluidType != 1)
				goto LABEL_93;

			surfaceY = g_underwaterYLevel;
		LABEL_83:
			if (Nu3D::Camera::g_targetTintFadeSpeed)
			{
				fluidType = g_currentFluidType;
			LABEL_95:
				if (Nu3D::Camera::g_tintBlend != -1)
				{
					Nu3D::Camera::g_tintBlend = -1;
					Nu3D::Camera::g_cameraTintBlue = 128;
					Nu3D::Camera::g_cameraTintGreen = 128;
					Nu3D::Camera::g_cameraTintRed = 128;
				}
			LABEL_97:
				if (fluidType <= 0 || fluidType >= 3)
					goto LABEL_144;

				goto LABEL_99;
			}

			blend = ((surfaceY - Camera::g_activeCameraTransform.pos.y) >> 4) + 128;

			if (blend < 0)
			{
				blend = 0;
				goto LABEL_88;
			}

			if (blend < 256)
			{
				if (blend >= 128)
				{
				LABEL_89:
					if (! blend)
					{
						Nu3D::Camera::EnableCameraSkew();
						surfaceY = g_underwaterYLevel;
					}

					Nu3D::Camera::g_cameraTintBlue = g_underwaterTintBlue;
					Nu3D::Camera::g_cameraTintGreen = g_underwaterTintGreen;
					fluidType = g_currentFluidType;
					Nu3D::Camera::g_tintBlend = blend;
					Nu3D::Camera::g_cameraTintRed = g_underwaterTintRed;
					goto LABEL_97;
				}
			LABEL_88:
				AudioManager::PlaySoundEffect(95, 0);
				surfaceY = g_underwaterYLevel;
				goto LABEL_89;
			}

			fluidType = g_currentFluidType;
			Nu3D::Camera::g_tintBlend = -1;
			Nu3D::Camera::g_cameraTintBlue = 128;
			Nu3D::Camera::g_cameraTintGreen = 128;
			Nu3D::Camera::g_cameraTintRed = 128;
		LABEL_99:
			if (fluidType == 1)
			{
				presetIdx = 9;
				altIdx = 4;
				spriteBase = 27;
			}
			else if (fluidType == 2)
			{
				presetIdx = 4;
				altIdx = 9;
				spriteBase = 51;
			}

			if (g_buzzActor.transform.pos.y <= surfaceY)
			{
				if (g_prevBuzzY > surfaceY)
				{
					if (fluidType == 1)
						g_footprintTimer = 11796482;
					else if (fluidType == 2)
						g_footprintTimer = 11796504;
				}
			}
			else
			{
				if (g_prevBuzzY <= surfaceY)
				{
					if (g_fallTimer == 80)
					{
						count = 20;
						presetIdx = 14;
					}
					else
					{
						count = 5;
					}

					do
					{
						if (g_currentFluidType == 1)
						{
							particle =
								Nu3D::Particles::SpawnFromPreset(g_buzzActor.transform.pos.x, g_underwaterYLevel, g_buzzActor.transform.pos.z, 13, presetIdx);
						}

						if (g_currentFluidType == 2)
						{
							particle =
								Nu3D::Particles::SpawnFromPreset(g_buzzActor.transform.pos.x, g_underwaterYLevel, g_buzzActor.transform.pos.z, 53, presetIdx);
						}

						if (presetIdx == 14)
							particle->unkByte1 = 2 * ((*g_randDatBufferPtr & 1) + 4);
						else
							particle->unkByte1 = 2 * ((*g_randDatBufferPtr & 1) + 3);

						++g_randDatBufferPtr;
						particle->lifetime = 5 * particle->unkByte1;
						particle->groundAlignRot = 16 * *g_randDatBufferPtr;
						--count;
						++g_randDatBufferPtr;
					} while (count);

					if (g_currentFluidType == 1)
						AudioManager::PlaySoundEffect(58, &g_buzzActor.transform.pos);
					else
						AudioManager::PlaySoundEffect(78, &g_buzzActor.transform.pos);
				}

				surfaceY = g_underwaterYLevel;
				g_footprintTimer = 0;
			}

			bandIdx = 9;

			if (g_buzzActor.localForwardSpeed || g_buzzActor.localStrafeSpeed)
				bandIdx = altIdx;

			if (g_buzzActor.transform.pos.y > surfaceY && g_buzzActor.transform.pos.y < surfaceY + 12288 && g_tickState[bandIdx])
			{
				Nu3D::Particles::SpawnFromPreset(
					g_buzzActor.transform.pos.x, surfaceY, g_buzzActor.transform.pos.z, spriteBase + (*g_randDatBufferPtr++ & 1), 2);
			}

			if (g_spinTimer || (bubbleIdx = 7, g_spinCharge < -120))
				bubbleIdx = 2;

			if ((g_buzzActor.actorFlags & Actor::ACTOR_AIRBORNE_SPECIAL) != 0 && ! (*g_randDatBufferPtr++ & 3))
			{
				i = 0;

				if (g_tickState[bubbleIdx])
				{
					do
					{
						if (g_currentFluidType == 1)
						{
							count = *g_randDatBufferPtr;
							g_randDatBufferPtr += 3;
							Nu3D::Particles::SpawnFromPreset(
								g_buzzActor.transform.pos.x + 16 * (count - 128),
								g_buzzActor.transform.pos.y + 16 * (count - 640),
								16 * (count - 128) + g_buzzActor.transform.pos.z,
								45,
								18);
						}

						if (g_currentFluidType == 2)
						{
							count = *g_randDatBufferPtr - 128;
							g_randDatBufferPtr += 2;
							Nu3D::Particles::SpawnFromPreset(
								g_buzzActor.transform.pos.x + 16 * count, g_underwaterYLevel, 16 * count + g_buzzActor.transform.pos.z, 53, 4);
						}

						++i;
					} while (i < g_tickState[bubbleIdx]);
				}
			}
		LABEL_144:
			g_prevBuzzY = g_buzzActor.transform.pos.y;

			if (g_buzzActor.supportGraceTimer && stepSound)
			{
				if (g_surfaceQuality == -1)
				{
				LABEL_152:
					soundIdx = 0;
				}
				else
				{
					switch (g_footprintTimer & 0xFFFF)
					{
						case 1:
							soundIdx = 1;
							break;
						case 2:
							soundIdx = 3;
							break;
						case 3:
							soundIdx = 4;
							break;
						case 24:
							soundIdx = 5;
							break;
						default:
							goto LABEL_152;
					}
				}

				soundPos.x = g_buzzActor.transform.pos.x + 8 * stepDX;
				soundPos.y = g_buzzActor.transform.pos.y;
				soundPos.z = g_buzzActor.transform.pos.z + 8 * stepDZ;
				AudioManager::PlaySoundEffect(soundIdx, &soundPos);
			}
		}

		// FUNCTION: TOY2 0x004A4B90
		void ResetGravityBoots()
		{
			if (g_gravityBootsDuration)
				g_gravityBootsDuration = 0;
		}

		// FUNCTION: TOY2 0x004A4D60
		void ActivateRocketBoots(Toy2::Levels::Type63* a1)
		{
			int32_t i;

			if (g_rocketBootsDuration)
			{
				g_rocketBootsDuration = 0;

				for (i = 0; i < 64; ++i)
				{
					if (Nu3D::Particles::g_particleInstances[i].typeId == 47)
						Nu3D::Particles::g_particleInstances[i].lifetime = 1;
				}

				Nu3D::Link::SetScaleFromFixedOffsets(g_rocketBootsPickup->props.linkId, 4096, 4096, 4096);
				g_rocketBootsPickup->pos.y = g_rocketBootsPickupY;
			}

			g_rocketBootsPickup = a1;
			g_rocketBootsPickupY = a1->pos.y;

			ResetBuzzState();

			g_rocketBootsDuration = 250;

			Nu3D::Particles::ParticleInstance* particle1 =
				Nu3D::Particles::SpawnFromPreset(g_buzzActor.transform.pos.x, g_buzzActor.transform.pos.y, g_buzzActor.transform.pos.z, 47, 2);

			particle1->rotSpeed = -32;
			particle1->groundAlignRot = 128;
			particle1->lifetime = g_rocketBootsDuration;

			Nu3D::Particles::ParticleInstance* particle2 =
				Nu3D::Particles::SpawnFromPreset(g_buzzActor.transform.pos.x, g_buzzActor.transform.pos.y, g_buzzActor.transform.pos.z, 47, 2);

			particle2->unkByte1 = 101;
			particle2->rotSpeed = 32;
			particle2->lifetime = g_rocketBootsDuration;

			AudioManager::PlaySoundEffect(76, &g_buzzActor.transform.pos);
		}

		// FUNCTION: TOY2 0x004A5170
		void TickCosmicShield()
		{
			int32_t scale;
			Vector3IPSX pos;

			if (g_cosmicShieldPickup)
			{
				pos.x = (g_buzzActor.transform.pos.x - Camera::g_activeCameraTransform.pos.x) >> 5;
				pos.y = (g_buzzActor.transform.pos.y - Camera::g_activeCameraTransform.pos.y - 0x2000) >> 5;
				pos.z = (g_buzzActor.transform.pos.z - Camera::g_activeCameraTransform.pos.z) >> 5;

				Nu3D::Math::NormalizeToFixedPoint(&pos, &pos);

				pos.x = (g_buzzActor.transform.pos.x - pos.x) >> 5;
				pos.y = (g_buzzActor.transform.pos.y - pos.y - 0x2000) >> 5;
				pos.z = (g_buzzActor.transform.pos.z - pos.z) >> 5;

				Nu3D::Link::SetPositionRawAndCommit(g_cosmicShieldPickup->props.linkId, pos.x, pos.y, pos.z);
				Nu3D::Link::SetRotationRelative8bit(g_cosmicShieldPickup->props.linkId, 0, g_cosmicShieldRotYaw, g_cosmicShieldSpin);

				g_cosmicShieldRotYaw = -g_buzzActor.transform.angles.yaw & 0xFFF;
				g_cosmicShieldSpin = (g_cosmicShieldSpin - Renderer::g_frameDelta * (g_buzzActor.localForwardSpeed >> 4)) & 0xFFF;

				BOOL playSound = 1;

				if (g_buzzActor.inhibitMovementTimer < 128)
				{
					scale = 3 * (Numerics::g_sinCosLUT[8 * g_buzzActor.inhibitMovementTimer] >> 2);

					if (g_tickAccumulators.tick16Acc < 8u)
						playSound = 0;
				}
				else
				{
					scale = (Numerics::g_sinCosLUT[64 * (g_buzzActor.inhibitMovementTimer & 0x3F)] >> 4) + 12288;
				}

				Nu3D::Link::SetScaleFromFixedOffsets(g_cosmicShieldPickup->props.linkId, scale, scale, scale);

				if (playSound)
				{
					AudioManager::g_pitchArray[0] = 4 * (2048 - g_buzzActor.inhibitMovementTimer);
					AudioManager::PlaySoundEffect(77, &g_buzzActor.transform.pos);
				}

				Renderer::BlitTextureByIndexOffset(16, 128, 192, 64, 64, 4 * g_tickAccumulators.tick16Acc, 2 * g_tickAccumulators.tick32Acc, 0, -64);
			}
		}

		// FUNCTION: TOY2 0x004A5340
		void CancelGrapple()
		{
			if (g_grappleState)
			{
				if (g_grappleTimer > 0)
					--g_grappleTimer;

				g_grappleState = 0;
			}
		}

		// FUNCTION: TOY2 0x004A5540
		void TickGrapple()
		{
			Transform direction;

			if (! g_grappleState)
				return;

			g_fallTimer = 0;

			if ((g_grappleState & 1) == 0)
				goto LABEL_14;

			g_buzzActor.facingAngle = Nu3D::Math::CartesianToFixedAngle(g_grappleTargetPos.pos.x - g_armLaserPos.x, g_grappleTargetPos.pos.z - g_armLaserPos.z);

			g_grappleProgress += 2 * Renderer::g_frameDelta;

			if (g_grappleProgress <= g_grappleDistance)
			{
				direction.pos.x = g_grappleProgress * (g_grappleTargetPos.pos.x - g_armLaserPos.x) / g_grappleDistance;
				direction.pos.y = g_grappleProgress * (g_grappleTargetPos.pos.y - g_armLaserPos.y) / g_grappleDistance;
				direction.pos.z = g_grappleProgress * (g_grappleTargetPos.pos.z - g_armLaserPos.z) / g_grappleDistance;

				Renderer::Beam::QueueBeam(34, 30, 400, (Transform*)&g_armLaserPos, &direction, 0x80, 0x60, 0x20);

			LABEL_14:
				if (g_grappleState == 2)
				{
					if (g_grappleProgress > 4 * g_grappleDistance / 3 + 10)
					{
						if (g_grappleTimer > 0)
							--g_grappleTimer;

						g_buzzActor.actorFlags &= ~4;
						g_grappleState = 0;

						g_buzzActor.transform.pos.x = g_grappleTargetPos.pos.x;
						g_buzzActor.transform.pos.y = g_grappleTargetPos.pos.y + 5632;
						g_buzzActor.transform.pos.z = g_grappleTargetPos.pos.z;
						g_buzzActor.velX = 0;
						g_buzzActor.gravityVel = 0;
						g_buzzActor.velForward = 0;
					}
					else
					{
						AudioManager::PlaySoundEffect(83, &g_buzzActor.transform.pos);

						direction.pos.x = g_grappleTargetPos.pos.x - g_armLaserPos.x;
						direction.pos.y = g_grappleTargetPos.pos.y - g_armLaserPos.y;
						direction.pos.z = g_grappleTargetPos.pos.z - g_armLaserPos.z;

						Renderer::Beam::QueueBeam(34, 30, 400, (Transform*)&g_armLaserPos, &direction, 0x80, 0x60, 0x20);

						direction.pos.y = (g_grappleTargetPos.pos.y - g_buzzActor.transform.pos.y + 5632) >> 3;
						direction.pos.x = (g_grappleTargetPos.pos.x - g_buzzActor.transform.pos.x) >> 3;
						direction.pos.z = (g_grappleTargetPos.pos.z - g_buzzActor.transform.pos.z) >> 3;

						Nu3D::Math::NormalizeToFixedPoint(&direction.pos, &direction.pos);

						if (g_grappleProgress >= 10)
						{
							g_buzzActor.velX = direction.pos.x / 3;
							g_buzzActor.gravityVel = direction.pos.y / 3;
							g_buzzActor.velForward = direction.pos.z / 3;
						}

						g_grappleProgress += Renderer::g_frameDelta;
					}
				}

				return;
			}

			AudioManager::PlaySoundEffect(82, &g_buzzActor.transform.pos);

			if (g_grappleState != 3)
			{
				g_grappleState = 2;
				g_grappleProgress = 0;

				if (Camera::g_cameraState)
					Camera::SnapBehindBuzz(&Camera::g_gameplayCameraState);

				if ((g_buzzActor.transform.angles.yaw & 0x200) != 0)
					Camera::g_gameplayCameraState.orbitYaw = (Camera::g_gameplayCameraState.orbitYaw + 1024) & 0xFFF;
				else
					Camera::g_gameplayCameraState.orbitYaw = (Camera::g_gameplayCameraState.orbitYaw - 1024) & 0xFFF;

				goto LABEL_14;
			}

			if (g_grappleTimer > 0)
				--g_grappleTimer;

			g_buzzActor.actorFlags &= ~4;
			g_grappleState = 0;
		}

		// FUNCTION: TOY2 0x004A5C40 [MATCHED]
		void TickBeamShots()
		{
			int32_t lifeTimer;
			Transform direction;
			Transform originPos;

			BeamShot* beamShot = &g_beamShots[0];
			int32_t index = 4;

			do
			{
				if (beamShot->lifeTimer)
				{
					originPos.pos.x = beamShot->originPos.x;
					originPos.pos.y = beamShot->originPos.y;
					originPos.pos.z = beamShot->originPos.z;

					direction.pos.x = beamShot->headPos.x - originPos.pos.x;
					direction.pos.y = beamShot->headPos.y - originPos.pos.y;
					direction.pos.z = beamShot->headPos.z - originPos.pos.z;

					lifeTimer = beamShot->lifeTimer * 4;

					Renderer::Beam::QueueBeam(
						9,
						beamShot->halfWidth,
						400,
						&originPos,
						&direction,
						(lifeTimer * beamShot->tintB) >> 7,
						(lifeTimer * beamShot->tintG) >> 7,
						(lifeTimer * beamShot->tintR) >> 7);

					int32_t frameDelta = Renderer::g_frameDelta;

					beamShot->lifeTimer -= Renderer::g_frameDelta;

					if (beamShot->lifeTimer <= 0)
						beamShot->lifeTimer = 0;

					beamShot->moveTimer -= frameDelta;

					if (beamShot->moveTimer <= 0)
					{
						beamShot->lifeTimer = 0;
					}
					else
					{
						beamShot->headPos.x += frameDelta * beamShot->velocity.x;
						beamShot->headPos.y += frameDelta * beamShot->velocity.y;
						beamShot->headPos.z += frameDelta * beamShot->velocity.z;
					}
				}

				++beamShot;
				--index;
			} while (index);
		}

		// FUNCTION: TOY2 0x004A62A0
		void TickGadgets()
		{
			int32_t i;

			if (g_rocketBootsDuration)
			{
				if (g_underwaterYLevel && g_buzzActor.transform.pos.y > g_underwaterYLevel && g_buzzActor.gravityVel > -768)
					g_buzzActor.gravityVel += -128 * Renderer::g_frameDelta;

				AudioManager::PlaySoundEffect(64, &g_buzzActor.transform.pos);
				g_rocketBootsDuration -= Renderer::g_frameDelta;

				if (g_rocketBootsDuration <= 0)
				{
					g_rocketBootsDuration = 0;

					for (i = 0; i < 64; ++i)
					{
						if (Nu3D::Particles::g_particleInstances[i].typeId == 47)
							Nu3D::Particles::g_particleInstances[i].lifetime = 1;
					}

					Nu3D::Link::SetScaleFromFixedOffsets(g_rocketBootsPickup->props.linkId, 4096, 4096, 4096);
					g_rocketBootsPickup->pos.y = g_rocketBootsPickupY;
				}
			}

			TickCosmicShield();
			TickBeamShots();
			TickGrapple();
		}
	}
}
