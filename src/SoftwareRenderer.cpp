#include "SoftwareRenderer.h"
#include "DrawingDevice.h"
#include "Renderer/Renderer.h"
#include "Nu3D/BmpDataNode.h"
#include "Nu3D/Camera.h"
#include "Nu3D/Math.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace SoftwareRenderer
{
	struct SoftwareVertex
	{
		float x;
		float y;
		float z;
		float preProjectionY;
		uint32_t diffuse;
		int32_t preProjectionXInt;
		float u;
		float v;
	};

	struct SoftwarePolygon
	{
		SoftwareVertex vertices[4];
		uint32_t* texture;
		int32_t count;
		uint32_t flags;
		SoftwarePolygon* next;
		uint32_t unknown90;
		int32_t band;
		uint32_t unknown98;
	};

	STATIC_ASSERT(sizeof(SoftwareVertex) == 0x20);
	STATIC_ASSERT(sizeof(SoftwarePolygon) == 0x9C);

	typedef void (*SpanFunction)(SoftwareVertex*, SoftwareVertex*, uint16_t*, uint32_t*, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t);

	enum EdgeAdvance
	{
		ADVANCE_A,
		ADVANCE_B,
		ADVANCE_BOTH
	};

	struct TextureSnapshot
	{
		uint32_t* texData;
		DDSURFACEDESC2* surfaceDesc;
	};

	STATIC_ASSERT(sizeof(TextureSnapshot) == 8);

	void ClipAndQueuePolygon(SoftwareVertex** vertices, int32_t count, uint32_t* texture, uint32_t flags, int32_t sortLayer);
	void DrawDepthPolygon(SoftwarePolygon* polygon, int32_t unusedCount, uint32_t unusedFlags, uint32_t* unusedTexture, int32_t unusedBand);
	void DrawFIFOPolygon(SoftwarePolygon* polygon, int32_t unusedCount, uint32_t unusedFlags, uint32_t* unusedTexture, int32_t unusedBand);

	// GLOBAL: TOY2 0x004F7400
	PointI g_unk4F7400 = { -32768, -32768 };

	// GLOBAL: TOY2 0x00731F28
	BltCommand g_bltQueue[32];

	// GLOBAL: TOY2 0x00731C00
	int16_t g_bltQueueCount;

	// GLOBAL: TOY2 0x0087E50C
	uint8_t g_unk87E50C[16384];

	// GLOBAL: TOY2 0x00559C40
	int32_t g_unk559C40 = -1;

	// GLOBAL: TOY2 0x00839280
	int32_t g_unk839280 = -1;

	// GLOBAL: TOY2 0x00504D34
	void* g_unk504D34 = g_unk87E50C;

	// GLOBAL: TOY2 0x00839278
	int32_t g_unk839278;

	// GLOBAL: TOY2 0x00731CBC
	uint32_t g_unk731CBC;

	// GLOBAL: TOY2 0x00500A1C
	int32_t g_unk500A1C = 0xFFFFFFFF;

	// GLOBAL: TOY2 0x00830C60
	int32_t g_unk830C60;

	// GLOBAL: TOY2 0x00E4D950
	int32_t g_sortLayer;

	// GLOBAL: TOY2 0x009F6008
	int32_t g_drawing2DSprite;

	// GLOBAL: TOY2 0x00A4CC74
	int32_t g_levelFileIndex;

	// GLOBAL: TOY2 0x009F5FF4
	Nu3D::Viewport::ViewportRect* g_viewportRect;

	// GLOBAL: TOY2 0x00E4D960
	uint32_t g_softwareClearColor;

	// GLOBAL: TOY2 0x005088D4
	int32_t g_topOffset = -1;

	// GLOBAL: TOY2 0x005088D8
	int32_t g_bottomOffset = -1;

	// GLOBAL: TOY2 0x005088DC
	int32_t g_leftOffset = -1;

	// GLOBAL: TOY2 0x005088E0
	int32_t g_rightOffset = -1;

	// GLOBAL: TOY2 0x00DE20B4
	int32_t g_surfaceWidth;

	// GLOBAL: TOY2 0x00E4D7B0
	int32_t g_surfaceHeight;

	// GLOBAL: TOY2 0x00E4D7A0
	int32_t g_surfacePitch;

	// GLOBAL: TOY2 0x00DE20AC
	int32_t g_pixelMode;

	// GLOBAL: TOY2 0x00A4CC6C
	int32_t g_zoomLevel;

	// GLOBAL: TOY2 0x00E4D7BC
	int32_t g_zoomedWidth;

	// GLOBAL: TOY2 0x00B7FBB4
	int32_t g_zoomedHeight;

	// GLOBAL: TOY2 0x00DE20A4
	int32_t g_clipLeft;

	// GLOBAL: TOY2 0x00DBB088
	int32_t g_clipRight;

	// GLOBAL: TOY2 0x00B7FBBC
	int32_t g_clipTop;

	// GLOBAL: TOY2 0x00DE20B8
	int32_t g_clipBottom;

	// GLOBAL: TOY2 0x00DBB084
	float g_viewOffsetX;

	// GLOBAL: TOY2 0x00DE20B0
	float g_viewOffsetY;

	// GLOBAL: TOY2 0x00DFF580
	float g_viewScaleX;

	// GLOBAL: TOY2 0x00B626BC
	float g_viewScaleY;

	// GLOBAL: TOY2 0x00E4D7A8
	float g_zoomScaleX;

	// GLOBAL: TOY2 0x00B7FBA4
	float g_zoomScaleY;

	// GLOBAL: TOY2 0x00A4CC84
	uint8_t* g_frameBuffer;

	// GLOBAL: TOY2 0x00E4D7B4
	uint8_t* g_primarySurfacePixels;

	// GLOBAL: TOY2 0x00A4CC78
	uint16_t* g_colourScaleTables;

	// GLOBAL: TOY2 0x00E4D7AC
	uint16_t* g_blueScaleTable;

	// GLOBAL: TOY2 0x00DBB08C
	uint16_t* g_greenScaleTable;

	// GLOBAL: TOY2 0x00B7FBC0
	uint16_t* g_redScaleTable;

	// GLOBAL: TOY2 0x00E4D7B8
	uint16_t* g_channelScaleTable;

	// GLOBAL: TOY2 0x00882910
	int32_t g_bitsPerPixel;

	// GLOBAL: TOY2 0x00884014
	D3DMATRIX* g_viewTransform;

	// GLOBAL: TOY2 0x00884018
	D3DMATRIX* g_projectionTransform;

	// GLOBAL: TOY2 0x008F7E90
	SortedTriangle g_sortedTriPool[3000];

	// GLOBAL: TOY2 0x0095B860
	SortedTriangle* g_depthBuckets[1024];

	// GLOBAL: TOY2 0x009F6010
	int32_t g_sortedTrianglesDisabled;

	// GLOBAL: TOY2 0x00508728
	int32_t g_instanceCounter = 3000;

	// GLOBAL: TOY2 0x00DBB090
	float g_cameraFarZ;

	// GLOBAL: TOY2 0x00DBB080
	float g_cameraNearZ;

	// GLOBAL: TOY2 0x00B626AC
	uint32_t g_vertexAlpha;

	// GLOBAL: TOY2 0x00B626B0
	SpanFunction g_selectedSpan;

	// GLOBAL: TOY2 0x00B626B8
	uint32_t g_vertexAlphaComplement;

	// GLOBAL: TOY2 0x00B626C0
	uint32_t g_unkB626C0;

	// GLOBAL: TOY2 0x00B626E0
	SoftwarePolygon* g_polygonHeads[30000];

	// GLOBAL: TOY2 0x00B7FBA0
	int32_t g_samplingBand;

	// GLOBAL: TOY2 0x00B7FBA8
	float g_nearDistance;

	// GLOBAL: TOY2 0x00B7FBB0
	float g_sortDepth;

	// GLOBAL: TOY2 0x00B7FBB8
	uint32_t g_unkB7FBB8;

	// GLOBAL: TOY2 0x00B7FBE0
	SoftwarePolygon g_depthPolygons[15000];

	// GLOBAL: TOY2 0x00DBB094
	int32_t g_depthPolygonCount;

	// GLOBAL: TOY2 0x00DBB0A0
	SoftwarePolygon g_fifoPolygons[1024];

	// GLOBAL: TOY2 0x00DE20A0
	float g_farDistance;

	// GLOBAL: TOY2 0x00DE20A8
	int32_t g_fifoPolygonCount;

	// GLOBAL: TOY2 0x00A4CC80
	int32_t g_queuePhase;

	// GLOBAL: TOY2 0x00A4CC70
	float g_depthClipZ;

	// GLOBAL: TOY2 0x005088E4
	int32_t g_nearLayerOffsets[16] = { 0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240 };

	// GLOBAL: TOY2 0x00508924
	int32_t g_farLayerOffsets[16] = { 0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 48, 52, 56, 60 };

	// GLOBAL: TOY2 0x00508964
	int32_t g_clipCacheLeft = -1;

	// GLOBAL: TOY2 0x00508968
	int32_t g_clipCacheTop = -1;

	// GLOBAL: TOY2 0x0050896C
	int32_t g_clipCacheRight = -1;

	// GLOBAL: TOY2 0x00508970
	int32_t g_clipCacheBottom = -1;

	// GLOBAL: TOY2 0x00DFF5A0
	SoftwareVertex g_transformedVertices[10000];

	STATIC_ASSERT(sizeof(g_depthPolygons) == 0x23B4A0);
	STATIC_ASSERT(sizeof(g_fifoPolygons) == 0x27000);
	STATIC_ASSERT(sizeof(g_polygonHeads) == 0x1D4C0);
	STATIC_ASSERT(sizeof(g_transformedVertices) == 0x4E200);

	// FUNCTION: TOY2 0x004B5E40 [MATCHED]
	void SubmitSortedTriangle(
		int32_t renderFlags,
		Renderer::RenderEntry* renderEntry,
		int32_t textureIdx,
		Nu3D::VertexTL* vertex1,
		Nu3D::VertexTL* vertex2,
		Nu3D::VertexTL* vertex3)
	{
		do
		{
			if (g_sortedTrianglesDisabled || ! g_instanceCounter)
				break;

			SortedTriangle* triangle = &g_sortedTriPool[--g_instanceCounter];

			triangle->renderFlags = renderFlags;
			triangle->renderEntry = renderEntry;
			triangle->textureIdx = textureIdx;

			memcpy(&triangle->vertices[0], vertex1, sizeof(Nu3D::VertexTL));
			memcpy(&triangle->vertices[1], vertex2, sizeof(Nu3D::VertexTL));

			double z = triangle->vertices[1].position.z;

			memcpy(&triangle->vertices[2], vertex3, sizeof(Nu3D::VertexTL));

			// the nearest depth of the 3 vertices (depths are 0.0 - 1.0 here)
			double lowestZ;
			float nearestZ;

			if (z < triangle->vertices[2].position.z)
				lowestZ = triangle->vertices[1].position.z;
			else
				lowestZ = triangle->vertices[2].position.z;

			if (triangle->vertices[0].position.z < lowestZ)
			{
				nearestZ = triangle->vertices[0].position.z;
			}
			else
			{
				double innerZ = triangle->vertices[1].position.z;

				if (innerZ < triangle->vertices[2].position.z)
					nearestZ = triangle->vertices[1].position.z;
				else
					nearestZ = triangle->vertices[2].position.z;
			}

			float sortKey = nearestZ * 1023.0f;
			triangle->sortKey = sortKey;

			int32_t bucket = (int32_t)sortKey & 0x3FF;
			SortedTriangle* previous = 0;

			// every bucket is kept sorted, furthest (highest key) first
			SortedTriangle* current = g_depthBuckets[bucket];

			while (current && current->sortKey > sortKey)
			{
				previous = current;
				current = current->next;
			}

			if (previous)
			{
				previous->next = triangle;
				triangle->next = current;
			}
			else
			{
				g_depthBuckets[bucket] = triangle;
				triangle->next = current;
			}
		} while (0);
	}

	// FUNCTION: TOY2 0x004B5FB0
	HRESULT SubmitTriangleList(int32_t renderFlags, LPDIRECT3DVERTEXBUFFER buffer, Renderer::RenderEntry* renderEntry, uint16_t* indices, int32_t vertexCount)
	{
		LPVOID data;

		HRESULT result = DrawingAPI::LockVertexBuffer(buffer, 0x801, &data, 0);

		if (result)
			return result;

		if (vertexCount)
		{
			uint16_t* triangleIndices = indices + vertexCount;
			// last triangle first
			do
			{
				triangleIndices -= 3;
				vertexCount -= 3;
				Nu3D::VertexTL* vertices = (Nu3D::VertexTL*)data;
				SubmitSortedTriangle(renderFlags, renderEntry, 0, &vertices[triangleIndices[0]], &vertices[triangleIndices[1]], &vertices[triangleIndices[2]]);
			} while (vertexCount);
		}

		return DrawingAPI::UnlockVertexBuffer(buffer);
	}

	// FUNCTION: TOY2 0x004B6040
	HRESULT SubmitTriangleStrip(int32_t renderFlags, LPDIRECT3DVERTEXBUFFER buffer, Renderer::RenderEntry* renderEntry, uint16_t* indices, int32_t vertexCount)
	{
		LPVOID data;

		HRESULT result = DrawingAPI::LockVertexBuffer(buffer, 0x801, &data, 0);

		if (result)
			return result;

		Nu3D::VertexTL* vertices = (Nu3D::VertexTL*)data;

		int32_t index1 = indices[1];
		int32_t index2 = indices[2];
		uint16_t* nextIndex = indices + 3;
		int32_t remaining = vertexCount - 3;

		SubmitSortedTriangle(renderFlags, renderEntry, 0, &vertices[indices[0]], &vertices[index1], &vertices[index2]);

		if (vertexCount != 3)
		{
			do
			{
				int32_t previous = index1;
				index1 = index2;
				--remaining;
				index2 = *nextIndex++;

				// strips alternate their winding order, so every second triangle is flipped
				if ((remaining & 1) != 0)
					SubmitSortedTriangle(renderFlags, renderEntry, 0, &vertices[previous], &vertices[index1], &vertices[index2]);
				else
					SubmitSortedTriangle(renderFlags, renderEntry, 0, &vertices[index2], &vertices[index1], &vertices[previous]);
			} while (remaining);
		}

		return DrawingAPI::UnlockVertexBuffer(buffer);
	}

	// STUB: TOY2 0x00452130
	void SwapRenderBuffer() {}

	// FUNCTION: TOY2 0x004C20E0
	void SetLevelFileIndex(int32_t index) { g_levelFileIndex = index; }

	// FUNCTION: TOY2 0x004C1C40 [MATCHED]
	void InitialiseColourScaleTables()
	{
		g_colourScaleTables = (uint16_t*)malloc(0x80000);
		g_blueScaleTable = g_colourScaleTables;
		g_greenScaleTable = g_blueScaleTable + 65536;
		g_redScaleTable = g_greenScaleTable + 65536;
		g_channelScaleTable = g_redScaleTable + 65536;

		int32_t index = 0;
		int32_t row;

		if (! g_pixelMode)
		{
			for (row = 0; row < 256; ++row)
			{
				for (int32_t column = 0; column < 256; ++column)
				{
					uint32_t product = row * column;

					if (product > 0xFFFF)
						product = 0xFFFF;

					g_blueScaleTable[index++] = (uint16_t)((product >> 11) & 0x1F);
				}
			}

			index = 0;

			for (row = 0; row < 256; ++row)
			{
				for (int32_t column = 0; column < 256; ++column)
				{
					uint32_t product = row * column;

					if (product > 0xFFFF)
						product = 0xFFFF;

					g_greenScaleTable[index++] = (uint16_t)((product >> 6) & 0x3E0);
				}
			}

			index = 0;

			for (row = 0; row < 256; ++row)
			{
				for (int32_t column = 0; column < 256; ++column)
				{
					uint32_t product = row * column;

					if (product > 0xFFFF)
						product = 0xFFFF;

					g_redScaleTable[index++] = (uint16_t)((product >> 1) & 0x7C00);
				}
			}

			index = 0;

			for (row = 0; row < 256; ++row)
			{
				for (int32_t column = 0; column < 256; ++column)
				{
					uint32_t product = row * column;

					if (product > 0xFFFF)
						product = 0xFFFF;

					g_channelScaleTable[index++] = (uint16_t)((product >> 11) & 0x1F);
				}
			}
		}
		else
		{
			index = 0;

			for (int32_t row = 0; row < 256; ++row)
			{
				for (int32_t column = 0; column < 256; ++column)
				{
					uint32_t product = row * column;

					if (product > 0xFFFF)
						product = 0xFFFF;

					g_blueScaleTable[index++] = (uint16_t)((product >> 11) & 0x1F);
				}
			}

			index = 0;

			for (row = 0; row < 256; ++row)
			{
				for (int32_t column = 0; column < 256; ++column)
				{
					uint32_t product = row * column;

					if (product > 0xFFFF)
						product = 0xFFFF;

					g_greenScaleTable[index++] = (uint16_t)((product >> 5) & 0x7C0);
				}
			}

			index = 0;

			for (row = 0; row < 256; ++row)
			{
				for (int32_t column = 0; column < 256; ++column)
				{
					uint32_t product = row * column;

					if (product > 0xFFFF)
						product = 0xFFFF;

					g_redScaleTable[index++] = (uint16_t)(product & 0xF800);
				}
			}

			index = 0;

			for (row = 0; row < 256; ++row)
			{
				for (int32_t column = 0; column < 256; ++column)
				{
					uint32_t product = row * column;

					if (product > 0xFFFF)
						product = 0xFFFF;

					g_channelScaleTable[index++] = (uint16_t)((product >> 11) & 0x1F);
				}
			}
		}
	}

	// FUNCTION: TOY2 0x004C1E70 [MATCHED]
	void CommitZoom()
	{
		g_viewOffsetX = (float)g_leftOffset;
		g_viewOffsetY = (float)g_topOffset;
		g_viewScaleX = (float)((g_rightOffset - g_leftOffset + 1) * (1.0 / 320.0));
		g_viewScaleY = (float)((g_bottomOffset - g_topOffset + 1) * (1.0 / 220.0));
		g_zoomScaleX = (float)g_zoomedWidth / (float)g_surfaceWidth;
		g_zoomScaleY = (float)g_zoomedHeight / (float)g_surfaceHeight;
	}

	// FUNCTION: TOY2 0x004BCE00 [MATCHED]
	void InitialisePrimarySurface()
	{
		DDSURFACEDESC2 surfaceDesc;
		surfaceDesc.dwSize = sizeof(surfaceDesc);
		DrawingDevice::LockPrimarySurface(&surfaceDesc);

		g_primarySurfacePixels = (uint8_t*)surfaceDesc.lpSurface;

		int32_t top = 0;
		int32_t bottom = surfaceDesc.dwHeight - 1;
		int32_t left = 0;
		int32_t right = surfaceDesc.dwWidth - 1;

		g_surfacePitch = surfaceDesc.lPitch;
		g_surfaceWidth = surfaceDesc.dwWidth;
		g_surfaceHeight = surfaceDesc.dwHeight;

		if (bottom == 199)
		{
			left = 14;
			right = 306;
			g_zoomedWidth = 292;
		}

		if (surfaceDesc.ddpfPixelFormat.dwRGBBitCount == 16)
			g_pixelMode = surfaceDesc.ddpfPixelFormat.dwGBitMask != 0x3E0;
		else if (surfaceDesc.ddpfPixelFormat.dwBBitMask == 0xFF)
			g_pixelMode = 2;
		else if (surfaceDesc.ddpfPixelFormat.dwRBitMask == 0xFF)
			g_pixelMode = 3;

		DrawingDevice::UnlockPrimarySurface();

		g_clipTop = top;
		g_clipBottom = bottom;
		g_clipLeft = left;
		g_clipRight = right;
		g_topOffset = top;
		g_leftOffset = left;
		g_bottomOffset = bottom;
		g_rightOffset = right;
		g_zoomedWidth = g_surfaceWidth;
		g_zoomedHeight = g_surfaceHeight;
		CommitZoom();

		g_zoomLevel = 0;

		if (g_frameBuffer)
		{
			free(g_frameBuffer);
			g_frameBuffer = 0;
		}

		if (g_colourScaleTables)
			free(g_colourScaleTables);

		g_frameBuffer = (uint8_t*)malloc(surfaceDesc.dwHeight * surfaceDesc.lPitch);
		InitialiseColourScaleTables();
	}

	// FUNCTION: TOY2 0x004C1E60 [MATCHED]
	void InitialisePrimarySurface_T() { InitialisePrimarySurface(); }

	// STUB: TOY2 0x0047D0F0
	void Destroy() {}

	// FUNCTION: TOY2 0x004C1FC0 [MATCHED]
	void ZoomOut()
	{
		if (g_zoomLevel >= 10)
		{
			g_zoomLevel = 10;
			return;
		}

		++g_zoomLevel;
		g_zoomedWidth -= 16;
		g_zoomedHeight -= 12;
		g_leftOffset += 8;
		g_rightOffset -= 8;
		g_topOffset += 6;
		g_bottomOffset -= 6;
		g_clipLeft += 8;
		g_clipRight -= 8;
		g_clipTop += 6;
		g_clipBottom -= 6;
		CommitZoom();
	}

	// FUNCTION: TOY2 0x004C1F00 [MATCHED]
	void ZoomIn()
	{
		if (g_zoomLevel <= 0)
		{
			g_zoomLevel = 0;
			return;
		}

		--g_zoomLevel;
		g_zoomedWidth += 16;
		g_zoomedHeight += 12;
		g_leftOffset -= 8;
		g_rightOffset += 8;
		g_topOffset -= 6;
		g_bottomOffset += 6;
		g_clipLeft -= 8;
		g_clipRight += 8;
		g_clipTop -= 6;
		g_clipBottom += 6;
		CommitZoom();
	}

	// FUNCTION: TOY2 0x004C1790 [MATCHED]
	void FlushDepthQueue()
	{
		DrawDepthQueue();
		ResetPolygonQueues();
	}

	// FUNCTION: TOY2 0x004C17A0 [MATCHED]
	void FlushFIFOQueue()
	{
		DrawFIFOQueue();
		ResetPolygonQueues();
	}

	// FUNCTION: TOY2 0x004C17B0
	void PresentFrame()
	{
		DDSURFACEDESC2 surfaceDesc;
		surfaceDesc.dwSize = sizeof(surfaceDesc);

		if (g_frameBuffer)
		{
			DrawingDevice::LockPrimarySurface(&surfaceDesc);

			uint8_t* sourceRow = g_frameBuffer;
			uint32_t* border = (uint32_t*)sourceRow;
			uint32_t pairs = (uint32_t)g_surfaceWidth >> 1;
			do
			{
				*border++ = 0;
			} while (--pairs);

			uint32_t rows = g_surfaceHeight - 1;
			uint32_t pitch = g_surfacePitch;
			uint32_t rightBorderBytes = (g_surfaceWidth - 1) * 2;
			do
			{
				*(uint16_t*)sourceRow = 0;
				*(uint16_t*)(sourceRow + rightBorderBytes) = 0;
				sourceRow += pitch;
			} while (--rows);

			border = (uint32_t*)sourceRow;
			pairs = (uint32_t)g_surfaceWidth >> 1;
			do
			{
				*border++ = 0;
			} while (--pairs);

			uint32_t pairsPerRow = (uint32_t)(g_rightOffset - g_leftOffset + 1) >> 1;
			uint32_t leftBytes = g_leftOffset * 2;
			uint32_t firstRow = g_topOffset;
			uint32_t offset = g_surfacePitch * firstRow + leftBytes;
			rows = g_bottomOffset - firstRow + 1;
			uint8_t* destinationRow = g_primarySurfacePixels + offset;
			sourceRow = g_frameBuffer + offset;
			do
			{
				uint32_t* source = (uint32_t*)sourceRow;
				uint32_t* destination = (uint32_t*)destinationRow;
				uint32_t clearColour = g_softwareClearColor;
				pairs = pairsPerRow;
				do
				{
					*destination++ = *source;
					*source++ = clearColour;
				} while (--pairs);
				pitch = g_surfacePitch;
				destinationRow += pitch;
				sourceRow += pitch;
			} while (--rows);

			destinationRow = g_primarySurfacePixels;
			sourceRow = g_frameBuffer;
			rows = g_topOffset;
			if (rows)
			{
				do
				{
					uint32_t* source = (uint32_t*)sourceRow;
					uint32_t* destination = (uint32_t*)destinationRow;
					pairs = (uint32_t)g_surfaceWidth >> 1;
					do
					{
						*destination++ = *source;
						*source++ = 0x00100010;
					} while (--pairs);
					pitch = g_surfacePitch;
					destinationRow += pitch;
					sourceRow += pitch;
				} while (--rows);

				destinationRow = g_primarySurfacePixels;
				sourceRow = g_frameBuffer;
				offset = (g_bottomOffset + 1) * g_surfacePitch;
				destinationRow += offset;
				sourceRow += offset;
				rows = g_topOffset;
				do
				{
					uint32_t* source = (uint32_t*)sourceRow;
					uint32_t* destination = (uint32_t*)destinationRow;
					pairs = (uint32_t)g_surfaceWidth >> 1;
					do
					{
						*destination++ = *source;
						*source++ = 0x00100010;
					} while (--pairs);
					pitch = g_surfacePitch;
					destinationRow += pitch;
					sourceRow += pitch;
				} while (--rows);
			}

			firstRow = g_topOffset;
			offset = g_surfacePitch * firstRow;
			destinationRow = g_primarySurfacePixels + offset;
			sourceRow = g_frameBuffer + offset;
			uint32_t leftOffset = g_leftOffset;
			if (leftOffset)
			{
				pairsPerRow = leftOffset >> 1;

				uint32_t rightCopyOffsetBytes = g_rightOffset * 2;
				rows = g_bottomOffset - g_topOffset + 1;
				do
				{
					uint32_t* leftSource = (uint32_t*)sourceRow;
					uint32_t* leftDestination = (uint32_t*)destinationRow;
					uint32_t* rightSource = (uint32_t*)(sourceRow + rightCopyOffsetBytes);
					uint32_t* rightDestination = (uint32_t*)(destinationRow + rightCopyOffsetBytes);
					pairs = pairsPerRow;
					do
					{
						*leftDestination++ = *leftSource;
						*leftSource++ = 0x00100010;
						*rightDestination++ = *rightSource;
						*rightSource++ = 0x00100010;
					} while (--pairs);
					pitch = g_surfacePitch;
					destinationRow += pitch;
					sourceRow += pitch;
				} while (--rows);
			}

			DrawingDevice::UnlockPrimarySurface();
		}
	}

	// STUB: TOY2 0x00490410
	void UnkFunc67(int32_t param1, int32_t param2) {}

	// STUB: TOY2 0x0048FB70
	void UnkFunc2() {}

	// STUB: TOY2 0x00490290
	int16_t UnkFunc3() { return 0; }

	// FUNCTION: TOY2 0x004BCBE0 [MATCHED]
	void DrawFIFOQueue()
	{
		SoftwarePolygon* polygon = g_fifoPolygons;
		for (int32_t index = 0; index < g_fifoPolygonCount; ++index)
		{
			DrawFIFOPolygon(polygon, polygon->count, polygon->flags, polygon->texture, polygon->band);
			++polygon;
		}
		g_queuePhase = 0;
	}

	// FUNCTION: TOY2 0x004BCC40 [MATCHED]
	void ResetPolygonQueues()
	{
		if (g_queuePhase == 0)
		{
			memset(g_polygonHeads, 0, sizeof(g_polygonHeads));
			g_depthPolygonCount = 0;
			g_fifoPolygonCount = 0;
		}
	}

	// FUNCTION: TOY2 0x004BCB60 [MATCHED]
	void DrawDepthQueue()
	{
		if (g_queuePhase == 1)
		{
			for (int32_t bucket = 29999; bucket >= 0; --bucket)
			{
				SoftwarePolygon* polygon = g_polygonHeads[bucket];
				while (polygon)
				{
					DrawDepthPolygon(polygon, polygon->count, polygon->flags, polygon->texture, polygon->band);
					polygon = polygon->next;
				}
			}
		}

		g_unkB7FBB8 = 0;
		g_unkB626C0 = 0;
		++g_queuePhase;
	}

	// STUB: TOY2 0x00470C70
	void UnkFunc7() {}

	// FUNCTION: TOY2 0x004C1C20
	void SetCameraNearFarZ(float cameraNearZ, float cameraFarZ)
	{
		g_cameraNearZ = cameraNearZ;
		g_cameraFarZ = cameraFarZ;
	}

	// STUB: TOY2 0x0040BAE0
	int32_t ClearRenderSurfaces() { return 0; }

	// STUB: TOY2 0x0040CD80
	int32_t ShowBackBuffer() { return 0; }

	// STUB: TOY2 0x004319E0
	void UnkFunc11() {}

	// STUB: TOY2 0x00454D30
	int32_t UnkRenderAPI5(int32_t* a1) { return 0; }

	// STUB: TOY2 0x004560E0
	int32_t UnkRenderAPI6(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00457440
	int32_t UnkRenderAPI7(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00458770
	int32_t UnkRenderAPI8(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00459AB0
	uint32_t* UnkRenderAPI10(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0045A5C0
	uint32_t* UnkRenderAPI11(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0045B0B0
	uint32_t* UnkRenderAPI12(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0045BBC0
	int32_t UnkRenderAPI9(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0045C6B0
	uint32_t* UnkRenderAPI4(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0045D110
	uint32_t* UnkRenderAPI3(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0045DB80
	int32_t UnkRenderAPI1(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0045E390
	int32_t UnkRenderAPI13(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00461D20
	int32_t UnkRenderAPI14(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00463090
	int32_t UnkRenderAPI21(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00463B80
	uint32_t* UnkRenderAPI22(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00464690
	uint32_t* UnkRenderAPI23(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00465180
	uint32_t* UnkRenderAPI24(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00467080
	int32_t UnkRenderAPI17(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00468430
	uint32_t* UnkRenderAPI16(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00468E90
	uint32_t* UnkRenderAPI15(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00469900
	int32_t UnkRenderAPI18(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0046AC60
	int32_t UnkRenderAPI19(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0046BF90
	int32_t UnkRenderAPI20(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0046D2C0
	int32_t UnkRenderAPI2(int32_t* a1, int32_t* a2, int32_t* a3, int32_t* a4, int32_t a5) { return 0; }

	// STUB: TOY2 0x0046D7B0
	int32_t UnkRenderAPI25(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00470BF0
	void SetPaletteOnAPI() {}

	// STUB: TOY2 0x00470D00
	void UnkFunc9(int32_t a1) {}

	// STUB: TOY2 0x00470D60
	int32_t UnkFunc10() { return 0; }

	// STUB: TOY2 0x00470FB0
	char* UnkFunc15() { return 0; }

	// STUB: TOY2 0x004710C0
	void UnkFunc12(uint8_t* a1, int32_t a2) {}

	// STUB: TOY2 0x00471190
	char* UnkFunc13() { return 0; }

	// STUB: TOY2 0x00471250
	char* UnkFunc14() { return 0; }

	// STUB: TOY2 0x00471300
	void SetNewPalette(int32_t a1, int32_t a2) {}

	// STUB: TOY2 0x00471520
	int32_t UnkRenderAPI26(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00471B30
	int32_t UnkRenderAPI30(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00472E70
	int32_t UnkRenderAPI31(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00474190
	int32_t UnkRenderAPI32(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00474C80
	int32_t UnkRenderAPI33(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00476340
	int32_t UnkRenderAPI29(int32_t* a1) { return 0; }

	// STUB: TOY2 0x00476D00
	int32_t UnkRenderAPI28(int32_t* a1) { return 0; }

	// STUB: TOY2 0x004776C0
	int32_t UnkRenderAPI27(int32_t* a1, int32_t* a2, int32_t* a3, int32_t* a4, int32_t a5) { return 0; }

	// STUB: TOY2 0x00477EB0
	int32_t UnkRenderAPI34(int32_t* a1) { return 0; }

	// STUB: TOY2 0x0047C800
	void UnkFunc4() {}

	// STUB: TOY2 0x0047C870
	void UnlockBackBuffer() {}

	// STUB: TOY2 0x0047C8B0
	int32_t UnkFunc1() { return 0; }

	// STUB: TOY2 0x0047D120
	void UnkFunc5() {}

	// STUB: TOY2 0x0047D210
	void UnkFunc8() {}

	// STUB: TOY2 0x0047D540
	int32_t UnkFunc6(uint32_t* a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5) { return 0; }

	// STUB: TOY2 0x0047D650
	void UnkFunc66(SoftwareRenderer::UnkSoft2* a1, int32_t a2) {}

	// FUNCTION: TOY2 0x004AC1F0 [MATCHED]
	int32_t GetCurrentTexture(TextureSnapshot* texture)
	{
		Nu3D::BmpDataNode* bmpDataNode = Nu3D::g_currentBmpDataNode;
		if (bmpDataNode)
		{
			texture->texData = bmpDataNode->texData;
			texture->surfaceDesc = &bmpDataNode->surfaceDesc;
			return 0;
		}

		return 1;
	}

	// FUNCTION: TOY2 0x004B2B80 [MATCHED]
	int32_t GetStrideFromFVF(int32_t fvf)
	{
		switch (fvf)
		{
			case D3DFVF_0x152:
				return 36;
			case D3DFVF_VERTEX:
			case D3DFVF_0x1C4:
				return 32;
			default:
				return 0;
		}
	}

	// FUNCTION: TOY2 0x004B6140
	void SubmitTriangleStripRaw(int32_t renderFlags, LPVOID vertexData, Renderer::RenderEntry* renderEntry, uint16_t* indices, int32_t vertexCount)
	{
		Nu3D::VertexTL* vertices = (Nu3D::VertexTL*)vertexData;

		int32_t index1 = indices[1];
		int32_t index2 = indices[2];
		int32_t remaining = vertexCount - 3;
		uint16_t* nextIndex = indices + 3;

		SubmitSortedTriangle(renderFlags, renderEntry, 0, &vertices[indices[0]], &vertices[index1], &vertices[index2]);

		while (remaining)
		{
			int32_t previous = index1;

			index1 = index2;
			index2 = *nextIndex++;

			// strips alternate their winding order, so every second triangle is flipped
			if ((--remaining & 1) != 0)
				SubmitSortedTriangle(renderFlags, renderEntry, 0, &vertices[previous], &vertices[index1], &vertices[index2]);
			else
				SubmitSortedTriangle(renderFlags, renderEntry, 0, &vertices[index2], &vertices[index1], &vertices[previous]);
		}
	}

	// FUNCTION: TOY2 0x004B6220
	HRESULT SubmitQuad(int32_t renderFlags, int32_t texIndex, LPDIRECT3DVERTEXBUFFER buffer, uint16_t* indices)
	{
		LPVOID data;

		HRESULT result = DrawingAPI::LockVertexBuffer(buffer, 0x801, &data, 0);

		if (! result)
		{
			Nu3D::VertexTL* vertices = (Nu3D::VertexTL*)data;

			SubmitSortedTriangle(renderFlags, 0, texIndex, &vertices[indices[0]], &vertices[indices[1]], &vertices[indices[2]]);
			SubmitSortedTriangle(renderFlags, 0, texIndex, &vertices[2], &vertices[indices[1]], &vertices[indices[3]]);

			return DrawingAPI::UnlockVertexBuffer(buffer);
		}

		return result;
	}

	// FUNCTION: TOY2 0x004BC430 [MATCHED]
	void GetRenderDistance(float* nearDistance, float* farDistance)
	{
		if (nearDistance)
			*nearDistance = (float)sqrt(Renderer::g_nearRenderDistance);

		if (farDistance)
			*farDistance = (float)sqrt(Renderer::g_farRenderDistance);
	}

	// FUNCTION: TOY2 0x004BC900 [MATCHED]
	void UnpackColourToFloatRGB(uint32_t colour, float* red, float* green, float* blue, uint32_t* alphaBits)
	{
		*red = (float)(((colour >> 16) & 0xFF) * (1.0 / 255.0));
		*green = (float)(((colour >> 8) & 0xFF) * (1.0 / 255.0));
		*blue = (float)((colour & 0xFF) * (1.0 / 255.0));
		*alphaBits = colour & 0xFF000000;
	}

	// FUNCTION: TOY2 0x004BC980 [MATCHED]
	void QueueDepthPolygon(SoftwareVertex** vertices, int32_t count, uint32_t* texture, uint32_t flags, int32_t sortLayer)
	{
		if (g_depthPolygonCount >= 15000)
			return;
		int32_t depth;
		if (g_drawing2DSprite == 1)
		{
			depth = 2 - (int32_t)(g_sortDepth * -25000.0f);
			if (! (g_samplingBand & 1))
				depth += g_nearLayerOffsets[sortLayer] * 3;
			else
				depth += g_farLayerOffsets[sortLayer] * 3 + 1100;
		}
		else
		{
			depth = (int32_t)g_sortDepth;
			if (! (g_samplingBand & 1))
				depth += g_nearLayerOffsets[sortLayer] * 3;
			else
				depth += g_farLayerOffsets[sortLayer] * 3 + 1100;
		}
		if (depth >= 30000)
			return;
		SoftwarePolygon* polygon = &g_depthPolygons[g_depthPolygonCount++];
		SoftwareVertex* vertex = polygon->vertices;
		*vertex++ = **vertices++;
		*vertex++ = **vertices++;
		*vertex++ = **vertices++;
		if (count == 4)
			*vertex = **vertices;
		polygon->count = count;
		polygon->texture = texture;
		polygon->flags = flags;
		polygon->next = g_polygonHeads[depth];
		g_polygonHeads[depth] = polygon;
		polygon->band = g_samplingBand;
	}

	// FUNCTION: TOY2 0x004BCAD0 [MATCHED]
	void QueueFIFOPolygon(SoftwareVertex** vertices, int32_t count, uint32_t* texture, uint32_t flags)
	{
		if (g_fifoPolygonCount >= 1024)
			return;
		SoftwarePolygon* polygon = &g_fifoPolygons[g_fifoPolygonCount++];
		SoftwareVertex* vertex = polygon->vertices;
		*vertex++ = **vertices++;
		*vertex++ = **vertices++;
		*vertex++ = **vertices++;
		if (count == 4)
			*vertex = **vertices;
		polygon->count = count;
		polygon->texture = texture;
		polygon->flags = flags;
	}

	// FUNCTION: TOY2 0x004BCC70 [MATCHED]
	void SetClipBounds(int32_t left, int32_t top, int32_t right, int32_t bottom)
	{
		int32_t halfWidth;
		int32_t halfHeight;

		float scaleX;
		float scaleY;

		if (left != g_clipCacheLeft || right != g_clipCacheRight)
		{
			halfWidth = g_surfaceWidth >> 1;
			scaleX = (float)(((g_rightOffset - g_leftOffset + 1) * 1.7) / g_surfaceWidth);
		}
		if (top != g_clipCacheTop || bottom != g_clipCacheBottom)
		{
			halfHeight = g_surfaceHeight >> 1;
			scaleY = (float)(((g_bottomOffset - g_topOffset + 1) * 1.9) / g_surfaceHeight);
		}

		if (left != g_clipCacheLeft)
		{
			g_clipCacheLeft = left;
			int32_t edge = (int32_t)((left - halfWidth) * scaleX) + halfWidth - 4;
			if (edge < g_leftOffset)
				edge = g_leftOffset;
			g_clipLeft = edge;
		}
		if (right != g_clipCacheRight)
		{
			g_clipCacheRight = right;
			int32_t edge = (int32_t)((right - halfWidth) * scaleX) + halfWidth + 4;
			if (edge > g_rightOffset)
				edge = g_rightOffset;
			g_clipRight = edge;
		}
		if (top != g_clipCacheTop)
		{
			g_clipCacheTop = top;
			int32_t edge = (int32_t)((top - halfHeight) * scaleY) + halfHeight - 6;
			if (edge < g_topOffset)
				edge = g_topOffset;
			g_clipTop = edge;
		}
		if (bottom != g_clipCacheBottom)
		{
			g_clipCacheBottom = bottom;
			int32_t edge = (int32_t)((bottom - halfHeight) * scaleY) + halfHeight + 32;
			if (edge > g_bottomOffset)
				edge = g_bottomOffset;
			g_clipBottom = edge;
		}
	}

	// FUNCTION: TOY2 0x004BCF60 [MATCHED]
	BOOL IsFrontFacingTriangle(SoftwareVertex* a, SoftwareVertex* b, SoftwareVertex* c)
	{
		return ((c->y - b->y) * (a->x - b->x) - (a->y - b->y) * (c->x - b->x)) < 0.0;
	}

	// FUNCTION: TOY2 0x004BCFA0 [MATCHED]
	void ProjectVertex(SoftwareVertex* vertex)
	{
		float halfWidth = (float)(g_surfaceWidth * 0.5);
		float halfHeight = (float)(g_surfaceHeight * 0.5);
		vertex->preProjectionXInt = (int32_t)vertex->x;
		vertex->preProjectionY = vertex->y;
		if (vertex->z > 0.0)
		{
			float projectionZ = vertex->z + 1.0f;
			vertex->x = (float)(((halfWidth * vertex->x) / projectionZ) * g_zoomScaleX * 1.7 + g_surfaceWidth / 2);
			vertex->y = (float)(((halfHeight * vertex->y) / projectionZ) * g_zoomScaleY * 1.9 + g_surfaceHeight / 2);
		}
	}

	// FUNCTION: TOY2 0x004BD040
	void SubdividePolygonForDepthClipping(SoftwareVertex** vertices, int32_t count, uint32_t* texture, uint32_t flags, int32_t sortLayer, int32_t recursion)
	{
		SoftwareVertex* vertex0 = vertices[0];
		SoftwareVertex* vertex1 = vertices[1];
		SoftwareVertex* vertex2 = vertices[2];
		SoftwareVertex* vertex3;
		if (count != 3)
			vertex3 = vertices[3];
		if (g_drawing2DSprite == 1)
		{
			int32_t savedLeft, savedTop, savedRight, savedBottom;
			if (vertex0->z < 0.9)
			{
				savedTop = g_clipTop;
				savedLeft = g_clipLeft;
				savedRight = g_clipRight;
				savedBottom = g_clipBottom;
				g_clipTop = 0;
				g_clipLeft = 0;
				g_clipRight = g_surfaceWidth - 1;
				g_clipBottom = g_surfaceHeight - 1;
			}

			g_sortDepth = vertex0->z;
			SoftwareVertex screenCopies[4];
			SoftwareVertex* screenCopyPointers[4];
			memcpy(&screenCopies[0], vertex0, sizeof(SoftwareVertex));
			memcpy(&screenCopies[1], vertex1, sizeof(SoftwareVertex));
			memcpy(&screenCopies[2], vertex2, sizeof(SoftwareVertex));
			if (count == 3)
			{
				screenCopyPointers[0] = &screenCopies[0];
				screenCopyPointers[1] = &screenCopies[1];
				screenCopyPointers[2] = &screenCopies[2];
				ClipAndQueuePolygon(screenCopyPointers, 3, texture, flags, sortLayer);
			}
			else
			{
				memcpy(&screenCopies[3], vertex3, sizeof(SoftwareVertex));
				if (screenCopies[0].z > 0.9)
				{
					screenCopies[0].x = g_viewScaleX * screenCopies[0].x + g_viewOffsetX;
					screenCopies[1].x = g_viewScaleX * screenCopies[1].x + g_viewOffsetX;
					screenCopies[2].x = g_viewScaleX * screenCopies[2].x + g_viewOffsetX;
					screenCopies[3].x = g_viewScaleX * screenCopies[3].x + g_viewOffsetX;
					screenCopies[0].y = g_viewScaleY * screenCopies[0].y + g_viewOffsetY;
					screenCopies[1].y = g_viewScaleY * screenCopies[1].y + g_viewOffsetY;
					screenCopies[2].y = g_viewScaleY * screenCopies[2].y + g_viewOffsetY;
					screenCopies[3].y = g_viewScaleY * screenCopies[3].y + g_viewOffsetY;
				}
				screenCopyPointers[0] = &screenCopies[0];
				screenCopyPointers[1] = &screenCopies[1];
				screenCopyPointers[2] = &screenCopies[2];
				screenCopyPointers[3] = &screenCopies[3];
				ClipAndQueuePolygon(screenCopyPointers, 4, texture, flags, sortLayer);
			}

			if (vertex0->z < 0.9)
			{
				g_clipTop = savedTop;
				g_clipBottom = savedBottom;
				g_clipLeft = savedLeft;
				g_clipRight = savedRight;
			}
			return;
		}

		int32_t passesDepthActivation = 0;
		if (Nu3D::Camera::g_secondaryCamera.nearZ == g_cameraNearZ)
		{
			float activationZ;
			if (g_levelFileIndex == 3 || g_levelFileIndex == 4 || g_levelFileIndex == 11)
				activationZ = g_nearDistance;
			else
				activationZ = (float)((g_farDistance - g_nearDistance) * 0.3 + g_nearDistance);
			g_samplingBand = 0;
			if (vertex0->z <= activationZ || vertex1->z <= activationZ || vertex2->z <= activationZ)
				passesDepthActivation = 1;
			float sortDepth = (vertex2->z + vertex1->z) + vertex0->z;
			if (count == 4)
			{
				sortDepth = (sortDepth + vertex3->z) * 0.25f;
				if (vertex3->z <= activationZ)
					passesDepthActivation = 1;
			}
			else
			{
				sortDepth *= (1.0f / 3.0f);
			}
			g_sortDepth = sortDepth;
			g_depthClipZ = 1.0f;
		}
		else
		{
			float activationZ = g_farDistance;
			if (g_levelFileIndex != 3)
				activationZ = (float)((activationZ - g_nearDistance) * 0.7 + g_nearDistance);
			g_samplingBand = 1;
			if (activationZ <= vertex0->z || activationZ <= vertex1->z || activationZ <= vertex2->z)
				passesDepthActivation = 1;
			float sortDepth = (vertex2->z + vertex1->z) + vertex0->z;
			if (count == 4)
			{
				sortDepth = (sortDepth + vertex3->z) * 0.25f;
				if (vertex3->z >= activationZ)
					passesDepthActivation = 1;
			}
			else
			{
				sortDepth *= (1.0f / 3.0f);
			}
			g_sortDepth = sortDepth;
			g_depthClipZ = activationZ;
		}
		if (! passesDepthActivation)
			return;

		float red0, green0, blue0;
		float red1, green1, blue1;
		float red2, green2, blue2;
		float red3, green3, blue3;
		float red, green, blue;
		uint32_t alphaBits;
		SoftwareVertex center, midpoint01, midpoint12;
		SoftwareVertex* child[4];

		if (count == 3)
		{
			if (vertex0->z >= g_depthClipZ && vertex1->z >= g_depthClipZ && vertex2->z >= g_depthClipZ)
			{
				ClipAndQueuePolygon(vertices, 3, texture, flags, sortLayer);
				return;
			}
			if (vertex0->z < g_depthClipZ && vertex1->z < g_depthClipZ && vertex2->z < g_depthClipZ)
				return;

			UnpackColourToFloatRGB(vertex0->diffuse, &red0, &green0, &blue0, &alphaBits);
			UnpackColourToFloatRGB(vertex1->diffuse, &red1, &green1, &blue1, &alphaBits);
			UnpackColourToFloatRGB(vertex2->diffuse, &red2, &green2, &blue2, &alphaBits);

			SoftwareVertex midpoint20;
			center.x = (float)((vertex1->preProjectionXInt + vertex2->preProjectionXInt + vertex0->preProjectionXInt) * (1.0 / 3.0));
			center.y = (float)(((vertex1->preProjectionY + vertex2->preProjectionY) + vertex0->preProjectionY) * (1.0 / 3.0));
			center.z = (float)(((vertex2->z + vertex1->z) + vertex0->z) * (1.0 / 3.0));
			center.u = (float)(((vertex1->u + vertex2->u) + vertex0->u) * (1.0 / 3.0));
			center.v = (float)(((vertex1->v + vertex2->v) + vertex0->v) * (1.0 / 3.0));
			red = (float)(((red2 + red1) + red0) * (1.0 / 3.0));
			green = (float)(((green2 + green1) + green0) * (1.0 / 3.0));
			blue = (float)(((blue2 + blue1) + blue0) * (1.0 / 3.0));
			center.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&center);

			midpoint01.x = (float)((vertex1->preProjectionXInt + vertex0->preProjectionXInt) * 0.5);
			midpoint01.y = (float)((vertex1->preProjectionY + vertex0->preProjectionY) * 0.5);
			midpoint01.z = (float)((vertex1->z + vertex0->z) * 0.5);
			midpoint01.u = (float)((vertex1->u + vertex0->u) * 0.5);
			midpoint01.v = (float)((vertex1->v + vertex0->v) * 0.5);
			red = (float)((red1 + red0) * 0.5);
			green = (float)((green1 + green0) * 0.5);
			blue = (float)((blue1 + blue0) * 0.5);
			midpoint01.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint01);

			midpoint12.x = (float)((vertex1->preProjectionXInt + vertex2->preProjectionXInt) * 0.5);
			midpoint12.y = (float)((vertex1->preProjectionY + vertex2->preProjectionY) * 0.5);
			midpoint12.z = (float)((vertex2->z + vertex1->z) * 0.5);
			midpoint12.u = (float)((vertex1->u + vertex2->u) * 0.5);
			midpoint12.v = (float)((vertex1->v + vertex2->v) * 0.5);
			red = (float)((red2 + red1) * 0.5);
			green = (float)((green2 + green1) * 0.5);
			blue = (float)((blue2 + blue1) * 0.5);
			midpoint12.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint12);

			midpoint20.x = (float)((vertex2->preProjectionXInt + vertex0->preProjectionXInt) * 0.5);
			midpoint20.y = (float)((vertex2->preProjectionY + vertex0->preProjectionY) * 0.5);
			midpoint20.z = (float)((vertex2->z + vertex0->z) * 0.5);
			midpoint20.u = (float)((vertex2->u + vertex0->u) * 0.5);
			midpoint20.v = (float)((vertex2->v + vertex0->v) * 0.5);
			red = (float)((red2 + red0) * 0.5);
			green = (float)((green2 + green0) * 0.5);
			blue = (float)((blue2 + blue0) * 0.5);
			midpoint20.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint20);

			++recursion;
			child[0] = &center;
			child[1] = &midpoint01;
			child[2] = vertex1;
			child[3] = &midpoint12;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, recursion);
			child[0] = &center;
			child[1] = &midpoint12;
			child[2] = vertex2;
			child[3] = &midpoint20;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, recursion);
			child[0] = &center;
			child[1] = &midpoint20;
			child[2] = vertex0;
			child[3] = &midpoint01;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, recursion);
			return;
		}

		if (count != 4)
			return;
		if (vertex0->z >= g_depthClipZ && vertex1->z >= g_depthClipZ && vertex2->z >= g_depthClipZ && vertex3->z >= g_depthClipZ)
		{
			ClipAndQueuePolygon(vertices, 4, texture, flags, sortLayer);
			return;
		}
		if (vertex0->z < g_depthClipZ && vertex1->z < g_depthClipZ && vertex2->z < g_depthClipZ && vertex3->z < g_depthClipZ)
			return;
		if (recursion > 1)
			return;

		UnpackColourToFloatRGB(vertex0->diffuse, &red0, &green0, &blue0, &alphaBits);
		UnpackColourToFloatRGB(vertex1->diffuse, &red1, &green1, &blue1, &alphaBits);
		UnpackColourToFloatRGB(vertex2->diffuse, &red2, &green2, &blue2, &alphaBits);
		UnpackColourToFloatRGB(vertex3->diffuse, &red3, &green3, &blue3, &alphaBits);

		SoftwareVertex midpoint23, midpoint30;
		center.x = (float)((vertex2->preProjectionXInt + vertex0->preProjectionXInt) * 0.5);
		center.y = (float)((vertex2->preProjectionY + vertex0->preProjectionY) * 0.5);
		center.z = (float)((vertex2->z + vertex0->z) * 0.5);
		center.u = (float)((vertex2->u + vertex0->u) * 0.5);
		center.v = (float)((vertex2->v + vertex0->v) * 0.5);
		red = (float)((red2 + red0) * 0.5);
		green = (float)((green2 + green0) * 0.5);
		blue = (float)((blue2 + blue0) * 0.5);
		center.diffuse = D3DRGB(red, green, blue) + alphaBits;
		ProjectVertex(&center);

		midpoint01.x = (float)((vertex1->preProjectionXInt + vertex0->preProjectionXInt) * 0.5);
		midpoint01.y = (float)((vertex1->preProjectionY + vertex0->preProjectionY) * 0.5);
		midpoint01.z = (float)((vertex1->z + vertex0->z) * 0.5);
		midpoint01.u = (float)((vertex1->u + vertex0->u) * 0.5);
		midpoint01.v = (float)((vertex1->v + vertex0->v) * 0.5);
		red = (float)((red1 + red0) * 0.5);
		green = (float)((green1 + green0) * 0.5);
		blue = (float)((blue1 + blue0) * 0.5);
		midpoint01.diffuse = D3DRGB(red, green, blue) + alphaBits;
		ProjectVertex(&midpoint01);

		midpoint12.x = (float)((vertex1->preProjectionXInt + vertex2->preProjectionXInt) * 0.5);
		midpoint12.y = (float)((vertex1->preProjectionY + vertex2->preProjectionY) * 0.5);
		midpoint12.z = (float)((vertex2->z + vertex1->z) * 0.5);
		midpoint12.u = (float)((vertex1->u + vertex2->u) * 0.5);
		midpoint12.v = (float)((vertex1->v + vertex2->v) * 0.5);
		red = (float)((red2 + red1) * 0.5);
		green = (float)((green2 + green1) * 0.5);
		blue = (float)((blue2 + blue1) * 0.5);
		midpoint12.diffuse = D3DRGB(red, green, blue) + alphaBits;
		ProjectVertex(&midpoint12);

		midpoint23.x = (float)((vertex3->preProjectionXInt + vertex2->preProjectionXInt) * 0.5);
		midpoint23.y = (float)((vertex2->preProjectionY + vertex3->preProjectionY) * 0.5);
		midpoint23.z = (float)((vertex2->z + vertex3->z) * 0.5);
		midpoint23.u = (float)((vertex3->u + vertex2->u) * 0.5);
		midpoint23.v = (float)((vertex3->v + vertex2->v) * 0.5);
		red = (float)((red3 + red2) * 0.5);
		green = (float)((green3 + green2) * 0.5);
		blue = (float)((blue3 + blue2) * 0.5);
		midpoint23.diffuse = D3DRGB(red, green, blue) + alphaBits;
		ProjectVertex(&midpoint23);

		midpoint30.x = (float)((vertex3->preProjectionXInt + vertex0->preProjectionXInt) * 0.5);
		midpoint30.y = (float)((vertex0->preProjectionY + vertex3->preProjectionY) * 0.5);
		midpoint30.z = (float)((vertex3->z + vertex0->z) * 0.5);
		midpoint30.u = (float)((vertex3->u + vertex0->u) * 0.5);
		midpoint30.v = (float)((vertex3->v + vertex0->v) * 0.5);
		red = (float)((red3 + red0) * 0.5);
		green = (float)((green3 + green0) * 0.5);
		blue = (float)((blue3 + blue0) * 0.5);
		midpoint30.diffuse = D3DRGB(red, green, blue) + alphaBits;
		ProjectVertex(&midpoint30);

		++recursion;
		child[0] = &center;
		child[1] = &midpoint01;
		child[2] = vertex1;
		child[3] = &midpoint12;
		SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, recursion);
		child[0] = &center;
		child[1] = &midpoint30;
		child[2] = vertex0;
		child[3] = &midpoint01;
		SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, recursion);
		child[0] = &center;
		child[1] = &midpoint12;
		child[2] = vertex2;
		child[3] = &midpoint23;
		SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, recursion);
		child[0] = &center;
		child[1] = &midpoint23;
		child[2] = vertex3;
		child[3] = &midpoint30;
		SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, recursion);
	}

	// FUNCTION: TOY2 0x004BE0B0
	void ClipAndQueuePolygon(SoftwareVertex** vertices, int32_t count, uint32_t* texture, uint32_t flags, int32_t sortLayer)
	{
		int32_t outsideCount = 0;
		int32_t topCount = 0;
		int32_t leftCount = 0;
		int32_t rightCount = 0;
		int32_t bottomCount = 0;
		int32_t index;
		SoftwareVertex** slots = vertices;
		for (index = 0; index < count; ++index, ++slots)
		{
			SoftwareVertex* vertex = *slots;
			if (vertex->y < g_clipTop)
			{
				++outsideCount;
				++topCount;
			}
			if (vertex->y > g_clipBottom)
			{
				++outsideCount;
				++bottomCount;
			}
			if (vertex->x < g_clipLeft)
			{
				++outsideCount;
				++leftCount;
			}
			if (g_clipRight < vertex->x)
			{
				++outsideCount;
				++rightCount;
			}
		}
		if (topCount == count || rightCount == count || leftCount == count || bottomCount == count)
			return;

		if (outsideCount == 0)
		{
			if (! (flags & Renderer::RENDER_CULL_NONE) && g_drawing2DSprite == 0 && ! IsFrontFacingTriangle(vertices[0], vertices[1], vertices[2]))
			{
				if (count != 4 || ! IsFrontFacingTriangle(vertices[1], vertices[2], vertices[3]))
					return;
			}
			SoftwareVertex* vertex0 = vertices[0];
			if (g_drawing2DSprite == 0)
			{
				QueueDepthPolygon(vertices, count, texture, flags, sortLayer);
				return;
			}
			if (vertex0->z > 0.85)
				QueueDepthPolygon(vertices, count, texture, flags, sortLayer);
			else
				QueueFIFOPolygon(vertices, count, texture, flags);
			return;
		}

		SoftwareVertex bufferA[16];
		SoftwareVertex bufferB[16];
		for (index = 0; index < count; ++index)
			memcpy(&bufferB[index], vertices[index], sizeof(SoftwareVertex));
		memcpy(&bufferB[count], bufferB, sizeof(SoftwareVertex));
		int32_t closedCount = count + 1;
		SoftwareVertex* input = bufferB;
		SoftwareVertex* output = bufferA;
		SoftwareVertex* following;
		SoftwareVertex* previous;
		SoftwareVertex* destination;
		SoftwareVertex* swapBuffer;
		int32_t readCount;
		int32_t writtenCount;
		float plane;
		float deltaX, deltaY;
		float distance;
		float previousRed, previousGreen, previousBlue;
		uint32_t alphaBits;

		float red, green, blue;

		if (topCount != 0)
		{
			plane = g_clipTop;
			if (bufferB[0].y >= plane)
			{
				following = bufferB;
				destination = bufferA;
				readCount = writtenCount = 0;
				do
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
					++readCount;
				} while (plane <= following->y);

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaY = destination->y - previous->y;
				distance = plane - previous->y;
				destination->x = ((destination->x - previous->x) / deltaY) * distance + previous->x;
				destination->y = plane;
				destination->u = ((destination->u - previous->u) / deltaY) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaY) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaY) * distance + previousRed;
				green = ((green - previousGreen) / deltaY) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaY) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				++writtenCount;

				plane = g_clipTop;
				while (plane > following->y)
				{
					++following;
					++readCount;
				}

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaY = destination->y - previous->y;
				distance = plane - previous->y;
				destination->y = plane;
				destination->x = ((destination->x - previous->x) / deltaY) * distance + previous->x;
				destination->z = ((destination->z - previous->z) / deltaY) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaY) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaY) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaY) * distance + previousRed;
				green = ((green - previousGreen) / deltaY) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaY) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				++writtenCount;

				if (readCount < closedCount)
				{
					int32_t remaining = closedCount - readCount;
					memcpy(destination, following, remaining * sizeof(SoftwareVertex));
					writtenCount += remaining;
				}
				closedCount = writtenCount;
				output = bufferB;
				input = bufferA;
			}
			else
			{
				following = bufferB;
				destination = bufferA;
				readCount = 0;
				do
				{
					++following;
					++readCount;
				} while (plane > following->y);

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaY = destination->y - previous->y;
				distance = plane - previous->y;
				destination->y = plane;
				destination->x = ((destination->x - previous->x) / deltaY) * distance + previous->x;
				destination->z = ((destination->z - previous->z) / deltaY) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaY) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaY) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaY) * distance + previousRed;
				green = ((green - previousGreen) / deltaY) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaY) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				writtenCount = 1;

				plane = g_clipTop;
				while (plane <= following->y)
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
					++readCount;
				}

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaY = destination->y - previous->y;
				distance = plane - previous->y;
				destination->x = ((destination->x - previous->x) / deltaY) * distance + previous->x;
				destination->y = plane;
				destination->z = ((destination->z - previous->z) / deltaY) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaY) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaY) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaY) * distance + previousRed;
				green = ((green - previousGreen) / deltaY) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaY) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				memcpy(destination + 1, output, sizeof(SoftwareVertex));
				closedCount = writtenCount + 2;
				output = bufferB;
				input = bufferA;
			}
		}

		if (closedCount < 3)
			return;
		bottomCount = 0;
		for (index = 0; index < closedCount; ++index)
		{
			if (g_clipBottom < input[index].y)
				++bottomCount;
		}
		if (bottomCount == closedCount)
			return;

		if (bottomCount != 0)
		{
			plane = g_clipBottom;
			following = input;
			if (plane >= following->y)
			{
				destination = output;
				readCount = writtenCount = 0;
				do
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
					++readCount;
				} while (plane >= following->y);

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaY = destination->y - previous->y;
				distance = plane - previous->y;
				destination->x = ((destination->x - previous->x) / deltaY) * distance + previous->x;
				destination->y = plane;
				destination->z = ((destination->z - previous->z) / deltaY) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaY) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaY) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaY) * distance + previousRed;
				green = ((green - previousGreen) / deltaY) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaY) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				++writtenCount;

				plane = g_clipBottom;
				while (plane < following->y)
				{
					++following;
					++readCount;
				}

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaY = destination->y - previous->y;
				distance = plane - previous->y;
				deltaX = (destination->x - previous->x) / deltaY;
				destination->y = plane;
				destination->x = distance * deltaX + previous->x;
				destination->z = ((destination->z - previous->z) / deltaY) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaY) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaY) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaY) * distance + previousRed;
				green = ((green - previousGreen) / deltaY) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaY) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				++writtenCount;

				for (; readCount < closedCount; ++readCount)
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
				}
				closedCount = writtenCount;
			}
			else
			{
				destination = output;
				readCount = 0;
				do
				{
					++following;
					++readCount;
				} while (plane < following->y);

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaY = destination->y - previous->y;
				deltaX = (destination->x - previous->x) / deltaY;
				distance = plane - previous->y;
				destination->y = plane;
				destination->x = distance * deltaX + previous->x;
				destination->z = ((destination->z - previous->z) / deltaY) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaY) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaY) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaY) * distance + previousRed;
				green = ((green - previousGreen) / deltaY) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaY) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				writtenCount = 1;

				plane = g_clipBottom;
				while (plane >= following->y)
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
					++readCount;
				}

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaY = destination->y - previous->y;
				distance = plane - previous->y;
				destination->x = ((destination->x - previous->x) / deltaY) * distance + previous->x;
				destination->y = plane;
				destination->z = ((destination->z - previous->z) / deltaY) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaY) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaY) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaY) * distance + previousRed;
				green = ((green - previousGreen) / deltaY) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaY) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				memcpy(destination + 1, output, sizeof(SoftwareVertex));
				closedCount = writtenCount + 2;
			}

			swapBuffer = output;
			output = input;
			input = swapBuffer;
		}

		if (closedCount < 3)
			return;
		leftCount = 0;
		for (index = 0; index < closedCount; ++index)
		{
			if (g_clipLeft > input[index].x)
				++leftCount;
		}
		if (leftCount == closedCount)
			return;

		if (leftCount != 0)
		{
			plane = g_clipLeft;
			following = input;
			if (plane <= following->x)
			{
				destination = output;
				readCount = writtenCount = 0;
				do
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
					++readCount;
				} while (plane <= following->x);

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaX = destination->x - previous->x;
				distance = plane - previous->x;
				destination->y = ((destination->y - previous->y) / deltaX) * distance + previous->y;
				destination->x = plane;
				destination->z = ((destination->z - previous->z) / deltaX) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaX) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaX) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaX) * distance + previousRed;
				green = ((green - previousGreen) / deltaX) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaX) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				++writtenCount;

				plane = g_clipLeft;
				while (plane > following->x)
				{
					++following;
					++readCount;
				}

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaX = destination->x - previous->x;
				distance = plane - previous->x;
				deltaY = (destination->y - previous->y) / deltaX;
				destination->x = plane;
				destination->y = distance * deltaY + previous->y;
				destination->z = ((destination->z - previous->z) / deltaX) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaX) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaX) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaX) * distance + previousRed;
				green = ((green - previousGreen) / deltaX) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaX) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				++writtenCount;

				for (; readCount < closedCount; ++readCount)
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
				}
				closedCount = writtenCount;
			}
			else
			{
				destination = output;
				readCount = 0;
				do
				{
					++following;
					++readCount;
				} while (plane > following->x);

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaX = destination->x - previous->x;
				distance = plane - previous->x;
				deltaY = (destination->y - previous->y) / deltaX;
				destination->x = plane;
				destination->y = distance * deltaY + previous->y;
				destination->z = ((destination->z - previous->z) / deltaX) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaX) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaX) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaX) * distance + previousRed;
				green = ((green - previousGreen) / deltaX) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaX) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				writtenCount = 1;

				plane = g_clipLeft;
				while (plane <= following->x)
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
					++readCount;
				}

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaX = destination->x - previous->x;
				distance = plane - previous->x;
				destination->y = ((destination->y - previous->y) / deltaX) * distance + previous->y;
				destination->x = plane;
				destination->z = ((destination->z - previous->z) / deltaX) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaX) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaX) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaX) * distance + previousRed;
				green = ((green - previousGreen) / deltaX) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaX) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				memcpy(destination + 1, output, sizeof(SoftwareVertex));
				closedCount = writtenCount + 2;
			}

			swapBuffer = output;
			output = input;
			input = swapBuffer;
		}

		if (closedCount < 3)
			return;
		rightCount = 0;
		for (index = 0; index < closedCount; ++index)
		{
			if (g_clipRight < input[index].x)
				++rightCount;
		}
		if (rightCount == closedCount)
			return;

		if (rightCount != 0)
		{
			plane = g_clipRight;
			following = input;
			if (plane >= following->x)
			{
				destination = output;
				readCount = writtenCount = 0;
				do
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
					++readCount;
				} while (plane >= following->x);

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaX = destination->x - previous->x;
				distance = plane - previous->x;
				destination->y = ((destination->y - previous->y) / deltaX) * distance + previous->y;
				destination->x = plane;
				destination->z = ((destination->z - previous->z) / deltaX) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaX) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaX) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaX) * distance + previousRed;
				green = ((green - previousGreen) / deltaX) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaX) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				++writtenCount;

				plane = g_clipRight;
				while (plane < following->x)
				{
					++following;
					++readCount;
				}

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaX = destination->x - previous->x;
				distance = plane - previous->x;
				deltaY = (destination->y - previous->y) / deltaX;
				destination->x = plane;
				destination->y = distance * deltaY + previous->y;
				destination->z = ((destination->z - previous->z) / deltaX) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaX) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaX) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaX) * distance + previousRed;
				green = ((green - previousGreen) / deltaX) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaX) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				++writtenCount;

				for (; readCount < closedCount; ++readCount)
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
				}
				closedCount = writtenCount;
			}
			else
			{
				destination = output;
				readCount = 0;
				do
				{
					++following;
					++readCount;
				} while (plane < following->x);

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaX = destination->x - previous->x;
				deltaY = (destination->y - previous->y) / deltaX;
				distance = plane - previous->x;
				destination->x = plane;
				destination->y = distance * deltaY + previous->y;
				destination->z = ((destination->z - previous->z) / deltaX) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaX) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaX) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaX) * distance + previousRed;
				green = ((green - previousGreen) / deltaX) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaX) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				++destination;
				writtenCount = 1;

				plane = g_clipRight;
				while (plane >= following->x)
				{
					memcpy(destination, following, sizeof(SoftwareVertex));
					++destination;
					++following;
					++writtenCount;
					++readCount;
				}

				previous = following - 1;
				memcpy(destination, following, sizeof(SoftwareVertex));
				deltaX = destination->x - previous->x;
				distance = plane - previous->x;
				destination->y = ((destination->y - previous->y) / deltaX) * distance + previous->y;
				destination->x = plane;
				destination->z = ((destination->z - previous->z) / deltaX) * distance + previous->z;
				destination->u = ((destination->u - previous->u) / deltaX) * distance + previous->u;
				destination->v = ((destination->v - previous->v) / deltaX) * distance + previous->v;
				UnpackColourToFloatRGB(previous->diffuse, &previousRed, &previousGreen, &previousBlue, &alphaBits);
				UnpackColourToFloatRGB(destination->diffuse, &red, &green, &blue, &alphaBits);
				red = ((red - previousRed) / deltaX) * distance + previousRed;
				green = ((green - previousGreen) / deltaX) * distance + previousGreen;
				blue = ((blue - previousBlue) / deltaX) * distance + previousBlue;
				destination->diffuse = (D3DRGB(red, green, blue) & 0x00FFFFFF) + alphaBits;
				memcpy(destination + 1, output, sizeof(SoftwareVertex));
				closedCount = writtenCount + 2;
			}

			input = output;
		}

		if (closedCount < 4)
			return;
		SoftwareVertex* emitted[4];
		emitted[0] = input;
		int32_t quadCount = (closedCount - 3) >> 1;
		following = input + 1;
		if (! (flags & Renderer::RENDER_CULL_NONE) && ! IsFrontFacingTriangle(input, following, following + 1)
			&& ! IsFrontFacingTriangle(following, following + 1, following + 2))
			return;

		if (g_drawing2DSprite != 0 && following->z <= 0.85)
		{
			for (; quadCount > 0; --quadCount)
			{
				emitted[1] = following;
				emitted[2] = following + 1;
				emitted[3] = following + 2;
				QueueFIFOPolygon(emitted, 4, texture, flags);
				following += 2;
			}
			if (((closedCount - 1) & 1) == 1)
			{
				emitted[1] = following;
				emitted[2] = following + 1;
				QueueFIFOPolygon(emitted, 3, texture, flags);
			}
			return;
		}

		for (; quadCount > 0; --quadCount)
		{
			emitted[1] = following;
			emitted[2] = following + 1;
			emitted[3] = following + 2;
			QueueDepthPolygon(emitted, 4, texture, flags, sortLayer);
			following += 2;
		}
		if (((closedCount - 1) & 1) == 1)
		{
			emitted[1] = following;
			emitted[2] = following + 1;
			QueueDepthPolygon(emitted, 3, texture, flags, sortLayer);
		}
	}

	// FUNCTION: TOY2 0x004C0100
	int32_t IsPolygonOutsideClipBounds(SoftwareVertex** vertices, int32_t count)
	{
		SoftwareVertex* a = vertices[0];
		SoftwareVertex* b = vertices[1];
		SoftwareVertex* c = vertices[2];
		float bound;

		if (count == 4)
		{
			SoftwareVertex* d = vertices[3];
			bound = (float)g_clipLeft;
			if (a->x < bound && b->x < bound && c->x < bound && d->x < bound)
				return 1;
			bound = (float)g_clipRight;
			if (a->x > bound && b->x > bound && c->x > bound && d->x > bound)
				return 1;
			bound = (float)g_clipTop;
			if (a->y < bound && b->y < bound && c->y < bound && d->y < bound)
				return 1;
			bound = (float)g_clipBottom;
			if (a->y > bound && b->y > bound && c->y > bound && d->y > bound)
				return 1;
		}
		else if (count == 3)
		{
			bound = (float)g_clipLeft;
			if (a->x < bound && b->x < bound && c->x < bound)
				return 1;
			bound = (float)g_clipRight;
			if (a->x > bound && b->x > bound && c->x > bound)
				return 1;
			bound = (float)g_clipTop;
			if (a->y < bound && b->y < bound && c->y < bound)
				return 1;
			bound = (float)g_clipBottom;
			if (a->y > bound && b->y > bound && c->y > bound)
				return 1;
		}
		else
			return 1;
		return 0;
	}

	// FUNCTION: TOY2 0x004C0320
	void SubdividePolygonByDepthRange(SoftwareVertex** vertices, int32_t count, uint32_t* texture, uint32_t flags, int32_t sortLayer, int32_t recursion)
	{
		if (g_drawing2DSprite == 0 && IsPolygonOutsideClipBounds(vertices, count) == 1)
			return;

		if (Nu3D::Camera::g_secondaryCamera.nearZ != g_cameraNearZ)
		{
			SubdividePolygonForDepthClipping(vertices, count, texture, flags, sortLayer, recursion);
			return;
		}

		SoftwareVertex* vertex0 = vertices[0];
		SoftwareVertex* vertex1 = vertices[1];
		SoftwareVertex* vertex2 = vertices[2];
		SoftwareVertex* vertex3;
		if (count != 3)
			vertex3 = vertices[3];
		float maximumZ, minimumZ;
		minimumZ = maximumZ = vertex0->z;
		if (vertex1->z > maximumZ)
			maximumZ = vertex1->z;
		if (vertex2->z > maximumZ)
			maximumZ = vertex2->z;
		if (minimumZ > vertex1->z)
			minimumZ = vertex1->z;
		if (minimumZ > vertex2->z)
			minimumZ = vertex2->z;
		if (count == 3)
		{
			if (minimumZ <= 0.0)
			{
				SubdividePolygonForDepthClipping(vertices, 3, texture, flags, sortLayer, recursion);
				return;
			}
		}
		else
		{
			if (vertex3->z > maximumZ)
				maximumZ = vertex3->z;
			if (minimumZ > vertex3->z)
				minimumZ = vertex3->z;
			if (minimumZ <= 0.0)
			{
				SubdividePolygonForDepthClipping(vertices, count, texture, flags, sortLayer, recursion);
				return;
			}
		}

		float depthSpan = maximumZ - minimumZ;
		float red0, green0, blue0;
		float red1, green1, blue1;
		float red2, green2, blue2;
		float red3, green3, blue3;
		float red, green, blue;
		uint32_t alphaBits;
		SoftwareVertex center, midpoint01, midpoint12, midpoint2Next, midpoint30;
		SoftwareVertex centerCopy1, centerCopy2, centerCopy3;
		SoftwareVertex* child[4];
		if (count == 3)
		{
			if (minimumZ > 1200.0f || depthSpan < 400.0 || texture == 0)
			{
				SubdividePolygonForDepthClipping(vertices, 3, texture, flags, sortLayer, recursion);
				return;
			}

			UnpackColourToFloatRGB(vertex0->diffuse, &red0, &green0, &blue0, &alphaBits);
			UnpackColourToFloatRGB(vertex1->diffuse, &red1, &green1, &blue1, &alphaBits);
			UnpackColourToFloatRGB(vertex2->diffuse, &red2, &green2, &blue2, &alphaBits);

			center.x = (float)((vertex1->preProjectionXInt + vertex2->preProjectionXInt + vertex0->preProjectionXInt) * (1.0 / 3.0));
			center.y = (float)(((vertex1->preProjectionY + vertex2->preProjectionY) + vertex0->preProjectionY) * (1.0 / 3.0));
			center.z = (float)(((vertex0->z + vertex2->z) + vertex1->z) * (1.0 / 3.0));
			center.u = (float)(((vertex1->u + vertex2->u) + vertex0->u) * (1.0 / 3.0));
			center.v = (float)(((vertex2->v + vertex0->v) + vertex1->v) * (1.0 / 3.0));
			red = (float)(((red2 + red1) + red0) * (1.0 / 3.0));
			green = (float)(((green2 + green1) + green0) * (1.0 / 3.0));
			blue = (float)(((blue2 + blue1) + blue0) * (1.0 / 3.0));
			center.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&center);

			midpoint01.x = (float)((vertex1->preProjectionXInt + vertex0->preProjectionXInt) * 0.5);
			midpoint01.y = (float)((vertex1->preProjectionY + vertex0->preProjectionY) * 0.5);
			midpoint01.z = (float)((vertex0->z + vertex1->z) * 0.5);
			midpoint01.u = (float)((vertex1->u + vertex0->u) * 0.5);
			midpoint01.v = (float)((vertex0->v + vertex1->v) * 0.5);
			red = (float)((red1 + red0) * 0.5);
			green = (float)((green1 + green0) * 0.5);
			blue = (float)((blue1 + blue0) * 0.5);
			midpoint01.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint01);

			midpoint12.x = (float)((vertex1->preProjectionXInt + vertex2->preProjectionXInt) * 0.5);
			midpoint12.y = (float)((vertex1->preProjectionY + vertex2->preProjectionY) * 0.5);
			midpoint12.z = (float)((vertex2->z + vertex1->z) * 0.5);
			midpoint12.u = (float)((vertex1->u + vertex2->u) * 0.5);
			midpoint12.v = (float)((vertex2->v + vertex1->v) * 0.5);
			red = (float)((red2 + red1) * 0.5);
			green = (float)((green2 + green1) * 0.5);
			blue = (float)((blue2 + blue1) * 0.5);
			midpoint12.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint12);

			midpoint2Next.x = (float)((vertex2->preProjectionXInt + vertex0->preProjectionXInt) * 0.5);
			midpoint2Next.y = (float)((vertex2->preProjectionY + vertex0->preProjectionY) * 0.5);
			midpoint2Next.z = (float)((vertex0->z + vertex2->z) * 0.5);
			midpoint2Next.u = (float)((vertex2->u + vertex0->u) * 0.5);
			midpoint2Next.v = (float)((vertex2->v + vertex0->v) * 0.5);
			red = (float)((red2 + red0) * 0.5);
			green = (float)((green2 + green0) * 0.5);
			blue = (float)((blue2 + blue0) * 0.5);
			midpoint2Next.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint2Next);

			child[0] = &center;
			child[1] = &midpoint01;
			child[2] = vertex1;
			child[3] = &midpoint12;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, 0);
			child[0] = &center;
			child[1] = &midpoint12;
			child[2] = vertex2;
			child[3] = &midpoint2Next;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, 0);
			child[0] = &center;
			child[1] = &midpoint2Next;
			child[2] = vertex0;
			child[3] = &midpoint01;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, 0);
			return;
		}

		if (minimumZ > 1200.0f || depthSpan < 600.0)
		{
			SubdividePolygonForDepthClipping(vertices, count, texture, flags, sortLayer, recursion);
			return;
		}

		UnpackColourToFloatRGB(vertex0->diffuse, &red0, &green0, &blue0, &alphaBits);
		UnpackColourToFloatRGB(vertex1->diffuse, &red1, &green1, &blue1, &alphaBits);
		UnpackColourToFloatRGB(vertex2->diffuse, &red2, &green2, &blue2, &alphaBits);
		UnpackColourToFloatRGB(vertex3->diffuse, &red3, &green3, &blue3, &alphaBits);

		if (texture)
		{
			center.x = (float)(vertex2->preProjectionXInt + vertex0->preProjectionXInt) * 0.5f;
			center.y = (float)((vertex2->preProjectionY + vertex0->preProjectionY) * 0.5);
			center.z = (float)((vertex0->z + vertex2->z) * 0.5);
			center.u = (float)((vertex2->u + vertex0->u) * 0.5);
			center.v = (float)((vertex2->v + vertex0->v) * 0.5);
			red = (float)((red2 + red0) * 0.5);
			green = (float)((green2 + green0) * 0.5);
			blue = (float)((blue2 + blue0) * 0.5);
			center.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&center);

			midpoint01.x = (float)(vertex1->preProjectionXInt + vertex0->preProjectionXInt) * 0.5f;
			midpoint01.y = (float)((vertex1->preProjectionY + vertex0->preProjectionY) * 0.5);
			midpoint01.z = (float)((vertex0->z + vertex1->z) * 0.5);
			midpoint01.u = (float)((vertex1->u + vertex0->u) * 0.5);
			midpoint01.v = (float)((vertex0->v + vertex1->v) * 0.5);
			red = (float)((red1 + red0) * 0.5);
			green = (float)((green1 + green0) * 0.5);
			blue = (float)((blue1 + blue0) * 0.5);
			midpoint01.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint01);

			midpoint12.x = (float)(vertex1->preProjectionXInt + vertex2->preProjectionXInt) * 0.5f;
			midpoint12.y = (float)((vertex1->preProjectionY + vertex2->preProjectionY) * 0.5);
			midpoint12.z = (float)((vertex2->z + vertex1->z) * 0.5);
			midpoint12.u = (float)((vertex1->u + vertex2->u) * 0.5);
			midpoint12.v = (float)((vertex2->v + vertex1->v) * 0.5);
			red = (float)((red2 + red1) * 0.5);
			green = (float)((green2 + green1) * 0.5);
			blue = (float)((blue2 + blue1) * 0.5);
			midpoint12.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint12);

			midpoint2Next.x = (float)(vertex2->preProjectionXInt + vertex3->preProjectionXInt) * 0.5f;
			midpoint2Next.y = (float)((vertex3->preProjectionY + vertex2->preProjectionY) * 0.5);
			midpoint2Next.z = (float)((vertex3->z + vertex2->z) * 0.5);
			midpoint2Next.u = (float)((vertex3->u + vertex2->u) * 0.5);
			midpoint2Next.v = (float)((vertex3->v + vertex2->v) * 0.5);
			red = (float)((red3 + red2) * 0.5);
			green = (float)((green3 + green2) * 0.5);
			blue = (float)((blue3 + blue2) * 0.5);
			midpoint2Next.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint2Next);

			midpoint30.x = (float)(vertex3->preProjectionXInt + vertex0->preProjectionXInt) * 0.5f;
			midpoint30.y = (float)((vertex3->preProjectionY + vertex0->preProjectionY) * 0.5);
			midpoint30.z = (float)((vertex3->z + vertex0->z) * 0.5);
			midpoint30.u = (float)((vertex3->u + vertex0->u) * 0.5);
			midpoint30.v = (float)((vertex3->v + vertex0->v) * 0.5);
			red = (float)((red3 + red0) * 0.5);
			green = (float)((green3 + green0) * 0.5);
			blue = (float)((blue3 + blue0) * 0.5);
			midpoint30.diffuse = D3DRGB(red, green, blue) + alphaBits;
			ProjectVertex(&midpoint30);

			memcpy(&centerCopy1, &center, sizeof(SoftwareVertex));
			memcpy(&centerCopy2, &center, sizeof(SoftwareVertex));
			memcpy(&centerCopy3, &center, sizeof(SoftwareVertex));
			child[0] = &center;
			child[1] = &midpoint01;
			child[2] = vertex1;
			child[3] = &midpoint12;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, 0);
			child[0] = &centerCopy1;
			child[1] = &midpoint30;
			child[2] = vertex0;
			child[3] = &midpoint01;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, 0);
			child[0] = &centerCopy2;
			child[1] = &midpoint12;
			child[2] = vertex2;
			child[3] = &midpoint2Next;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, 0);
			child[0] = &centerCopy3;
			child[1] = &midpoint2Next;
			child[2] = vertex3;
			child[3] = &midpoint30;
			SubdividePolygonForDepthClipping(child, 4, texture, flags, sortLayer, 0);
		}
		else
		{
			center.x = (float)((vertex0->x + vertex2->x) * 0.5);
			center.y = (float)((vertex0->y + vertex2->y) * 0.5);
			center.z = (float)((vertex0->z + vertex2->z) * 0.5);
			red = (float)((red2 + red0) * 0.5);
			green = (float)((green2 + green0) * 0.5);
			blue = (float)((blue2 + blue0) * 0.5);
			center.diffuse = D3DRGB(red, green, blue) + alphaBits;

			midpoint01.x = (float)((vertex0->x + vertex1->x) * 0.5);
			midpoint01.y = (float)((vertex1->y + vertex0->y) * 0.5);
			midpoint01.z = (float)((vertex0->z + vertex1->z) * 0.5);
			red = (float)((red1 + red0) * 0.5);
			green = (float)((green1 + green0) * 0.5);
			blue = (float)((blue1 + blue0) * 0.5);
			midpoint01.diffuse = D3DRGB(red, green, blue) + alphaBits;

			midpoint12.x = (float)((vertex2->x + vertex1->x) * 0.5);
			midpoint12.y = (float)((vertex1->y + vertex2->y) * 0.5);
			midpoint12.z = (float)((vertex2->z + vertex1->z) * 0.5);
			red = (float)((red2 + red1) * 0.5);
			green = (float)((green2 + green1) * 0.5);
			blue = (float)((blue2 + blue1) * 0.5);
			midpoint12.diffuse = D3DRGB(red, green, blue) + alphaBits;

			midpoint2Next.x = (float)((vertex3->x + vertex2->x) * 0.5);
			midpoint2Next.y = (float)((vertex3->y + vertex2->y) * 0.5);
			midpoint2Next.z = (float)((vertex3->z + vertex2->z) * 0.5);
			red = (float)((red3 + red2) * 0.5);
			green = (float)((green3 + green2) * 0.5);
			blue = (float)((blue3 + blue2) * 0.5);
			midpoint2Next.diffuse = D3DRGB(red, green, blue) + alphaBits;

			midpoint30.x = (float)((vertex0->x + vertex3->x) * 0.5);
			midpoint30.y = (float)((vertex3->y + vertex0->y) * 0.5);
			midpoint30.z = (float)((vertex3->z + vertex0->z) * 0.5);
			red = (float)((red3 + red0) * 0.5);
			green = (float)((green3 + green0) * 0.5);
			blue = (float)((blue3 + blue0) * 0.5);
			midpoint30.diffuse = D3DRGB(red, green, blue) + alphaBits;

			memcpy(&centerCopy1, &center, sizeof(SoftwareVertex));
			memcpy(&centerCopy2, &center, sizeof(SoftwareVertex));
			memcpy(&centerCopy3, &center, sizeof(SoftwareVertex));
			child[0] = &center;
			child[1] = &midpoint01;
			child[2] = vertex1;
			child[3] = &midpoint12;
			SubdividePolygonForDepthClipping(child, 4, 0, flags, sortLayer, 0);
			child[0] = &centerCopy1;
			child[1] = &midpoint30;
			child[2] = vertex0;
			child[3] = &midpoint01;
			SubdividePolygonForDepthClipping(child, 4, 0, flags, sortLayer, 0);
			child[0] = &centerCopy2;
			child[1] = &midpoint12;
			child[2] = vertex2;
			child[3] = &midpoint2Next;
			SubdividePolygonForDepthClipping(child, 4, 0, flags, sortLayer, 0);
			child[0] = &centerCopy3;
			child[1] = &midpoint2Next;
			child[2] = vertex3;
			child[3] = &midpoint30;
			SubdividePolygonForDepthClipping(child, 4, 0, flags, sortLayer, 0);
		}
	}

	// FUNCTION: TOY2 0x004C14A0 [MATCHED]
	void SubmitTriangleListPolygons(SoftwareVertex* vertices, uint16_t* indices, uint32_t indexCount, uint32_t unusedFlags)
	{
		TextureSnapshot snapshot;
		uint32_t* texture = GetCurrentTexture(&snapshot) ? 0 : snapshot.texData;
		uint16_t* cursor = indices;
		SoftwareVertex* polygon[3];
		for (int32_t triangles = indexCount / 3; triangles > 0; --triangles)
		{
			uint32_t index0 = *cursor++;
			uint32_t index1 = *cursor++;
			uint32_t index2 = *cursor++;
			polygon[0] = &vertices[index2];
			polygon[1] = &vertices[index1];
			polygon[2] = &vertices[index0];
			SubdividePolygonByDepthRange(polygon, 3, texture, Renderer::g_renderStateCache[0], g_sortLayer, 0);
		}
	}

	// FUNCTION: TOY2 0x004C1540
	void SubmitTriangleStripPolygons(SoftwareVertex* vertices, uint16_t* indices, uint32_t indexCount, uint32_t unusedFlags)
	{
		TextureSnapshot snapshot;
		uint32_t* texture = GetCurrentTexture(&snapshot) ? 0 : snapshot.texData;
		if (((indexCount - 2) >> 1) != 0)
		{
			SoftwareVertex* polygon[4];
			uint32_t first0 = *indices++;
			uint32_t first1 = *indices++;
			uint32_t previous0 = *indices++;
			uint32_t previous1 = *indices++;
			polygon[0] = &vertices[previous0];
			polygon[1] = &vertices[previous1];
			polygon[2] = &vertices[first1];
			polygon[3] = &vertices[first0];
			SubdividePolygonByDepthRange(polygon, 4, texture, Renderer::g_renderStateCache[0], g_sortLayer, 0);
			for (int32_t pairs = (indexCount - 4) >> 1; pairs > 0; --pairs)
			{
				first0 = previous0;
				first1 = previous1;
				previous0 = *indices++;
				previous1 = *indices++;
				polygon[0] = &vertices[previous0];
				polygon[1] = &vertices[previous1];
				polygon[2] = &vertices[first1];
				polygon[3] = &vertices[first0];
				SubdividePolygonByDepthRange(polygon, 4, texture, Renderer::g_renderStateCache[0], g_sortLayer, 0);
			}
			if ((indexCount & 1) == 1)
			{
				polygon[0] = &vertices[indices[0]];
				polygon[1] = &vertices[previous1];
				polygon[2] = &vertices[previous0];
				SubdividePolygonByDepthRange(polygon, 3, texture, Renderer::g_renderStateCache[0], g_sortLayer, 0);
			}
		}
		else
		{
			SoftwareVertex* triangle[3];
			triangle[0] = &vertices[indices[0]];
			triangle[1] = &vertices[indices[1]];
			triangle[2] = &vertices[indices[2]];
			SubdividePolygonByDepthRange(triangle, 3, texture, Renderer::g_renderStateCache[0], g_sortLayer, 0);
		}
	}

	// FUNCTION: TOY2 0x004C1720 [MATCHED]
	void SubmitIndexedPrimitives(D3DPRIMITIVETYPE primitiveType, SoftwareVertex* vertices, uint16_t* indices, uint32_t indexCount, uint32_t drawFlags)
	{
		GetRenderDistance(&g_nearDistance, &g_farDistance);
		switch (primitiveType)
		{
			case D3DPT_TRIANGLELIST:
				SubmitTriangleListPolygons(vertices, indices, indexCount, drawFlags);
				break;
			case D3DPT_TRIANGLESTRIP:
				SubmitTriangleStripPolygons(vertices, indices, indexCount, drawFlags);
				break;
		}
		g_drawing2DSprite = 0;
	}

	// FUNCTION: TOY2 0x004C4340 [MATCHED]
	void UnpackColourToFixedRGB(uint32_t packedColour, int32_t* redFixed8, int32_t* greenFixed8, int32_t* blueFixed8)
	{
		*redFixed8 = (packedColour >> 8) & 0xFF00;
		*greenFixed8 = packedColour & 0xFF00;
		*blueFixed8 = (packedColour << 8) & 0xFF00;
	}

	// FUNCTION: TOY2 0x004C4370
	void DrawTexturedSpan(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t pairs = width >> 1;
		int32_t redStep, greenStep, blueStep;
		if (pairs > 0)
		{
			redStep = (redA - redB) / pairs;
			greenStep = (greenA - greenB) / pairs;
			blueStep = (blueA - blueB) / pairs;
		}
		int32_t leftX = (int32_t)edgeB->x;
		int32_t rightX = (int32_t)edgeA->x;
		row += leftX;
		int32_t texelU = (int32_t)(edgeB->u * 256.0);
		if (texelU > 0xFF00)
			texelU = 0xFF00;
		int32_t leftU = texelU << 8;
		int32_t texelV = (int32_t)(edgeB->v * 256.0);
		if (texelV > 0xFF00)
			texelV = 0xFF00;
		int32_t leftV = (255 - texelV) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0);
		if (rightU > 255)
			rightU = 255;
		rightU <<= 8;
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		int32_t uStep = (rightU - leftU) / width;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightV > 255)
			rightV = 255;
		rightV = (255 - rightV) << 8;
		if (rightV > 0xFF00)
			rightV = 0xFF00;
		int32_t vStep = (rightV - leftV) / width;
		uint32_t u = leftU;
		uint32_t v = leftV;
		uint16_t* table = g_blueScaleTable;

		if (leftX & 1)
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | (uint8_t)(u >> 8)];
			uint16_t colour = table[(blueB & 0xFFFFFF00) | (texel & 255)];
			colour += table[0x10000 + ((greenB & 0xFFFFFF00) | ((texel >> 8) & 255))];
			colour += table[0x20000 + ((redB & 0xFFFFFF00) | ((texel >> 16) & 255))];
			*row++ = colour;
			pairs = ((uint32_t)width - 1) >> 1;
			u += uStep;
			v += vStep;
		}
		uint32_t red = redB, green = greenB, blue = blueB;
		uint32_t* pairedDestination = (uint32_t*)row;
		for (; pairs != 0; --pairs)
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | (uint8_t)(u >> 8)];
			uint16_t first = table[(blue & 0xFFFFFF00) | (texel & 255)];
			first += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
			first += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
			u += uStep;
			v += vStep;
			texel = texture[(v & 0xFFFFFF00) | (uint8_t)(u >> 8)];
			uint16_t second = table[(blue & 0xFFFFFF00) | (texel & 255)];
			second += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
			second += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
			*pairedDestination++ = first | ((uint32_t)second << 16);
			u += uStep;
			v += vStep;
			red += redStep;
			green += greenStep;
			blue += blueStep;
		}
		if (rightX & 1)
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | (uint8_t)(u >> 8)];
			uint16_t colour = table[(blue & 0xFFFFFF00) | (texel & 255)];
			colour += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
			colour += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
			*(uint16_t*)pairedDestination = colour;
		}
	}

	// FUNCTION: TOY2 0x004C4640
	void DrawTexturedSpanReducedSampling(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t pairs = width >> 1;
		int32_t redStep, greenStep, blueStep;
		if (pairs > 0)
		{
			redStep = (redA - redB) / pairs;
			greenStep = (greenA - greenB) / pairs;
			blueStep = (blueA - blueB) / pairs;
		}
		int32_t leftX = (int32_t)edgeB->x;
		int32_t rightX = (int32_t)edgeA->x;
		row += leftX;
		int32_t texelU = (int32_t)(edgeB->u * 256.0);
		if (texelU > 0xFF00)
			texelU = 0xFF00;
		int32_t leftU = texelU << 8;
		int32_t texelV = (int32_t)(edgeB->v * 256.0);
		if (texelV > 0xFF00)
			texelV = 0xFF00;
		int32_t leftV = (255 - texelV) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0);
		if (rightU > 255)
			rightU = 255;
		rightU <<= 8;
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		int32_t uStep = (rightU - leftU) / width;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightV > 255)
			rightV = 255;
		rightV = (255 - rightV) << 8;
		if (rightV > 0xFF00)
			rightV = 0xFF00;
		int32_t vStep = (rightV - leftV) / width;
		int32_t uPairStep = uStep * 2;
		int32_t vPairStep = vStep * 2;
		uint32_t u = leftU;
		uint32_t v = leftV;
		uint16_t* table = g_blueScaleTable;

		if (leftX & 1)
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | (uint8_t)(u >> 8)];
			uint16_t colour = table[(blueB & 0xFFFFFF00) | (texel & 255)];
			colour += table[0x10000 + ((greenB & 0xFFFFFF00) | ((texel >> 8) & 255))];
			colour += table[0x20000 + ((redB & 0xFFFFFF00) | ((texel >> 16) & 255))];
			*row++ = colour;
			pairs = ((uint32_t)width - 1) >> 1;
			u += uStep;
			v += vStep;
		}
		uint32_t red = redB, green = greenB, blue = blueB;
		uint32_t* pairedDestination = (uint32_t*)row;
		for (; pairs != 0; --pairs)
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | (uint8_t)(u >> 8)];
			uint16_t colour = table[(blue & 0xFFFFFF00) | (texel & 255)];
			colour += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
			colour += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
			*pairedDestination++ = colour | ((uint32_t)colour << 16);
			u += uPairStep;
			v += vPairStep;
			red += redStep;
			green += greenStep;
			blue += blueStep;
		}
		if (rightX & 1)
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | (uint8_t)(u >> 8)];
			uint16_t colour = table[(blue & 0xFFFFFF00) | (texel & 255)];
			colour += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
			colour += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
			*(uint16_t*)pairedDestination = colour;
		}
	}

	// FUNCTION: TOY2 0x004C48E0
	void DrawGouraudSpan555(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* unusedTexture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t pairs = width >> 1;
		int32_t redStep, greenStep, blueStep;
		if (pairs > 0)
		{
			redStep = (redA - redB) / pairs;
			greenStep = (greenA - greenB) / pairs;
			blueStep = (blueA - blueB) / pairs;
		}
		int32_t leftX = (int32_t)edgeB->x;
		int32_t rightX = (int32_t)edgeA->x;
		row += leftX;
		int32_t count = pairs;
		if (leftX & 1)
		{
			*row++ = (uint16_t)((((uint32_t)blueB & 0xF800) >> 11) + (((uint32_t)greenB & 0xF800) >> 6) + (((uint32_t)redB & 0xF800) >> 1));
			count = ((uint32_t)width - 1) >> 1;
		}
		uint32_t blue = blueB;
		uint32_t green = greenB;
		uint32_t red = redB;
		for (; count != 0; --count)
		{
			uint16_t colour = (uint16_t)((blue >> 11) + ((green & 0xF800) >> 6) + ((red & 0xF800) >> 1));
			*(uint32_t*)row = colour | ((uint32_t)colour << 16);
			row += 2;
			blue += blueStep;
			green += greenStep;
			red += redStep;
		}
		if (rightX & 1)
			*row = (uint16_t)(((blue & 0xF800) >> 11) + ((green & 0xF800) >> 6) + ((red & 0xF800) >> 1));
	}

	// FUNCTION: TOY2 0x004C4A60
	void DrawGouraudSpan565(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* unusedTexture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t pairs = width >> 1;
		int32_t redStep, greenStep, blueStep;
		if (pairs > 0)
		{
			redStep = (redA - redB) / pairs;
			greenStep = (greenA - greenB) / pairs;
			blueStep = (blueA - blueB) / pairs;
		}
		int32_t leftX = (int32_t)edgeB->x;
		int32_t rightX = (int32_t)edgeA->x;
		row += leftX;
		int32_t count = pairs;
		if (leftX & 1)
		{
			*row++ = (uint16_t)((((uint32_t)blueB & 0xF800) >> 11) + (((uint32_t)greenB & 0xF800) >> 5) + ((uint32_t)redB & 0xF800));
			count = ((uint32_t)width - 1) >> 1;
		}
		uint32_t blue = blueB;
		uint32_t green = greenB;
		uint32_t red = redB;
		for (; count != 0; --count)
		{
			uint16_t colour = (uint16_t)((blue >> 11) + ((green & 0xF800) >> 5) + (red & 0xF800));
			*(uint32_t*)row = colour | ((uint32_t)colour << 16);
			row += 2;
			blue += blueStep;
			green += greenStep;
			red += redStep;
		}
		if (rightX & 1)
			*row = (uint16_t)(((blue & 0xF800) >> 11) + ((green & 0xF800) >> 5) + (red & 0xF800));
	}

	// FUNCTION: TOY2 0x004C4BE0
	void DrawAdditiveTexturedSpan555(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;

		int32_t u = (int32_t)(edgeB->u * 256.0);
		if (u > 0xFF00)
			u = 0xFF00;
		u <<= 8;
		int32_t v = (int32_t)(edgeB->v * 256.0);
		if (v > 0xFF00)
			v = 0xFF00;
		v = (255 - v) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0);
		if (rightU > 255)
			rightU = 255;
		rightU <<= 8;
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		int32_t uStep = (rightU - u) / width;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightV > 255)
			rightV = 255;
		rightV = (255 - rightV) << 8;
		if (rightV > 0xFF00)
			rightV = 0xFF00;
		int32_t vStep = (rightV - v) / width;
		uint16_t* table = g_channelScaleTable;
		int32_t pixels = width;
		do
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
			if (texel > 0xFFFFFF)
			{
				uint32_t colour = *row;
				int32_t outputBlue = (colour & 31) + table[(blueB & 0xFFFFFF00) | (texel & 255)];
				if (outputBlue >= 32)
					outputBlue = 31;
				int32_t packed = outputBlue;
				int32_t outputGreen = ((colour >> 5) & 31) + table[(greenB & 0xFFFFFF00) | ((texel >> 8) & 255)];
				if (outputGreen >= 32)
					outputGreen = 31;
				packed += outputGreen << 5;
				int32_t outputRed = ((colour >> 10) & 31) + table[(redB & 0xFFFFFF00) | ((texel >> 16) & 255)];
				if (outputRed >= 32)
					outputRed = 31;
				*row = (uint16_t)(packed + (outputRed << 10));
			}
			++row;
			u += uStep;
			v += vStep;
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C4E00
	void DrawAdditiveGouraudSpan555(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* unusedTexture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			edgeB = edgeA;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;
		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;
		int32_t pixels = width;
		do
		{
			uint32_t colour = *row;
			int32_t channel = (colour & 31) + ((uint32_t)blueB >> 11);
			if (channel >= 32)
				channel = 31;
			int32_t packed = channel;
			channel = ((colour >> 5) & 31) + ((uint32_t)greenB >> 11);
			if (channel >= 32)
				channel = 31;
			packed += channel << 5;
			channel = ((colour >> 10) & 31) + ((uint32_t)redB >> 11);
			if (channel >= 32)
				channel = 31;
			*row++ = (uint16_t)(packed + (channel << 10));
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C4F30
	void DrawAdditiveGouraudSpan565(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* unusedTexture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			edgeB = edgeA;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;
		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;
		int32_t pixels = width;
		do
		{
			uint32_t colour = *row;
			int32_t channel = (colour & 31) + ((uint32_t)blueB >> 11);
			if (channel >= 32)
				channel = 31;
			int32_t packed = channel;
			channel = ((colour >> 6) & 31) + ((uint32_t)greenB >> 11);
			if (channel >= 32)
				channel = 31;
			packed += channel << 6;
			channel = ((colour >> 11) & 31) + ((uint32_t)redB >> 11);
			if (channel >= 32)
				channel = 31;
			*row++ = (uint16_t)(packed + (channel << 11));
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C5060
	void DrawAdditiveTexturedSpan565(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;

		int32_t u = (int32_t)(edgeB->u * 256.0);
		if (u > 0xFF00)
			u = 0xFF00;
		u <<= 8;
		int32_t v = (int32_t)(edgeB->v * 256.0);
		if (v > 0xFF00)
			v = 0xFF00;
		v = (255 - v) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0);
		if (rightU > 255)
			rightU = 255;
		rightU <<= 8;
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		int32_t uStep = (rightU - u) / width;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightV > 255)
			rightV = 255;
		rightV = (255 - rightV) << 8;
		if (rightV > 0xFF00)
			rightV = 0xFF00;
		int32_t vStep = (rightV - v) / width;
		uint16_t* table = g_channelScaleTable;
		int32_t pixels = width;
		do
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
			if (texel > 0xFFFFFF)
			{
				uint32_t colour = *row;
				int32_t outputBlue = (colour & 31) + table[(blueB & 0xFFFFFF00) | (texel & 255)];
				if (outputBlue >= 32)
					outputBlue = 31;
				int32_t packed = outputBlue;
				int32_t outputGreen = ((colour >> 6) & 31) + table[(greenB & 0xFFFFFF00) | ((texel >> 8) & 255)];
				if (outputGreen >= 32)
					outputGreen = 31;
				packed += outputGreen << 6;
				int32_t outputRed = ((colour >> 11) & 31) + table[(redB & 0xFFFFFF00) | ((texel >> 16) & 255)];
				if (outputRed >= 32)
					outputRed = 31;
				*row = (uint16_t)(packed + (outputRed << 11));
			}
			++row;
			u += uStep;
			v += vStep;
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C5280
	void DrawSubtractiveTexturedSpan555(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;

		int32_t u = (int32_t)(edgeB->u * 256.0);
		if (u > 0xFF00)
			u = 0xFF00;
		u <<= 8;
		int32_t v = (int32_t)(edgeB->v * 256.0);
		if (v > 0xFF00)
			v = 0xFF00;
		v = (255 - v) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0);
		if (rightU > 255)
			rightU = 255;
		rightU <<= 8;
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		int32_t uStep = (rightU - u) / width;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightV > 255)
			rightV = 255;
		rightV = (255 - rightV) << 8;
		if (rightV > 0xFF00)
			rightV = 0xFF00;
		int32_t vStep = (rightV - v) / width;
		uint16_t* table = g_channelScaleTable;
		int32_t pixels = width;
		do
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
			if (texel > 0xFFFFFF)
			{
				uint16_t colour = *row;
				int32_t channel = (colour & 31) - table[(blueB & 0xFF00) | (texel & 255)];
				if (channel < 0)
					channel = 0;
				int32_t packed = channel;
				channel = ((colour >> 5) & 31) - table[(greenB & 0xFF00) | ((texel >> 8) & 255)];
				if (channel < 0)
					channel = 0;
				packed += channel << 5;
				channel = ((colour >> 10) & 31) - table[(redB & 0xFF00) | ((texel >> 16) & 255)];
				if (channel < 0)
					channel = 0;
				*row = (uint16_t)(packed + (channel << 10));
			}
			++row;
			u += uStep;
			v += vStep;
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C5490
	void DrawSubtractiveGouraudSpan555(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* unusedTexture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			edgeB = edgeA;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;
		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;
		int32_t pixels = width;
		do
		{
			uint16_t colour = *row;
			int32_t channel = (colour & 31) - ((uint16_t)blueB >> 11);
			if (channel < 0)
				channel = 0;
			int32_t packed = channel;
			channel = ((colour >> 5) & 31) - ((uint16_t)greenB >> 11);
			if (channel < 0)
				channel = 0;
			packed += channel << 5;
			channel = ((colour >> 10) & 31) - ((uint16_t)redB >> 11);
			if (channel < 0)
				channel = 0;
			*row++ = (uint16_t)(packed + (channel << 10));
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C55B0
	void DrawSubtractiveGouraudSpan565(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* unusedTexture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			edgeB = edgeA;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;
		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;
		int32_t pixels = width;
		do
		{
			uint16_t colour = *row;
			int32_t channel = (colour & 31) - ((uint16_t)blueB >> 11);
			if (channel < 0)
				channel = 0;
			int32_t packed = channel;
			channel = ((colour >> 6) & 31) - ((uint16_t)greenB >> 11);
			if (channel < 0)
				channel = 0;
			packed += channel << 6;
			channel = ((colour >> 11) & 31) - ((uint16_t)redB >> 11);
			if (channel < 0)
				channel = 0;
			*row++ = (uint16_t)(packed + (channel << 11));
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C56D0
	void DrawSubtractiveTexturedSpan565(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;

		int32_t u = (int32_t)(edgeB->u * 256.0);
		if (u > 0xFF00)
			u = 0xFF00;
		u <<= 8;
		int32_t v = (int32_t)(edgeB->v * 256.0);
		if (v > 0xFF00)
			v = 0xFF00;
		v = (255 - v) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0);
		if (rightU > 255)
			rightU = 255;
		rightU <<= 8;
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		int32_t uStep = (rightU - u) / width;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightV > 255)
			rightV = 255;
		rightV = (255 - rightV) << 8;
		if (rightV > 0xFF00)
			rightV = 0xFF00;
		int32_t vStep = (rightV - v) / width;
		uint16_t* table = g_channelScaleTable;
		int32_t pixels = width;
		do
		{
			uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
			if (texel > 0xFFFFFF)
			{
				uint16_t colour = *row;
				int32_t channel = (colour & 31) - table[(blueB & 0xFF00) | (texel & 255)];
				if (channel < 0)
					channel = 0;
				int32_t packed = channel;
				channel = ((colour >> 6) & 31) - table[(greenB & 0xFF00) | ((texel >> 8) & 255)];
				if (channel < 0)
					channel = 0;
				packed += channel << 6;
				channel = ((colour >> 11) & 31) - table[(redB & 0xFF00) | ((texel >> 16) & 255)];
				if (channel < 0)
					channel = 0;
				*row = (uint16_t)(packed + (channel << 11));
			}
			++row;
			u += uStep;
			v += vStep;
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C58E0 [MODIFIED]
	void DrawAlphaTestTexturedSpan(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width == 0)
			return;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redA;
			redA = redB;
			redB = colour;
			colour = greenA;
			greenA = greenB;
			greenB = colour;
			colour = blueA;
			blueA = blueB;
			blueB = colour;
		}
		if (width < 1)
			return;

		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		row += (int32_t)edgeB->x;

		int32_t u = (int32_t)(edgeB->u * 256.0);
		if (u > 0xFF00)
			u = 0xFF00;
		u <<= 8;
		int32_t v = (int32_t)(edgeB->v * 256.0);
		if (v > 0xFF00)
			v = 0xFF00;
		v = (255 - v) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0);
		if (rightU > 255)
			rightU = 255;
		rightU <<= 8;
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		int32_t uStep = (rightU - u) / width;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightV > 255)
			rightV = 255;
		rightV = (255 - rightV) << 8;
		if (rightV > 0xFF00)
			rightV = 0xFF00;
		int32_t vStep = (rightV - v) / width;

		uint16_t* table = g_blueScaleTable;
		uint16_t* destination = row;
		int32_t pixels = width;
		do
		{
			// $BUG: The original index keeps a stale upper word, left from rightV or redB, which can read outside the texture. This index omits it.
			uint32_t texel = texture[(v & 0xFF00) | ((u >> 8) & 255)];
			if (texel > 0xFFFFFF)
			{
				uint16_t colour = table[(blueB & 0xFFFFFF00) | (texel & 255)];
				colour += table[0x10000 + ((greenB & 0xFFFFFF00) | ((texel >> 8) & 255))];
				colour += table[0x20000 + ((redB & 0xFFFFFF00) | ((texel >> 16) & 255))];
				*destination = colour;
			}
			++destination;
			u += uStep;
			v += vStep;
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		} while (--pixels);
	}

	// FUNCTION: TOY2 0x004C5AC0 [MATCHED]
	void DrawVertexAlphaTexturedSpan555(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redB;
			redB = redA;
			redA = colour;
			colour = greenB;
			greenB = greenA;
			greenA = colour;
			colour = blueB;
			blueB = blueA;
			blueA = colour;
		}
		else if (width == 0)
			return;
		row += (int32_t)edgeB->x;

		int32_t u = (int32_t)(edgeB->u * 256.0) << 8;
		int32_t leftV = (int32_t)(edgeB->v * 256.0);
		if (u > 0xFF00)
			u = 0xFF00;
		if (leftV > 255)
			leftV = 255;
		int32_t v = (255 - leftV) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0) << 8;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		if (rightV > 255)
			rightV = 255;
		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		int32_t uStep = (rightU - u) / width;
		int32_t vStep = (((255 - rightV) << 8) - v) / width;
		for (int32_t pixel = 0; pixel < width; ++pixel)
		{
			int32_t index = (u >> 8) + (v & 0xFF00);
			uint8_t* texel = (uint8_t*)&texture[index];
			int32_t blue = *texel++;
			int32_t green = *texel++;
			int32_t red = *texel++;
			if (*texel)
			{
				blue = (blue * blueB) >> 8;
				green = (green * greenB) >> 8;
				red = (red * redB) >> 8;
				uint32_t alpha = g_vertexAlpha;
				uint32_t colour = *row;
				uint32_t complement = g_vertexAlphaComplement;
				blue = (int32_t)(((colour & 31) << 3) * complement + ((alpha * blue) >> 8));
				if (blue > 0xF800)
					blue = 0xF800;
				blue >>= 11;
				green = (int32_t)(((colour >> 2) & 0xF8) * complement + ((alpha * green) >> 8));
				if (green > 0xF800)
					green = 0xF800;
				green = (green >> 6) & 0x3E0;
				red = (int32_t)(((colour >> 7) & 0xF8) * complement + ((alpha * red) >> 8));
				if (red > 0xF800)
					red = 0xF800;
				red = (red >> 1) & 0x7C00;
				*row = (uint16_t)(red + green + blue);
			}
			++row;
			u += uStep;
			v += vStep;
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		}
	}

	// FUNCTION: TOY2 0x004C5D80 [MATCHED]
	void DrawVertexAlphaGouraudSpan555(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* unusedTexture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width < 0)
		{
			edgeB = edgeA;
			width = -width;
			int32_t colour = redB;
			redB = redA;
			redA = colour;
			colour = greenB;
			greenB = greenA;
			greenA = colour;
			colour = blueB;
			blueB = blueA;
			blueA = colour;
		}
		else if (width == 0)
			return;

		uint16_t* destination = row + (int32_t)edgeB->x;
		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		for (int32_t pixel = 0; pixel < width; ++pixel)
		{
			uint32_t colour = *destination;
			int32_t blue = (int32_t)(((colour & 31) << 3) * g_vertexAlphaComplement + ((g_vertexAlpha * blueB) >> 8));
			if (blue > 0xF800)
				blue = 0xF800;
			blue >>= 11;
			int32_t green = (int32_t)(((colour >> 2) & 0xF8) * g_vertexAlphaComplement + ((g_vertexAlpha * greenB) >> 8));
			if (green > 0xF800)
				green = 0xF800;
			green = (green >> 6) & 0x3E0;
			int32_t red = (int32_t)(((colour >> 7) & 0xF8) * g_vertexAlphaComplement + ((g_vertexAlpha * redB) >> 8));
			if (red > 0xF800)
				red = 0xF800;
			red = (red >> 1) & 0x7C00;
			*destination++ = (uint16_t)(red + green + blue);
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		}
	}

	// FUNCTION: TOY2 0x004C5F00 [MATCHED]
	void DrawVertexAlphaGouraudSpan565(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* unusedTexture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width < 0)
		{
			edgeB = edgeA;
			width = -width;
			int32_t colour = redB;
			redB = redA;
			redA = colour;
			colour = greenB;
			greenB = greenA;
			greenA = colour;
			colour = blueB;
			blueB = blueA;
			blueA = colour;
		}
		else if (width == 0)
			return;

		uint16_t* destination = row + (int32_t)edgeB->x;
		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		for (int32_t pixel = 0; pixel < width; ++pixel)
		{
			uint32_t colour = *destination;
			int32_t blue = (int32_t)(((colour & 31) << 3) * g_vertexAlphaComplement + ((g_vertexAlpha * blueB) >> 8));
			if (blue > 0xF800)
				blue = 0xF800;
			blue >>= 11;
			int32_t green = (int32_t)(((colour >> 3) & 0xF8) * g_vertexAlphaComplement + ((g_vertexAlpha * greenB) >> 8));
			if (green > 0xF800)
				green = 0xF800;
			green = (green >> 5) & 0x7C0;
			int32_t red = (int32_t)(((colour >> 8) & 0xF8) * g_vertexAlphaComplement + ((g_vertexAlpha * redB) >> 8));
			if (red > 0xF800)
				red = 0xF800;
			red &= 0xF800;
			*destination++ = (uint16_t)(red + green + blue);
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		}
	}

	// FUNCTION: TOY2 0x004C6080 [MATCHED]
	void DrawVertexAlphaTexturedSpan565(
		SoftwareVertex* edgeA,
		SoftwareVertex* edgeB,
		uint16_t* row,
		uint32_t* texture,
		int32_t redA,
		int32_t greenA,
		int32_t blueA,
		int32_t redB,
		int32_t greenB,
		int32_t blueB)
	{
		int32_t width = (int32_t)edgeA->x - (int32_t)edgeB->x;
		if (width < 0)
		{
			width = -width;
			SoftwareVertex* edge = edgeA;
			edgeA = edgeB;
			edgeB = edge;
			int32_t colour = redB;
			redB = redA;
			redA = colour;
			colour = greenB;
			greenB = greenA;
			greenA = colour;
			colour = blueB;
			blueB = blueA;
			blueA = colour;
		}
		else if (width == 0)
			return;
		row += (int32_t)edgeB->x;

		int32_t u = (int32_t)(edgeB->u * 256.0) << 8;
		int32_t leftV = (int32_t)(edgeB->v * 256.0);
		if (u > 0xFF00)
			u = 0xFF00;
		if (leftV > 255)
			leftV = 255;
		int32_t v = (255 - leftV) << 8;
		int32_t rightU = (int32_t)(edgeA->u * 256.0) << 8;
		int32_t rightV = (int32_t)(edgeA->v * 256.0);
		if (rightU > 0xFF00)
			rightU = 0xFF00;
		if (rightV > 255)
			rightV = 255;
		int32_t redStep = (redA - redB) / width;
		int32_t greenStep = (greenA - greenB) / width;
		int32_t blueStep = (blueA - blueB) / width;
		int32_t uStep = (rightU - u) / width;
		int32_t vStep = (((255 - rightV) << 8) - v) / width;
		for (int32_t pixel = 0; pixel < width; ++pixel)
		{
			int32_t index = (u >> 8) + (v & 0xFF00);
			uint8_t* texel = (uint8_t*)&texture[index];
			int32_t blue = *texel++;
			int32_t green = *texel++;
			int32_t red = *texel++;
			if (*texel)
			{
				blue = (blue * blueB) >> 8;
				green = (green * greenB) >> 8;
				red = (red * redB) >> 8;
				uint32_t alpha = g_vertexAlpha;
				uint32_t colour = *row;
				uint32_t complement = g_vertexAlphaComplement;
				blue = (int32_t)(((colour & 31) << 3) * complement + ((alpha * blue) >> 8));
				if (blue > 0xF800)
					blue = 0xF800;
				blue >>= 11;
				green = (int32_t)(((colour >> 3) & 0xF8) * complement + ((alpha * green) >> 8));
				if (green > 0xF800)
					green = 0xF800;
				green = (green >> 5) & 0x7C0;
				red = (int32_t)(((colour >> 8) & 0xF8) * complement + ((alpha * red) >> 8));
				if (red > 0xF800)
					red = 0xF800;
				red &= 0xF800;
				*row = (uint16_t)(red + green + blue);
			}
			++row;
			u += uStep;
			v += vStep;
			redB += redStep;
			greenB += greenStep;
			blueB += blueStep;
		}
	}

	// FUNCTION: TOY2 0x004C6340 [MATCHED]
	void RasterizeTriangle(SoftwareVertex* vertices, uint32_t* texture)
	{
		int32_t first = 0;
		SoftwareVertex* top = vertices;
		SoftwareVertex* next = vertices + 1;
		if (next->y <= top->y)
		{
			first = 1;
			top = next;
		}
		if (next[1].y <= top->y)
			first = 2;
		SoftwareVertex* contour[4];
		if (first == 0)
		{
			contour[0] = vertices;
			contour[1] = next;
			contour[2] = vertices + 2;
			contour[3] = vertices;
		}
		else if (first == 1)
		{
			contour[0] = next;
			contour[1] = vertices + 2;
			contour[2] = vertices;
			contour[3] = next;
		}
		else
		{
			contour[0] = vertices + 2;
			contour[1] = vertices;
			contour[2] = next;
			contour[3] = vertices + 2;
		}

		SoftwareVertex** forward = contour;
		SoftwareVertex** backward = contour + 3;
		uint8_t* row = g_frameBuffer + (int32_t)(*forward)->y * g_surfacePitch;
		SoftwareVertex** forwardEnd = contour + 1;
		SoftwareVertex** backwardEnd = contour + 2;
		int32_t heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
		int32_t heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
		SoftwareVertex edgeA, edgeB;
		int32_t redA, greenA, blueA, redB, greenB, blueB;
		int32_t redStepA, greenStepA, blueStepA, redStepB, greenStepB, blueStepB;
		int32_t endRedA, endGreenA, endBlueA, endRedB, endGreenB, endBlueB;
		float xStepA, uStepA, vStepA, xStepB, uStepB, vStepB;
		UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
		redB = redA;
		greenB = greenA;
		blueB = blueA;
		UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
		UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
		edgeA = **forward;
		edgeB = **backward;

		EdgeAdvance transition;
		int32_t rows;
		if (heightA < heightB)
		{
			transition = ADVANCE_A;
			rows = heightA;
		}
		else if (heightB < heightA)
		{
			transition = ADVANCE_B;
			rows = heightB;
		}
		else
		{
			rows = heightB;
			transition = ADVANCE_BOTH;
		}
		if (rows < 0)
			return;
		if (heightA > 0)
		{
			float height = (float)heightA;
			xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
			uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
			vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
			redStepA = (endRedA - redA) / heightA;
			greenStepA = (endGreenA - greenA) / heightA;
			blueStepA = (endBlueA - blueA) / heightA;
		}
		if (heightB > 0)
		{
			float height = (float)heightB;
			xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
			uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
			vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
			redStepB = (endRedB - redB) / heightB;
			greenStepB = (endGreenB - greenB) / heightB;
			blueStepB = (endBlueB - blueB) / heightB;
		}
		do
		{
			for (int32_t remaining = rows; remaining > 0; --remaining)
			{
				g_selectedSpan(&edgeA, &edgeB, (uint16_t*)row, texture, redA, greenA, blueA, redB, greenB, blueB);
				edgeA.x += xStepA;
				edgeA.u += uStepA;
				edgeA.v += vStepA;
				edgeB.x += xStepB;
				edgeB.u += uStepB;
				edgeB.v += vStepB;
				redA += redStepA;
				greenA += greenStepA;
				blueA += blueStepA;
				redB += redStepB;
				greenB += greenStepB;
				blueB += blueStepB;
				row += g_surfacePitch;
			}
			if (transition == ADVANCE_A)
			{
				heightB -= rows;
				++forward;
				++forwardEnd;
				heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
			}
			else if (transition == ADVANCE_B)
			{
				heightA -= rows;
				--backward;
				--backwardEnd;
				heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
			}
			else
			{
				++forward;
				++forwardEnd;
				--backward;
				--backwardEnd;
				heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
				heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
			}
			EdgeAdvance nextTransition;
			if (heightA < heightB)
			{
				nextTransition = ADVANCE_A;
				rows = heightA;
			}
			else if (heightB < heightA)
			{
				nextTransition = ADVANCE_B;
				rows = heightB;
			}
			else
			{
				rows = heightB;
				nextTransition = ADVANCE_BOTH;
			}
			if (rows < 0)
				return;
			if (transition == ADVANCE_A)
			{
				edgeA = **forward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
					vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			else if (transition == ADVANCE_B)
			{
				edgeB = **backward;
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
					vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
			}
			else
			{
				edgeA = **forward;
				edgeB = **backward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
					vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
					vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			transition = nextTransition;
		} while (forward < backward);
	}

	// FUNCTION: TOY2 0x004C6B80
	void DrawTexturedQuad(SoftwareVertex* vertices, uint32_t* texture)
	{
		int32_t first = 0;
		SoftwareVertex* top = vertices;
		SoftwareVertex* next = vertices + 1;
		if (next->y <= top->y)
		{
			first = 1;
			top = next;
		}
		++next;
		if (next->y <= top->y)
		{
			first = 2;
			top = next;
		}
		if (next[1].y <= top->y)
			first = 3;
		SoftwareVertex* contour[5];
		switch (first)
		{
			case 0:
				contour[0] = vertices;
				contour[1] = vertices + 1;
				contour[2] = vertices + 2;
				contour[3] = vertices + 3;
				contour[4] = vertices;
				break;
			case 1:
				contour[0] = vertices + 1;
				contour[1] = vertices + 2;
				contour[2] = vertices + 3;
				contour[3] = vertices;
				contour[4] = vertices + 1;
				break;
			case 2:
				contour[0] = vertices + 2;
				contour[1] = vertices + 3;
				contour[2] = vertices;
				contour[3] = vertices + 1;
				contour[4] = vertices + 2;
				break;
			case 3:
				contour[0] = vertices + 3;
				contour[1] = vertices;
				contour[2] = vertices + 1;
				contour[3] = vertices + 2;
				contour[4] = vertices + 3;
				break;
		}

		SoftwareVertex** forward = contour;
		SoftwareVertex** backward = contour + 4;
		uint8_t* row = g_frameBuffer + (int32_t)(*forward)->y * g_surfacePitch;
		SoftwareVertex** forwardEnd = contour + 1;
		SoftwareVertex** backwardEnd = contour + 3;
		int32_t heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
		int32_t heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
		SoftwareVertex edgeA, edgeB;
		int32_t redA, greenA, blueA, redB, greenB, blueB;
		int32_t redStepA, greenStepA, blueStepA, redStepB, greenStepB, blueStepB;
		int32_t endRedA, endGreenA, endBlueA, endRedB, endGreenB, endBlueB;
		float xStepA, uStepA, vStepA, xStepB, uStepB, vStepB;
		UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
		redB = redA;
		greenB = greenA;
		blueB = blueA;
		UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
		UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
		edgeA = **forward;
		edgeB = **backward;

		EdgeAdvance transition;
		int32_t rows;
		if (heightA < heightB)
		{
			transition = ADVANCE_A;
			rows = heightA;
		}
		else if (heightB < heightA)
		{
			transition = ADVANCE_B;
			rows = heightB;
		}
		else
		{
			rows = heightB;
			transition = ADVANCE_BOTH;
		}
		if (rows < 0)
			return;
		if (heightA > 0)
		{
			float height = (float)heightA;
			xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
			uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
			vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
			redStepA = (endRedA - redA) / heightA;
			greenStepA = (endGreenA - greenA) / heightA;
			blueStepA = (endBlueA - blueA) / heightA;
		}
		if (heightB > 0)
		{
			float height = (float)heightB;
			xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
			uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
			vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
			redStepB = (endRedB - redB) / heightB;
			greenStepB = (endGreenB - greenB) / heightB;
			blueStepB = (endBlueB - blueB) / heightB;
		}
		do
		{
			for (int32_t remaining = rows; remaining > 0; --remaining)
			{
				int32_t rightRed = redA, rightGreen = greenA, rightBlue = blueA;
				int32_t red = redB, green = greenB, blue = blueB;
				SoftwareVertex* left = &edgeB;
				SoftwareVertex* right = &edgeA;
				int32_t width = (int32_t)edgeA.x - (int32_t)edgeB.x;
				if (width != 0)
				{
					int32_t redStep, greenStep, blueStep;
					if (width < 0)
					{
						SoftwareVertex* edge = right;
						right = left;
						left = edge;
						width = -width;
						redStep = rightRed;
						rightRed = red;
						red = redStep;
						redStep = rightGreen;
						rightGreen = green;
						green = redStep;
						redStep = rightBlue;
						rightBlue = blue;
						blue = redStep;
					}
					int32_t pairs = width >> 1;
					if (pairs > 0)
					{
						redStep = (rightRed - red) / pairs;
						greenStep = (rightGreen - green) / pairs;
						blueStep = (rightBlue - blue) / pairs;
					}
					int32_t leftX = (int32_t)left->x;
					int32_t rightX = (int32_t)right->x;
					uint16_t* destination = (uint16_t*)row + leftX;
					int32_t u = (int32_t)(left->u * 256.0);
					if (u > 255)
						u = 255;
					u <<= 8;
					int32_t rightU = (int32_t)(right->u * 256.0);
					if (rightU > 255)
						rightU = 255;
					int32_t uStep = ((rightU << 8) - u) / width;
					int32_t v = (int32_t)(left->v * 256.0);
					if (v >= 255)
						v = 0;
					else
						v = (255 - v) << 8;
					int32_t rightV = (int32_t)(right->v * 256.0);
					if (rightV >= 255)
						rightV = 0;
					else
						rightV = (255 - rightV) << 8;
					int32_t vStep = (rightV - v) / width;
					uint16_t* table = g_blueScaleTable;
					if (leftX & 1)
					{
						uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
						uint16_t colour = table[(blue & 0xFFFFFF00) | (texel & 255)];
						colour += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
						colour += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
						*destination++ = colour;
						pairs = ((uint32_t)width - 1) >> 1;
						u += uStep;
						v += vStep;
					}
					uint32_t* pairedDestination = (uint32_t*)destination;
					for (; pairs != 0; --pairs)
					{
						uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
						uint16_t firstPixel = table[(blue & 0xFFFFFF00) | (texel & 255)];
						firstPixel += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
						firstPixel += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
						u += uStep;
						v += vStep;
						texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
						uint16_t secondPixel = table[(blue & 0xFFFFFF00) | (texel & 255)];
						secondPixel += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
						secondPixel += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
						*pairedDestination++ = firstPixel | ((uint32_t)secondPixel << 16);
						u += uStep;
						v += vStep;
						red += redStep;
						green += greenStep;
						blue += blueStep;
					}
					if (rightX & 1)
					{
						uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
						uint16_t colour = table[(blue & 0xFFFFFF00) | (texel & 255)];
						colour += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
						colour += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
						*(uint16_t*)pairedDestination = colour;
					}
				}
				edgeA.x += xStepA;
				edgeA.u += uStepA;
				edgeA.v += vStepA;
				edgeB.x += xStepB;
				edgeB.u += uStepB;
				edgeB.v += vStepB;
				redA += redStepA;
				greenA += greenStepA;
				blueA += blueStepA;
				redB += redStepB;
				greenB += greenStepB;
				blueB += blueStepB;
				row += g_surfacePitch;
			}
			switch (transition)
			{
				case ADVANCE_A:
					heightB -= rows;
					++forward;
					++forwardEnd;
					heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
					break;
				case ADVANCE_B:
					heightA -= rows;
					--backward;
					--backwardEnd;
					heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
					break;
				case ADVANCE_BOTH:
					++forward;
					++forwardEnd;
					--backward;
					--backwardEnd;
					heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
					heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
					break;
			}
			EdgeAdvance nextTransition;
			if (heightA < heightB)
			{
				nextTransition = ADVANCE_A;
				rows = heightA;
			}
			else if (heightB < heightA)
			{
				nextTransition = ADVANCE_B;
				rows = heightB;
			}
			else
			{
				rows = heightB;
				nextTransition = ADVANCE_BOTH;
			}
			if (rows < 0)
				return;
			if (transition == ADVANCE_A)
			{
				edgeA = **forward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
					vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			else if (transition == ADVANCE_B)
			{
				edgeB = **backward;
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
					vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
			}
			else
			{
				edgeA = **forward;
				edgeB = **backward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
					vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
					vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			transition = nextTransition;
		} while (forward < backward);
	}

	// FUNCTION: TOY2 0x004C7630
	void DrawTexturedQuadReducedSampling(SoftwareVertex* vertices, uint32_t* texture)
	{
		int32_t first = 0;
		SoftwareVertex* top = vertices;
		SoftwareVertex* next = vertices + 1;
		if (next->y <= top->y)
		{
			first = 1;
			top = next;
		}
		++next;
		if (next->y <= top->y)
		{
			first = 2;
			top = next;
		}
		if (next[1].y <= top->y)
			first = 3;
		SoftwareVertex* contour[5];
		switch (first)
		{
			case 0:
				contour[0] = vertices;
				contour[1] = vertices + 1;
				contour[2] = vertices + 2;
				contour[3] = vertices + 3;
				contour[4] = vertices;
				break;
			case 1:
				contour[0] = vertices + 1;
				contour[1] = vertices + 2;
				contour[2] = vertices + 3;
				contour[3] = vertices;
				contour[4] = vertices + 1;
				break;
			case 2:
				contour[0] = vertices + 2;
				contour[1] = vertices + 3;
				contour[2] = vertices;
				contour[3] = vertices + 1;
				contour[4] = vertices + 2;
				break;
			case 3:
				contour[0] = vertices + 3;
				contour[1] = vertices;
				contour[2] = vertices + 1;
				contour[3] = vertices + 2;
				contour[4] = vertices + 3;
				break;
		}

		SoftwareVertex** forward = contour;
		SoftwareVertex** backward = contour + 4;
		uint8_t* row = g_frameBuffer + (int32_t)(*forward)->y * g_surfacePitch;
		SoftwareVertex** forwardEnd = contour + 1;
		SoftwareVertex** backwardEnd = contour + 3;
		int32_t heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
		int32_t heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
		SoftwareVertex edgeA, edgeB;
		int32_t redA, greenA, blueA, redB, greenB, blueB;
		int32_t redStepA, greenStepA, blueStepA, redStepB, greenStepB, blueStepB;
		int32_t endRedA, endGreenA, endBlueA, endRedB, endGreenB, endBlueB;
		float xStepA, uStepA, vStepA, xStepB, uStepB, vStepB;
		UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
		redB = redA;
		greenB = greenA;
		blueB = blueA;
		UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
		UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
		edgeA = **forward;
		edgeB = **backward;

		EdgeAdvance transition;
		int32_t rows;
		if (heightA < heightB)
		{
			transition = ADVANCE_A;
			rows = heightA;
		}
		else if (heightB < heightA)
		{
			transition = ADVANCE_B;
			rows = heightB;
		}
		else
		{
			rows = heightB;
			transition = ADVANCE_BOTH;
		}
		if (rows < 0)
			return;
		if (heightA > 0)
		{
			float height = (float)heightA;
			xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
			uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
			vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
			redStepA = (endRedA - redA) / heightA;
			greenStepA = (endGreenA - greenA) / heightA;
			blueStepA = (endBlueA - blueA) / heightA;
		}
		if (heightB > 0)
		{
			float height = (float)heightB;
			xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
			uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
			vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
			redStepB = (endRedB - redB) / heightB;
			greenStepB = (endGreenB - greenB) / heightB;
			blueStepB = (endBlueB - blueB) / heightB;
		}
		do
		{
			for (int32_t remaining = rows; remaining > 0; --remaining)
			{
				int32_t rightRed = redA, rightGreen = greenA, rightBlue = blueA;
				int32_t red = redB, green = greenB, blue = blueB;
				SoftwareVertex* left = &edgeB;
				SoftwareVertex* right = &edgeA;
				int32_t width = (int32_t)edgeA.x - (int32_t)edgeB.x;
				if (width != 0)
				{
					int32_t redStep, greenStep, blueStep;
					if (width < 0)
					{
						SoftwareVertex* edge = right;
						right = left;
						left = edge;
						width = -width;
						redStep = rightRed;
						rightRed = red;
						red = redStep;
						redStep = rightGreen;
						rightGreen = green;
						green = redStep;
						redStep = rightBlue;
						rightBlue = blue;
						blue = redStep;
					}
					int32_t pairs = width >> 1;
					if (pairs > 0)
					{
						redStep = (rightRed - red) / pairs;
						greenStep = (rightGreen - green) / pairs;
						blueStep = (rightBlue - blue) / pairs;
					}
					int32_t leftX = (int32_t)left->x;
					int32_t rightX = (int32_t)right->x;
					uint16_t* destination = (uint16_t*)row + leftX;
					int32_t u = (int32_t)(left->u * 256.0);
					if (u > 255)
						u = 255;
					u <<= 8;
					int32_t v = (int32_t)(left->v * 256.0);
					if (v > 255)
						v = 255;
					v = (255 - v) << 8;
					int32_t rightU = (int32_t)(right->u * 256.0);
					if (rightU > 255)
						rightU = 255;
					int32_t uStep = ((rightU << 8) - u) / width;
					int32_t rightV = (int32_t)(right->v * 256.0);
					if (rightV > 255)
						rightV = 255;
					int32_t vStep = (((255 - rightV) << 8) - v) / width;
					int32_t uPairStep = uStep * 2;
					int32_t vPairStep = vStep * 2;
					uint16_t* table = g_blueScaleTable;
					if (leftX & 1)
					{
						uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
						uint16_t colour = table[(blue & 0xFFFFFF00) | (texel & 255)];
						colour += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
						colour += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
						*destination++ = colour;
						pairs = ((uint32_t)width - 1) >> 1;
						u += uStep;
						v += vStep;
					}
					uint32_t* pairedDestination = (uint32_t*)destination;
					for (; pairs != 0; --pairs)
					{
						uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
						uint16_t colour = table[(blue & 0xFFFFFF00) | (texel & 255)];
						colour += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
						colour += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
						*pairedDestination++ = colour | ((uint32_t)colour << 16);
						v += vPairStep;
						u += uPairStep;
						red += redStep;
						green += greenStep;
						blue += blueStep;
					}
					if (rightX & 1)
					{
						uint32_t texel = texture[(v & 0xFFFFFF00) | ((u >> 8) & 255)];
						uint16_t colour = table[(blue & 0xFFFFFF00) | (texel & 255)];
						colour += table[0x10000 + ((green & 0xFFFFFF00) | ((texel >> 8) & 255))];
						colour += table[0x20000 + ((red & 0xFFFFFF00) | ((texel >> 16) & 255))];
						*(uint16_t*)pairedDestination = colour;
					}
				}
				edgeA.x += xStepA;
				edgeA.u += uStepA;
				edgeA.v += vStepA;
				edgeB.x += xStepB;
				edgeB.u += uStepB;
				edgeB.v += vStepB;
				redA += redStepA;
				greenA += greenStepA;
				blueA += blueStepA;
				redB += redStepB;
				greenB += greenStepB;
				blueB += blueStepB;
				row += g_surfacePitch;
			}
			switch (transition)
			{
				case ADVANCE_A:
					heightB -= rows;
					++forward;
					++forwardEnd;
					heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
					break;
				case ADVANCE_B:
					heightA -= rows;
					--backward;
					--backwardEnd;
					heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
					break;
				case ADVANCE_BOTH:
					++forward;
					++forwardEnd;
					--backward;
					--backwardEnd;
					heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
					heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
					break;
			}
			EdgeAdvance nextTransition;
			if (heightA < heightB)
			{
				nextTransition = ADVANCE_A;
				rows = heightA;
			}
			else if (heightB < heightA)
			{
				nextTransition = ADVANCE_B;
				rows = heightB;
			}
			else
			{
				rows = heightB;
				nextTransition = ADVANCE_BOTH;
			}
			if (rows < 0)
				return;
			if (transition == ADVANCE_A)
			{
				edgeA = **forward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
					vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			else if (transition == ADVANCE_B)
			{
				edgeB = **backward;
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
					vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
			}
			else
			{
				edgeA = **forward;
				edgeB = **backward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
					vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
					vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			transition = nextTransition;
		} while (forward < backward);
	}

	// FUNCTION: TOY2 0x004C80D0
	void DrawGouraudQuad555(SoftwareVertex* vertices)
	{
		int32_t first = 0;
		SoftwareVertex* top = vertices;
		SoftwareVertex* next = vertices + 1;
		if (next->y <= top->y)
		{
			first = 1;
			top = next;
		}
		++next;
		if (next->y <= top->y)
		{
			first = 2;
			top = next;
		}
		if (next[1].y <= top->y)
			first = 3;

		SoftwareVertex* contour[5];
		switch (first)
		{
			case 0:
				contour[0] = vertices;
				contour[1] = vertices + 1;
				contour[2] = vertices + 2;
				contour[3] = vertices + 3;
				contour[4] = vertices;
				break;
			case 1:
				contour[0] = vertices + 1;
				contour[1] = vertices + 2;
				contour[2] = vertices + 3;
				contour[3] = vertices;
				contour[4] = vertices + 1;
				break;
			case 2:
				contour[0] = vertices + 2;
				contour[1] = vertices + 3;
				contour[2] = vertices;
				contour[3] = vertices + 1;
				contour[4] = vertices + 2;
				break;
			case 3:
				contour[0] = vertices + 3;
				contour[1] = vertices;
				contour[2] = vertices + 1;
				contour[3] = vertices + 2;
				contour[4] = vertices + 3;
				break;
		}

		SoftwareVertex** forward = contour;
		SoftwareVertex** backward = contour + 4;
		uint8_t* row = g_frameBuffer + (int32_t)(*forward)->y * g_surfacePitch;
		SoftwareVertex** forwardEnd = contour + 1;
		SoftwareVertex** backwardEnd = contour + 3;
		int32_t heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
		int32_t heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
		int32_t redA, greenA, blueA, redB, greenB, blueB;
		int32_t endRedA, endGreenA, endBlueA, endRedB, endGreenB, endBlueB;
		UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
		redB = redA;
		greenB = greenA;
		blueB = blueA;
		UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
		UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
		SoftwareVertex edgeA, edgeB;
		edgeA = **forward;
		edgeB = **backward;
		EdgeAdvance transition;
		int32_t rows;
		if (heightA < heightB)
		{
			transition = ADVANCE_A;
			rows = heightA;
		}
		else if (heightB < heightA)
		{
			transition = ADVANCE_B;
			rows = heightB;
		}
		else
		{
			rows = heightB;
			transition = ADVANCE_BOTH;
		}
		if (rows < 0)
			return;
		float xStepA, xStepB;
		int32_t redStepA, greenStepA, blueStepA, redStepB, greenStepB, blueStepB;
		if (heightA > 0)
		{
			float height = (float)heightA;
			xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
			redStepA = (endRedA - redA) / heightA;
			greenStepA = (endGreenA - greenA) / heightA;
			blueStepA = (endBlueA - blueA) / heightA;
		}
		if (heightB > 0)
		{
			float height = (float)heightB;
			xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
			redStepB = (endRedB - redB) / heightB;
			greenStepB = (endGreenB - greenB) / heightB;
			blueStepB = (endBlueB - blueB) / heightB;
		}

		do
		{
			for (int32_t remaining = rows; remaining > 0; --remaining)
			{
				int32_t rightRed = redA, rightGreen = greenA, rightBlue = blueA;
				int32_t red = redB, green = greenB, blue = blueB;
				SoftwareVertex* left = &edgeB;
				SoftwareVertex* right = &edgeA;
				int32_t width = (int32_t)edgeA.x - (int32_t)edgeB.x;
				if (width != 0)
				{
					int32_t redStep, greenStep, blueStep;
					if (width < 0)
					{
						SoftwareVertex* edge = right;
						right = left;
						left = edge;
						width = -width;
						redStep = rightRed;
						rightRed = red;
						red = redStep;
						redStep = rightGreen;
						rightGreen = green;
						green = redStep;
						redStep = rightBlue;
						rightBlue = blue;
						blue = redStep;
					}
					int32_t pairs = width >> 1;
					if (pairs > 0)
					{
						redStep = (rightRed - red) / pairs;
						greenStep = (rightGreen - green) / pairs;
						blueStep = (rightBlue - blue) / pairs;
					}
					int32_t leftX = (int32_t)left->x;
					int32_t rightX = (int32_t)right->x;
					uint16_t* destination = (uint16_t*)row + leftX;
					if (leftX & 1)
					{
						*destination++ = (uint16_t)(((blue & 0xF800) >> 11) + ((green & 0xF800) >> 6) + ((red & 0xF800) >> 1));
						pairs = ((uint32_t)width - 1) >> 1;
					}
					uint32_t* pairedDestination = (uint32_t*)destination;
					for (; pairs != 0; --pairs)
					{
						uint32_t colour = (((uint32_t)blue >> 11) + ((green & 0xF800) >> 6) + ((red & 0xF800) >> 1)) & 0xFFFF;
						*pairedDestination++ = colour | (colour << 16);
						red += redStep;
						green += greenStep;
						blue += blueStep;
					}
					if (rightX & 1)
						*(uint16_t*)pairedDestination = (uint16_t)(((blue & 0xF800) >> 11) + ((green & 0xF800) >> 6) + ((red & 0xF800) >> 1));
				}
				edgeA.x += xStepA;
				edgeB.x += xStepB;
				redA += redStepA;
				greenA += greenStepA;
				blueA += blueStepA;
				redB += redStepB;
				greenB += greenStepB;
				blueB += blueStepB;
				row += g_surfacePitch;
			}
			switch (transition)
			{
				case ADVANCE_A:
					heightB -= rows;
					++forward;
					++forwardEnd;
					heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
					break;
				case ADVANCE_B:
					heightA -= rows;
					--backward;
					--backwardEnd;
					heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
					break;
				case ADVANCE_BOTH:
					++forward;
					++forwardEnd;
					--backward;
					--backwardEnd;
					heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
					heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
					break;
			}
			EdgeAdvance nextTransition;
			if (heightA < heightB)
			{
				nextTransition = ADVANCE_A;
				rows = heightA;
			}
			else if (heightB < heightA)
			{
				nextTransition = ADVANCE_B;
				rows = heightB;
			}
			else
			{
				rows = heightB;
				nextTransition = ADVANCE_BOTH;
			}
			if (rows < 0)
				return;
			if (transition == ADVANCE_A)
			{
				edgeA = **forward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			else if (transition == ADVANCE_B)
			{
				edgeB = **backward;
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
			}
			else
			{
				edgeA = **forward;
				edgeB = **backward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			transition = nextTransition;
		} while (forward < backward);
	}

	// FUNCTION: TOY2 0x004C8930
	void DrawGouraudQuad565(SoftwareVertex* vertices)
	{
		int32_t first = 0;
		SoftwareVertex* top = vertices;
		SoftwareVertex* next = vertices + 1;
		if (next->y <= top->y)
		{
			first = 1;
			top = next;
		}
		++next;
		if (next->y <= top->y)
		{
			first = 2;
			top = next;
		}
		if (next[1].y <= top->y)
			first = 3;

		SoftwareVertex* contour[5];
		switch (first)
		{
			case 0:
				contour[0] = vertices;
				contour[1] = vertices + 1;
				contour[2] = vertices + 2;
				contour[3] = vertices + 3;
				contour[4] = vertices;
				break;
			case 1:
				contour[0] = vertices + 1;
				contour[1] = vertices + 2;
				contour[2] = vertices + 3;
				contour[3] = vertices;
				contour[4] = vertices + 1;
				break;
			case 2:
				contour[0] = vertices + 2;
				contour[1] = vertices + 3;
				contour[2] = vertices;
				contour[3] = vertices + 1;
				contour[4] = vertices + 2;
				break;
			case 3:
				contour[0] = vertices + 3;
				contour[1] = vertices;
				contour[2] = vertices + 1;
				contour[3] = vertices + 2;
				contour[4] = vertices + 3;
				break;
		}

		SoftwareVertex** forward = contour;
		SoftwareVertex** backward = contour + 4;
		uint8_t* row = g_frameBuffer + (int32_t)(*forward)->y * g_surfacePitch;
		SoftwareVertex** forwardEnd = contour + 1;
		SoftwareVertex** backwardEnd = contour + 3;
		int32_t heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
		int32_t heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
		int32_t redA, greenA, blueA, redB, greenB, blueB;
		int32_t endRedA, endGreenA, endBlueA, endRedB, endGreenB, endBlueB;
		UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
		redB = redA;
		greenB = greenA;
		blueB = blueA;
		UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
		UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
		SoftwareVertex edgeA, edgeB;
		edgeA = **forward;
		edgeB = **backward;
		EdgeAdvance transition;
		int32_t rows;
		if (heightA < heightB)
		{
			transition = ADVANCE_A;
			rows = heightA;
		}
		else if (heightB < heightA)
		{
			transition = ADVANCE_B;
			rows = heightB;
		}
		else
		{
			rows = heightB;
			transition = ADVANCE_BOTH;
		}
		if (rows < 0)
			return;
		float xStepA, xStepB;
		int32_t redStepA, greenStepA, blueStepA, redStepB, greenStepB, blueStepB;
		if (heightA > 0)
		{
			float height = (float)heightA;
			xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
			redStepA = (endRedA - redA) / heightA;
			greenStepA = (endGreenA - greenA) / heightA;
			blueStepA = (endBlueA - blueA) / heightA;
		}
		if (heightB > 0)
		{
			float height = (float)heightB;
			xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
			redStepB = (endRedB - redB) / heightB;
			greenStepB = (endGreenB - greenB) / heightB;
			blueStepB = (endBlueB - blueB) / heightB;
		}

		do
		{
			for (int32_t remaining = rows; remaining > 0; --remaining)
			{
				int32_t rightRed = redA, rightGreen = greenA, rightBlue = blueA;
				int32_t red = redB, green = greenB, blue = blueB;
				SoftwareVertex* left = &edgeB;
				SoftwareVertex* right = &edgeA;
				int32_t width = (int32_t)edgeA.x - (int32_t)edgeB.x;
				if (width != 0)
				{
					int32_t redStep, greenStep, blueStep;
					if (width < 0)
					{
						SoftwareVertex* edge = right;
						right = left;
						left = edge;
						width = -width;
						redStep = rightRed;
						rightRed = red;
						red = redStep;
						redStep = rightGreen;
						rightGreen = green;
						green = redStep;
						redStep = rightBlue;
						rightBlue = blue;
						blue = redStep;
					}
					int32_t pairs = width >> 1;
					if (pairs > 0)
					{
						redStep = (rightRed - red) / pairs;
						greenStep = (rightGreen - green) / pairs;
						blueStep = (rightBlue - blue) / pairs;
					}
					int32_t leftX = (int32_t)left->x;
					int32_t rightX = (int32_t)right->x;
					uint16_t* destination = (uint16_t*)row + leftX;
					if (leftX & 1)
					{
						*destination++ = (uint16_t)(((uint32_t)blue >> 11) + ((green & 0xF800) >> 5) + (red & 0xF800));
						pairs = ((uint32_t)width - 1) >> 1;
					}
					uint32_t* pairedDestination = (uint32_t*)destination;
					for (; pairs != 0; --pairs)
					{
						uint32_t colour = ((blue & 0xF800) >> 11) + ((green & 0xF800) >> 5) + (red & 0xF800);
						*pairedDestination++ = colour | (colour << 16);
						red += redStep;
						green += greenStep;
						blue += blueStep;
					}
					if (rightX & 1)
						*(uint16_t*)pairedDestination = (uint16_t)(((blue & 0xF800) >> 11) + ((green & 0xF800) >> 5) + (red & 0xF800));
				}
				edgeA.x += xStepA;
				edgeB.x += xStepB;
				redA += redStepA;
				greenA += greenStepA;
				blueA += blueStepA;
				redB += redStepB;
				greenB += greenStepB;
				blueB += blueStepB;
				row += g_surfacePitch;
			}
			switch (transition)
			{
				case ADVANCE_A:
					heightB -= rows;
					++forward;
					++forwardEnd;
					heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
					break;
				case ADVANCE_B:
					heightA -= rows;
					--backward;
					--backwardEnd;
					heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
					break;
				case ADVANCE_BOTH:
					++forward;
					++forwardEnd;
					--backward;
					--backwardEnd;
					heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
					heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
					break;
			}
			EdgeAdvance nextTransition;
			if (heightA < heightB)
			{
				nextTransition = ADVANCE_A;
				rows = heightA;
			}
			else if (heightB < heightA)
			{
				nextTransition = ADVANCE_B;
				rows = heightB;
			}
			else
			{
				rows = heightB;
				nextTransition = ADVANCE_BOTH;
			}
			if (rows < 0)
				return;
			if (transition == ADVANCE_A)
			{
				edgeA = **forward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			else if (transition == ADVANCE_B)
			{
				edgeB = **backward;
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
			}
			else
			{
				edgeA = **forward;
				edgeB = **backward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			transition = nextTransition;
		} while (forward < backward);
	}

	// FUNCTION: TOY2 0x004C9190 [MATCHED]
	void RasterizeQuad(SoftwareVertex* vertices, uint32_t* texture)
	{
		int32_t first = 0;
		SoftwareVertex* top = vertices;
		SoftwareVertex* next = vertices + 1;
		if (next->y <= top->y)
		{
			first = 1;
			top = next;
		}
		++next;
		if (next->y <= top->y)
		{
			first = 2;
			top = next;
		}
		if (next[1].y <= top->y)
			first = 3;
		SoftwareVertex* contour[5];
		switch (first)
		{
			case 0:
				contour[0] = vertices;
				contour[1] = vertices + 1;
				contour[2] = vertices + 2;
				contour[3] = vertices + 3;
				contour[4] = vertices;
				break;
			case 1:
				contour[0] = vertices + 1;
				contour[1] = vertices + 2;
				contour[2] = vertices + 3;
				contour[3] = vertices;
				contour[4] = vertices + 1;
				break;
			case 2:
				contour[0] = vertices + 2;
				contour[1] = vertices + 3;
				contour[2] = vertices;
				contour[3] = vertices + 1;
				contour[4] = vertices + 2;
				break;
			case 3:
				contour[0] = vertices + 3;
				contour[1] = vertices;
				contour[2] = vertices + 1;
				contour[3] = vertices + 2;
				contour[4] = vertices + 3;
				break;
		}

		SoftwareVertex** forward = contour;
		SoftwareVertex** backward = contour + 4;
		uint8_t* row = g_frameBuffer + (int32_t)(*forward)->y * g_surfacePitch;
		SoftwareVertex** forwardEnd = contour + 1;
		SoftwareVertex** backwardEnd = contour + 3;
		int32_t heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
		int32_t heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
		SoftwareVertex edgeA, edgeB;
		int32_t redA, greenA, blueA, redB, greenB, blueB;
		int32_t redStepA, greenStepA, blueStepA, redStepB, greenStepB, blueStepB;
		int32_t endRedA, endGreenA, endBlueA, endRedB, endGreenB, endBlueB;
		float xStepA, uStepA, vStepA, xStepB, uStepB, vStepB;
		UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
		redB = redA;
		greenB = greenA;
		blueB = blueA;
		UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
		UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
		edgeA = **forward;
		edgeB = **backward;

		EdgeAdvance transition;
		int32_t rows;
		if (heightA < heightB)
		{
			transition = ADVANCE_A;
			rows = heightA;
		}
		else if (heightB < heightA)
		{
			transition = ADVANCE_B;
			rows = heightB;
		}
		else
		{
			rows = heightB;
			transition = ADVANCE_BOTH;
		}
		if (rows < 0)
			return;
		if (heightA > 0)
		{
			float height = (float)heightA;
			xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
			uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
			vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
			redStepA = (endRedA - redA) / heightA;
			greenStepA = (endGreenA - greenA) / heightA;
			blueStepA = (endBlueA - blueA) / heightA;
		}
		if (heightB > 0)
		{
			float height = (float)heightB;
			xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
			uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
			vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
			redStepB = (endRedB - redB) / heightB;
			greenStepB = (endGreenB - greenB) / heightB;
			blueStepB = (endBlueB - blueB) / heightB;
		}
		do
		{
			for (int32_t remaining = rows; remaining > 0; --remaining)
			{
				g_selectedSpan(&edgeA, &edgeB, (uint16_t*)row, texture, redA, greenA, blueA, redB, greenB, blueB);
				edgeA.x += xStepA;
				edgeA.u += uStepA;
				edgeA.v += vStepA;
				edgeB.x += xStepB;
				edgeB.u += uStepB;
				edgeB.v += vStepB;
				redA += redStepA;
				greenA += greenStepA;
				blueA += blueStepA;
				redB += redStepB;
				greenB += greenStepB;
				blueB += blueStepB;
				row += g_surfacePitch;
			}
			if (transition == ADVANCE_A)
			{
				heightB -= rows;
				++forward;
				++forwardEnd;
				heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
			}
			else if (transition == ADVANCE_B)
			{
				heightA -= rows;
				--backward;
				--backwardEnd;
				heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
			}
			else
			{
				++forward;
				++forwardEnd;
				--backward;
				--backwardEnd;
				heightB = (int32_t)(*backwardEnd)->y - (int32_t)(*backward)->y;
				heightA = (int32_t)(*forwardEnd)->y - (int32_t)(*forward)->y;
			}
			EdgeAdvance nextTransition;
			if (heightA < heightB)
			{
				nextTransition = ADVANCE_A;
				rows = heightA;
			}
			else if (heightB < heightA)
			{
				nextTransition = ADVANCE_B;
				rows = heightB;
			}
			else
			{
				rows = heightB;
				nextTransition = ADVANCE_BOTH;
			}
			if (rows < 0)
				return;
			if (transition == ADVANCE_A)
			{
				edgeA = **forward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
					vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			else if (transition == ADVANCE_B)
			{
				edgeB = **backward;
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
					vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
			}
			else
			{
				edgeA = **forward;
				edgeB = **backward;
				UnpackColourToFixedRGB((*forward)->diffuse, &redA, &greenA, &blueA);
				UnpackColourToFixedRGB((*forwardEnd)->diffuse, &endRedA, &endGreenA, &endBlueA);
				UnpackColourToFixedRGB((*backward)->diffuse, &redB, &greenB, &blueB);
				UnpackColourToFixedRGB((*backwardEnd)->diffuse, &endRedB, &endGreenB, &endBlueB);
				if (heightB > 0)
				{
					float height = (float)heightB;
					xStepB = ((*backwardEnd)->x - (*backward)->x) / height;
					uStepB = ((*backwardEnd)->u - (*backward)->u) / height;
					vStepB = ((*backwardEnd)->v - (*backward)->v) / height;
					redStepB = (endRedB - redB) / heightB;
					greenStepB = (endGreenB - greenB) / heightB;
					blueStepB = (endBlueB - blueB) / heightB;
				}
				if (heightA > 0)
				{
					float height = (float)heightA;
					xStepA = ((*forwardEnd)->x - (*forward)->x) / height;
					uStepA = ((*forwardEnd)->u - (*forward)->u) / height;
					vStepA = ((*forwardEnd)->v - (*forward)->v) / height;
					redStepA = (endRedA - redA) / heightA;
					greenStepA = (endGreenA - greenA) / heightA;
					blueStepA = (endBlueA - blueA) / heightA;
				}
			}
			transition = nextTransition;
		} while (forward < backward);
	}

	// FUNCTION: TOY2 0x004C9A50 [MATCHED]
	void DrawDepthPolygon(SoftwarePolygon* polygon, int32_t unusedCount, uint32_t unusedFlags, uint32_t* unusedTexture, int32_t unusedBand)
	{
		int32_t mode = g_pixelMode;
		uint32_t* texture = polygon->texture;
		uint32_t flags = polygon->flags;
		int32_t band = polygon->band;
		int32_t count = polygon->count;
		if (mode == 0)
		{
			if (! texture)
			{
				if (flags & Renderer::RENDER_ALPHA_CUSTOM)
					g_selectedSpan = DrawAdditiveGouraudSpan555;
				else if (flags & Renderer::RENDER_ALPHA_ALT)
					g_selectedSpan = DrawSubtractiveGouraudSpan555;
				else if (flags & Renderer::RENDER_ALPHA_DEFAULT)
				{
					g_vertexAlpha = polygon->vertices[0].diffuse >> 24;
					if (g_vertexAlpha == 255)
						g_selectedSpan = DrawGouraudSpan555;
					else
					{
						g_selectedSpan = DrawVertexAlphaGouraudSpan555;
						g_vertexAlphaComplement = 255 - g_vertexAlpha;
					}
				}
				else if (count == 4)
				{
					DrawGouraudQuad555(polygon->vertices);
					return;
				}
				else
					g_selectedSpan = DrawGouraudSpan555;
			}
			else
			{
				if (flags & Renderer::RENDER_ALPHA_CUSTOM)
					g_selectedSpan = DrawAdditiveTexturedSpan555;
				else if (flags & Renderer::RENDER_ALPHA_ALT)
					g_selectedSpan = DrawSubtractiveTexturedSpan555;
				else if (flags & Renderer::RENDER_ALPHA_DEFAULT)
				{
					g_vertexAlpha = polygon->vertices[0].diffuse >> 24;
					if (g_vertexAlpha == 255)
						g_selectedSpan = DrawAlphaTestTexturedSpan;
					else
					{
						g_selectedSpan = DrawVertexAlphaTexturedSpan555;
						g_vertexAlphaComplement = 255 - g_vertexAlpha;
					}
				}
				else if (count == 4)
				{
					if (band)
						DrawTexturedQuadReducedSampling(polygon->vertices, texture);
					else
						DrawTexturedQuad(polygon->vertices, texture);
					return;
				}
				else if (band)
					g_selectedSpan = DrawTexturedSpanReducedSampling;
				else
					g_selectedSpan = DrawTexturedSpan;
			}
		}
		else
		{
			if (! texture)
			{
				if (flags & Renderer::RENDER_ALPHA_CUSTOM)
					g_selectedSpan = DrawAdditiveGouraudSpan565;
				else if (flags & Renderer::RENDER_ALPHA_ALT)
					g_selectedSpan = DrawSubtractiveGouraudSpan565;
				else if (flags & Renderer::RENDER_ALPHA_DEFAULT)
				{
					g_vertexAlpha = polygon->vertices[0].diffuse >> 24;
					if (g_vertexAlpha == 255)
						g_selectedSpan = DrawGouraudSpan565;
					else
					{
						g_selectedSpan = DrawVertexAlphaGouraudSpan565;
						g_vertexAlphaComplement = 255 - g_vertexAlpha;
					}
				}
				else if (count == 4)
				{
					DrawGouraudQuad565(polygon->vertices);
					return;
				}
				else
					g_selectedSpan = DrawGouraudSpan565;
			}
			else
			{
				if (flags & Renderer::RENDER_ALPHA_CUSTOM)
					g_selectedSpan = DrawAdditiveTexturedSpan565;
				else if (flags & Renderer::RENDER_ALPHA_ALT)
					g_selectedSpan = DrawSubtractiveTexturedSpan565;
				else if (flags & Renderer::RENDER_ALPHA_DEFAULT)
				{
					g_vertexAlpha = polygon->vertices[0].diffuse >> 24;
					if (g_vertexAlpha == 255)
						g_selectedSpan = DrawAlphaTestTexturedSpan;
					else
					{
						g_selectedSpan = DrawVertexAlphaTexturedSpan565;
						g_vertexAlphaComplement = 255 - g_vertexAlpha;
					}
				}
				else if (count == 4)
				{
					if (band)
						DrawTexturedQuadReducedSampling(polygon->vertices, texture);
					else
						DrawTexturedQuad(polygon->vertices, texture);
					return;
				}
				else if (band)
					g_selectedSpan = DrawTexturedSpanReducedSampling;
				else
					g_selectedSpan = DrawTexturedSpan;
			}
		}
		if (count == 3)
			RasterizeTriangle(polygon->vertices, texture);
		else
			RasterizeQuad(polygon->vertices, texture);
	}

	// FUNCTION: TOY2 0x004C9D00 [MATCHED]
	void DrawFIFOPolygon(SoftwarePolygon* polygon, int32_t unusedCount, uint32_t unusedFlags, uint32_t* unusedTexture, int32_t unusedBand)
	{
		int32_t mode = g_pixelMode;
		uint32_t* texture = polygon->texture;
		uint32_t flags = polygon->flags;
		int32_t count = polygon->count;
		if (mode == 0)
		{
			if (! texture)
			{
				if (flags & Renderer::RENDER_ALPHA_CUSTOM)
					g_selectedSpan = DrawAdditiveGouraudSpan555;
				else if (flags & Renderer::RENDER_ALPHA_ALT)
					g_selectedSpan = DrawSubtractiveGouraudSpan555;
				else if (flags & Renderer::RENDER_ALPHA_DEFAULT)
				{
					g_vertexAlpha = polygon->vertices[0].diffuse >> 24;
					if (g_vertexAlpha == 255)
						g_selectedSpan = DrawGouraudSpan555;
					else
					{
						g_selectedSpan = DrawVertexAlphaGouraudSpan555;
						g_vertexAlphaComplement = 255 - g_vertexAlpha;
					}
				}
				else if (count == 4)
				{
					DrawGouraudQuad555(polygon->vertices);
					return;
				}
				else
					g_selectedSpan = DrawGouraudSpan555;
			}
			else
			{
				if (flags & Renderer::RENDER_ALPHA_CUSTOM)
					g_selectedSpan = DrawAdditiveTexturedSpan555;
				else if (flags & Renderer::RENDER_ALPHA_ALT)
					g_selectedSpan = DrawSubtractiveTexturedSpan555;
				else if (flags & Renderer::RENDER_ALPHA_DEFAULT)
				{
					g_vertexAlpha = polygon->vertices[0].diffuse >> 24;
					if (g_vertexAlpha == 255)
						g_selectedSpan = DrawAlphaTestTexturedSpan;
					else
					{
						g_selectedSpan = DrawVertexAlphaTexturedSpan555;
						g_vertexAlphaComplement = 255 - g_vertexAlpha;
					}
				}
				else if (count == 4)
				{
					DrawTexturedQuad(polygon->vertices, texture);
					return;
				}
				else
					g_selectedSpan = DrawTexturedSpan;
			}
		}
		else
		{
			if (! texture)
			{
				if (flags & Renderer::RENDER_ALPHA_CUSTOM)
					g_selectedSpan = DrawAdditiveGouraudSpan565;
				else if (flags & Renderer::RENDER_ALPHA_ALT)
					g_selectedSpan = DrawSubtractiveGouraudSpan565;
				else if (flags & Renderer::RENDER_ALPHA_DEFAULT)
				{
					g_vertexAlpha = polygon->vertices[0].diffuse >> 24;
					if (g_vertexAlpha == 255)
						g_selectedSpan = DrawGouraudSpan565;
					else
					{
						g_selectedSpan = DrawVertexAlphaGouraudSpan565;
						g_vertexAlphaComplement = 255 - g_vertexAlpha;
					}
				}
				else if (count == 4)
				{
					DrawGouraudQuad565(polygon->vertices);
					return;
				}
				else
					g_selectedSpan = DrawGouraudSpan565;
			}
			else
			{
				if (flags & Renderer::RENDER_ALPHA_CUSTOM)
					g_selectedSpan = DrawAdditiveTexturedSpan565;
				else if (flags & Renderer::RENDER_ALPHA_ALT)
					g_selectedSpan = DrawSubtractiveTexturedSpan565;
				else if (flags & Renderer::RENDER_ALPHA_DEFAULT)
				{
					g_vertexAlpha = polygon->vertices[0].diffuse >> 24;
					if (g_vertexAlpha == 255)
						g_selectedSpan = DrawAlphaTestTexturedSpan;
					else
					{
						g_selectedSpan = DrawVertexAlphaTexturedSpan565;
						g_vertexAlphaComplement = 255 - g_vertexAlpha;
					}
				}
				else if (count == 4)
				{
					DrawTexturedQuad(polygon->vertices, texture);
					return;
				}
				else
					g_selectedSpan = DrawTexturedSpan;
			}
		}
		if (count == 3)
			RasterizeTriangle(polygon->vertices, texture);
		else
			RasterizeQuad(polygon->vertices, texture);
	}
}

namespace SoftwareDevice
{
	struct VertexBufferHeader
	{
		int32_t stride;
		uint32_t vertexCount;
	};

	STATIC_ASSERT(sizeof(VertexBufferHeader) == 8);

	// Drawing Methods

	// FUNCTION: TOY2 0x004B9950 [MATCHED]
	HRESULT DrawIndexedPrimitiveVB(D3DPRIMITIVETYPE primitiveType, LPDIRECT3DVERTEXBUFFER vertexBuffer, WORD* indices, DWORD indexCount, DWORD flags)
	{
		using namespace SoftwareRenderer;
		LPVOID vertices;
		if (DrawingAPI::LockVertexBuffer(vertexBuffer, 0x801, &vertices, 0) == 0)
		{
			TextureSnapshot snapshot;
			GetCurrentTexture(&snapshot);
			Nu3D::Viewport::ViewportRect* clip = g_viewportRect;
			if (clip)
				SetClipBounds((int32_t)clip->left, (int32_t)clip->top, (int32_t)clip->right, (int32_t)clip->bottom);
			SubmitIndexedPrimitives(primitiveType, (SoftwareVertex*)vertices, indices, indexCount, flags);
			DrawingAPI::UnlockVertexBuffer(vertexBuffer);
		}
		return 0;
	}

	// FUNCTION: TOY2 0x004B99F0 [MATCHED]
	HRESULT DrawIndexedPrimitive(
		D3DPRIMITIVETYPE d3dptPrimitiveType,
		DWORD dwVertexTypeDesc,
		LPVOID lpvVertices,
		DWORD dwVertexCount,
		LPWORD lpwIndices,
		DWORD dwIndexCount,
		DWORD dwFlags)
	{
		using namespace SoftwareRenderer;
		TextureSnapshot snapshot;
		GetCurrentTexture(&snapshot);
		Nu3D::Viewport::ViewportRect* clip = g_viewportRect;
		if (clip)
			SetClipBounds((int32_t)clip->left, (int32_t)clip->top, (int32_t)clip->right, (int32_t)clip->bottom);
		SubmitIndexedPrimitives(d3dptPrimitiveType, (SoftwareVertex*)lpvVertices, lpwIndices, dwIndexCount, dwFlags);
		return 0;
	}

	// Vertex Methods

	// FUNCTION: TOY2 0x004B2B20 [MATCHED]
	HRESULT ReleaseVertexBuffer(LPDIRECT3DVERTEXBUFFER buffer)
	{
		free(buffer);
		return 0;
	}

	// FUNCTION: TOY2 0x004B2B30 [MATCHED]
	HRESULT CreateVertexBuffer(D3DVERTEXBUFFERDESC* desc, LPDIRECT3DVERTEXBUFFER* outBuffer, DWORD flags)
	{
		uint32_t vertexCount = desc->dwNumVertices;
		int32_t stride = SoftwareRenderer::GetStrideFromFVF(desc->dwFVF);

		if (stride)
		{
			VertexBufferHeader* buffer = (VertexBufferHeader*)malloc(stride * vertexCount + sizeof(VertexBufferHeader));

			if (buffer)
			{
				buffer->stride = stride;
				buffer->vertexCount = vertexCount;
				*outBuffer = (LPDIRECT3DVERTEXBUFFER)buffer;
				return 0;
			}

			return DDERR_OUTOFMEMORY;
		}

		return DDERR_INVALIDPARAMS;
	}

	// FUNCTION: TOY2 0x004B2BB0 [MATCHED]
	HRESULT LockVertexBuffer(LPDIRECT3DVERTEXBUFFER vertexBuffer, DWORD flags, LPVOID* outData, DWORD* outSize)
	{
		VertexBufferHeader* buffer = (VertexBufferHeader*)vertexBuffer;
		*outData = buffer + 1;

		if (outSize)
			*outSize = buffer->vertexCount * buffer->stride;

		return 0;
	}

	// FUNCTION: TOY2 0x004B2BD0
	HRESULT UnlockVertexBuffer(LPDIRECT3DVERTEXBUFFER buffer) { return 0; }

	// FUNCTION: TOY2 0x004B2BE0
	HRESULT OptimizeVertexBuffer(LPDIRECT3DVERTEXBUFFER buffer, LPDIRECT3DDEVICE3 device, DWORD flags) { return 0; }

	// FUNCTION: TOY2 0x004C19E0 [MATCHED]
	HRESULT ProcessVerticesOnBuffer(
		LPDIRECT3DVERTEXBUFFER destBuffer,
		DWORD dwVertexOp,
		DWORD dwDestIndex,
		DWORD dwCount,
		LPDIRECT3DVERTEXBUFFER srcBuffer,
		DWORD dwSrcIndex,
		DWORD dwFlags)
	{
		using namespace SoftwareRenderer;
		float halfWidth = g_surfaceWidth * 0.5;
		float halfHeight = g_surfaceHeight * 0.5;
		GetRenderDistance(&g_nearDistance, &g_farDistance);

		Nu3D::Vertex* source;
		SoftwareVertex* output;
		DWORD sizeBytes;
		DrawingAPI::LockVertexBuffer(srcBuffer, 0x11, (LPVOID*)&source, &sizeBytes);
		output = g_transformedVertices;
		source += dwSrcIndex;
		D3DMATRIX transform;
		Nu3D::Math::MultiplyMatrix3x4(&transform, DrawingDevice::g_curWorldTransform, g_viewTransform);
		for (DWORD index = 0; index < dwCount; ++index)
		{
			Vector3F transformed;
			Vector3F point = source->position;
			Nu3D::Math::TransformPointByMatrix(&transformed, &point, &transform);
			float screenY;
			if (transformed.z > 0.0)
			{
				output->x = ((transformed.x * halfWidth) / (transformed.z + 1.0f)) * g_zoomScaleX * 1.7 + g_surfaceWidth / 2;
				screenY = ((-(transformed.y * halfHeight)) / (transformed.z + 1.0f)) * g_zoomScaleY * 1.9 + g_surfaceHeight / 2;
			}
			else
			{
				output->x = transformed.x;
				screenY = transformed.y;
			}
			output->y = screenY;
			output->z = transformed.z;
			output->preProjectionXInt = (int32_t)transformed.x;
			output->preProjectionY = -transformed.y;
			output->diffuse = source->diffuse.value;
			output->u = source->coords.x;
			output->v = source->coords.y;
			++source;
			++output;
		}
		DrawingAPI::UnlockVertexBuffer(srcBuffer);

		DrawingAPI::LockVertexBuffer(destBuffer, 0x21, (LPVOID*)&output, &sizeBytes);
		output += dwDestIndex;
		memcpy(output, g_transformedVertices, dwCount * sizeof(SoftwareVertex));
		DrawingAPI::UnlockVertexBuffer(destBuffer);
		return 0;
	}
}
