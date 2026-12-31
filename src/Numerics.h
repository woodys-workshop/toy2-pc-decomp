#pragma once

#include "Common.h"

struct Vector3F
{
	float x;
	float y;
	float z;
};

struct Vector3I
{
	int32_t x;
	int32_t y;
	int32_t z;
};

// the PSX SDK's VECTOR, padded to 16 bytes
struct Vector3IPSX : Vector3I
{
	int32_t pad;
};

struct Vector2F
{
	float x;
	float y;
};

struct Vector2I
{
	int32_t x;
	int32_t y;
};

struct Vector3I16
{
	int16_t x;
	int16_t y;
	int16_t z;
};

// the PSX SDK's SVECTOR, the 16 bit version of Vector3IPSX, padded to 8 bytes
struct Vector3I16PSX : Vector3I16
{
	int16_t pad;
};

struct Angles
{
	int16_t pitch;
	int16_t yaw;
};

struct AnglesWithRoll
{
	Angles angles;
	int16_t roll;
	int16_t unkRoll;
};

struct Transform
{
	Vector3I pos;
	Angles angles;
};

struct PointI
{
	int32_t x;
	int32_t y;
};

struct PointI16
{
	int16_t x;
	int16_t y;
};

struct RectF
{
	float left;
	float top;
	float right;
	float bottom;
};

struct Plane
{
	Vector3F normal;
	float distance;
};

struct Matrix3x3I16
{
	int16_t m00;
	int16_t m01;
	int16_t m02;
	int16_t m10;
	int16_t m11;
	int16_t m12;
	int16_t m20;
	int16_t m21;
	int16_t m22;
};

// a rotation with its translation, the same layout as the MATRIX of the PlayStation SDK
struct MatrixTransform
{
	union
	{
		Matrix3x3I16 rotation;
		AnglesWithRoll angles; // some functions write the angles here and then build the rotation over them
	};

	Vector3I translation;
};

STATIC_ASSERT(sizeof(MatrixTransform) == 0x20);

namespace Numerics
{
	extern float* g_trigLUT;
	extern int16_t g_sinCosLUT[4096];

	int32_t RoundUpToPowerOf2(int32_t number);
	void InitTrigLut();
}
