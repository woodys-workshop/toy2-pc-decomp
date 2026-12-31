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

// the PSX SDK's MATRIX, a 3x3 rotation in 4.12 fixed point and a translation
struct Matrix3I16
{
	int16_t m[3][3];
	int32_t t[3];
};

STATIC_ASSERT(sizeof(Matrix3I16) == 0x20);

namespace Numerics
{
	extern float* g_trigLUT;
	extern int16_t g_sinCosLUT[4096];

	int32_t RoundUpToPowerOf2(int32_t number);
	void InitTrigLut();
}
