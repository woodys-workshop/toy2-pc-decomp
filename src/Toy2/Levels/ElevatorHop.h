#pragma once

#include "Common.h"

namespace Toy2
{
	namespace ElevatorHop
	{
		extern int32_t g_unk4F3780[6];
		extern int32_t g_tintBlink;
		extern int32_t g_bossFanSpeed;
		extern int32_t g_unk52FC40;
		extern int32_t g_unk52FC48;
		extern int32_t g_bossState;
		extern int32_t g_hitFlashTimer;
		extern int32_t g_lastBossPhase;

		void InitMouse();
		void Initialize();
		void Interactions();
	}
}
