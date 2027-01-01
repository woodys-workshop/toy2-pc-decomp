#pragma once

#include "Common.h"
#include "Numerics.h"

namespace CharacterLoader
{
	struct BoneTransform
	{
		Vector3I translation;
		uint8_t* normals;
		Vector3I16PSX angles;
		Vector3I16 scale;
		uint8_t hasScale;
		uint8_t track;
		uint8_t* data;
		int32_t unused1;
		int16_t seamMode;
		int16_t seamFlipped;
		uint16_t seamGroups;
		int16_t unused2;
		int32_t unused3;
		int16_t seamGroupBase;
		uint8_t type;
		uint8_t unused4;
		Matrix3I16 viewMatrix;
		int16_t rotation[3][3];
		int16_t unused5;
	};

	// The ellipsoid that hits on a creature are tested against, the .all file of the creature has one for every animation.
	struct CreatureHitVolume
	{
		Vector3I16 offset;
		int16_t recordCount;
		Vector3I16 axisScale;
		int16_t radius;
	};

	// the header of a clip in a .anm file
	struct AnimClip
	{
		int16_t headerSize;
		int16_t unused1;
		int16_t frameCount;
		uint16_t boneCount;
		uint16_t frameStride;
		uint16_t boneOffsetCount;
		uint16_t scaleFlagsSize;
		int16_t anchorBone;
	};

	// the header of a .anm file
	struct AnimFile
	{
		int16_t loaded;
		int16_t clipCount;
		int16_t firstBone;
		int16_t endBone;
		AnimClip* clips[1];
	};

	extern BoneTransform g_boneTransforms[300];
	extern int16_t g_skinBoneCount;
	extern int16_t g_firstNewSkinBone;
	extern int16_t g_vertexGroupCount;
	extern uint8_t* g_charAllDataCache[128];
	extern uint8_t* g_charFileDataCache[128];
	extern int32_t g_singleBoneIndex;
	extern AnimFile* g_creatureAnimFiles[128];
	extern int16_t g_clipHasLongHeader;
	extern int16_t g_clipHeaderSize;
	extern int16_t* g_clipBoneOffsets;
	extern uint8_t* g_clipScaleFlags;

	void Start(int32_t* boneCursor, uint8_t** buffer, uint8_t* creatureList);

	STATIC_ASSERT(sizeof(BoneTransform) == 0x6C);
	STATIC_ASSERT(sizeof(CreatureHitVolume) == 0x10);
	STATIC_ASSERT(sizeof(AnimClip) == 0x10);
	STATIC_ASSERT(sizeof(AnimFile) == 0xC);
}
