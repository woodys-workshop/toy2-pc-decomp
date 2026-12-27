#pragma once

#include "Common.h"

namespace Toy2
{
	namespace Gadget
	{
		enum PlayerUnlocks
		{
			UNLOCK_SHIELD = 0x1,
			UNLOCK_ROCKET = 0x2,
			UNLOCK_DISC = 0x4,
			UNLOCK_HOVER = 0x8,
			UNLOCK_GRAPPLE = 0x10,
		};

		struct LevelGadget
		{
			uint8_t nodeIdx;
			uint8_t unlockMask;
		};

		extern LevelGadget g_levelGadgets[16];
		extern uint8_t g_shieldUnlockTable[16];
		extern uint8_t g_rocketUnlockTable[80];
		extern uint8_t g_discUnlockTable[20];
		extern uint8_t g_hoverUnlockTable[16];
		extern uint8_t g_grappleUnlockTable[12];
		extern int32_t g_questRewardGiven;
		extern int32_t g_questRewardSoundTimer;
		extern int32_t g_periodicHintSoundTimer;
		extern int32_t g_itemReturnSoundTimer;
		extern int32_t g_nextHintIdx;
		extern int32_t g_rotatingHintSoundTimer;
		extern int32_t g_missingPartNode;

		void InitLevelUnlockGeometry();
		void ApplyUnlockToGeometry(uint8_t* table, int32_t showScale);

		STATIC_ASSERT(sizeof(LevelGadget) == 0x2);
	}
}
