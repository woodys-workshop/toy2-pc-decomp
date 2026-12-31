#pragma once

#include "Common.h"
#include "Nu3D/Camera.h"
#include "Nu3D/Particles.h"
#include "Numerics.h"
#include "Toy2/Buzz.h"
#include <windows.h>

namespace Toy2
{
	namespace Camera
	{
		struct GameplayCameraState
		{
			Vector3I pos;
			Vector3I targetPos;
			int32_t followY;
			int32_t smoothedY;
			Angles angles;
			int16_t roll;
			int16_t distance;
			int16_t orbitYaw;
			int16_t smoothedYaw;
			int16_t targetPitch;
			int16_t orbitPitch;
			int16_t unkShort6;
			int16_t collisionFlags;
		};

		struct ScriptedCameraState
		{
			Vector3I pos;
			Vector3I focusPos;
			Vector3I eyePos;
			Vector3I16PSX angles;
			int16_t fadeState;
			int16_t inCutscene;
		};

		extern Nu3D::Camera::ActiveCameraTransform g_activeCameraTransform;
		extern GameplayCameraState g_gameplayCameraState;
		extern int32_t g_cameraState;
		extern int32_t g_freezeBuzz;
		extern int32_t g_cutsceneFrameTimer;
		extern int32_t g_cutsceneTimer;
		extern int32_t g_cameraBlendTimer;
		extern int32_t g_cameraShakeTimer;
		extern Vector3I g_cameraFocusPos;
		extern int32_t g_lockOnActorIdx;
		extern int32_t g_isLockedOn;
		extern int32_t g_unk52AD98;
		extern ScriptedCameraState g_scriptedCameraState;
		extern Nu3D::Particles::ParticleInstance* g_aimMarker;
		extern Nu3D::Particles::ParticleInstance* g_targetMarker;
		extern Vector3I g_cutsceneFocusPos;
		extern Vector3I g_cutsceneEyePos;
		extern int32_t g_unk50A4D0;
		extern int32_t g_unk50A1F0;
		extern int32_t g_cutsceneRecordIdx;
		extern int32_t* g_cutsceneScriptPtr;
		extern int32_t g_unk50A134;
		extern int32_t g_unk50A53C;
		extern int32_t g_unk50A144;
		extern int32_t g_unk50A0CC;
		extern int32_t g_cutsceneFocusIdx;
		extern int32_t g_cutsceneEyeIdx;

		void InitCutsceneCamera(Vector3I* focusPos, Vector3I* pos);
		void BeginScriptedCutsceneAtPoint(Vector3I* target, int32_t duration, int32_t orbitRadius);
		void BeginScriptedCutsceneOnBuzz(int32_t duration);
		void InitGameplayCamera(Toy2::Camera::GameplayCameraState* cameraState, Toy2::BuzzActor* buzzActor);
		void SnapBehindBuzz(Toy2::Camera::GameplayCameraState* cameraState);
		void UpdateActiveTransform();
		int32_t CalculateMaxTurnAngle(int32_t directionButtonState);
		int32_t HandleLedgeClimb(Toy2::BuzzActor* buzzActor);
		void CullActors(Nu3D::Camera::ActiveCameraTransform* cam);
		void UpdateGravityBoots(Toy2::BuzzActor* buzzActor);
		BOOL UpdateRocketBoots(Toy2::BuzzActor* buzzActor, Toy2::Buzz::MovementParams* movement);
		int32_t SweepSegmentVsActors(Transform* startPos, Transform* displacement, int32_t damageMode);

		STATIC_ASSERT(sizeof(GameplayCameraState) == 0x34);
		STATIC_ASSERT(sizeof(ScriptedCameraState) == 0x30);
	}
}
