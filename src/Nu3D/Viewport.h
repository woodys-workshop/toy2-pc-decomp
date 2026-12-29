#pragma once

#include "Common.h"
#include "Numerics.h"

#include <directx6/ddraw.h>
#include <directx6/d3d.h>

namespace Nu3D
{
	namespace Viewport
	{
		struct ViewportRect
		{
			float left;
			float top;
			float right;
			float bottom;
		};

		struct ViewportRectAlt
		{
			float top;
			float left;
			float bottom;
			float right;
		};

		struct FustrumInfo
		{
			int32_t fustrumCount; // 0x0
			int32_t unkInt5; // 0x4
			int32_t drawPortalOutlines; // 0x8
			int32_t clipViewport; // 0xC
		};

		struct FrustumData
		{
			Plane nearPlane;
			Plane farPlane;
			Plane leftRightPlane;
			Plane topBottomPlane;
			Plane leftPlane;
			Plane rightPlane;
			Plane topPlane;
			Plane bottomPlane;
			Plane additionalPlanes[24];
		};

		// snapshot of the frustum planes + clip rect, used to restore the view after rendering through a portal
		struct ViewportCache
		{
			FrustumData frustum;
			float clipLeft;
			float clipRight;
			float clipTop;
			float clipBottom;
			int32_t frustumCount;
		};

		extern FustrumInfo g_fustrumInfo;
		extern FrustumData g_frustumData;
		extern ViewportRectAlt g_viewClipRect;

		void Init();
		void Reset();
		void SetViewClipRect();
		void GetViewClipRect(ViewportRect* output);
		void GetClipNormMatrix(D3DMATRIX* out);
		void GetScreenSpaceMatrix(D3DMATRIX* out);
		void SetClipRect(float left, float top, float right, float bottom);
		void CacheViewport(ViewportCache* viewportCache);
		void RestoreViewportCache(ViewportCache* viewportCache);
	}

	namespace Frustum
	{
		int32_t TestSphereAllPlanes(Vector3F* point, float distance);
		int32_t TestSphereAllPlanesAlt(Vector3F* point, float distance);
		int32_t TestSphereDepthPlanes(Vector3F* point, float distance);
	}

	STATIC_ASSERT(sizeof(Viewport::ViewportRect) == 0x10);
	STATIC_ASSERT(sizeof(Viewport::ViewportRectAlt) == 0x10);
	STATIC_ASSERT(sizeof(Viewport::FustrumInfo) == 0x10);
	STATIC_ASSERT(sizeof(Viewport::FrustumData) == 0x200);
	STATIC_ASSERT(sizeof(Viewport::ViewportCache) == 0x214);
}