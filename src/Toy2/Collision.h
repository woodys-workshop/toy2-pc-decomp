#pragma once

#include "Common.h"
#include "Numerics.h"
#include <windows.h>

namespace Toy2
{
	namespace Collision
	{
		struct CollisionMeshInstance
		{
			Vector3I origin;
			int32_t platformIdx;
			int32_t collisionTree;
			Vector3I boundsMin;
			Vector3I boundsExt;
			int16_t typeFlags;
			int16_t flags;
			int32_t boundingSqRadius;
		};

		// every mesh has a collision tree, a list of nodes ended by a node with a negative flag, each is followed by its triangles
		struct CollisionTreeNode
		{
			int16_t flag;
			int16_t count;
			int16_t minX;
			int16_t extX;
			int16_t minZ;
			int16_t extZ;
		};

		struct CollisionTriangle
		{
			int16_t minX;
			int16_t extX;
			int8_t minYByte;
			int8_t extYByte;
			int8_t minZByte;
			int8_t extZByte;
			int16_t v0x;
			int16_t v0y;
			int16_t v0z;
			int16_t e1x;
			int16_t e1y;
			int16_t e1z;
			int16_t e2x;
			int16_t e2y;
			int16_t e2z;
			int16_t e3x;
			int16_t e3y;
			int16_t e3z;
			int16_t n1x;
			int16_t n1y;
			int16_t n1z;
			int16_t n2x;
			int16_t n2y;
			int16_t n2z;
		};

		struct CollisionGridCell
		{
			int16_t start;
			int16_t count;
			int32_t minX;
			int32_t minZ;
			int32_t extX;
			int32_t extZ;
		};

		// one of the 8 cached ground queries of GatherTrianglesAtXZ (g_collisionCache), the triangles near an x / z position
		struct CollisionCacheEntry
		{
			int32_t x;
			int32_t y;
			int32_t z;
			int32_t unkC;
			int32_t unk10;
			int32_t unk14;
			int16_t lifetime;
			int16_t unk1A;
			int32_t count;
			int16_t meshIdx[240];
			CollisionTriangle* triangles[240];
		};

		struct BuzzCollisionState
		{
			int32_t contactSurfaceIndex;
			int32_t contactSurfaceData;
			Vector3I16 surfaceNormal;
			int16_t wasGroundedLastFrame;
			Vector3I16 unkVec;
			int16_t unkWord12;
			Vector3I16 pushbackVel;
			Vector3I16 responseVel;
			int32_t stuckTimer;
			int16_t platformIdx;
			int16_t unkWord20;
			int16_t floorOffset;
			int16_t collisionQuality;
		};

		struct RaycastQuery
		{
			Vector3I origin;
			int32_t originW;
			Vector3I endpoint;
			int32_t endpointW;
			int32_t bestDist;
			int32_t hitT0;
			int32_t hitT1;
			int32_t hitFlags;
			void* hitFace;
			Vector3I16 hitNormal;
			int16_t pad;
			Vector3I direction;
			int32_t directionDot;
		};

		struct ResolvedVelocity
		{
			Vector3I16 vel;
			int16_t unused;
			Vector3I16 platformVel;
		};

		// 1024 bytes of shared scratch memory, the size of the scratchpad on the PS1.
		struct MathScratch
		{
			union
			{
				// the meshes near a position, for the ground and the collision queries
				int16_t meshList[442];

				// KiteTail::Simulate
				Transform ropeTargets[55];

				// Nu3D::Collision::ResolveGroundCeiling
				struct
				{
					Vector3I16 floorNormal;
					int16_t unused[3];
					Vector3I16 ceilingNormal;
				} surface;

				// Collision::SweepEdge
				struct
				{
					int32_t unused[4];
					Vector3I direction;
					int32_t directionDot;

					Vector3IPSX edgeDir;
					Vector3IPSX tangent;
					Vector3IPSX sideDir;
					Vector3IPSX cross;
					Vector3IPSX plane;
					Vector3IPSX point;
					Vector3IPSX normal;
				} sweep;

				// Portal::FloodVisibility, the corners of the quad on the screen and in the space of the view
				struct
				{
					PointI16 screen[4];
					Vector3IPSX view[4];
				} portal;

				// Weather::StepPrecipitation
				struct
				{
					uint8_t unused[256];
					uint32_t freeDrops[8];
				} weather;

				// Sector::UpdateLighting, the corners of the visible rectangle and the directions to them
				struct
				{
					uint8_t unused[512];
					Vector3IPSX minCorner;
					Vector3IPSX maxCorner;
					Vector3IPSX minDir;

					union
					{
						Vector3IPSX maxDir;
						AnglesWithRoll angles;
					};
				} sector;

				// Portal::UpdateActiveSector
				struct
				{
					uint8_t unused[528];
					Vector3I16 packedNormal;
					int16_t packedNormalPad;
					uint8_t unused2[40];
					Vector3I normal;
				} activeSector;

				uint8_t temp[884];
			};

			Vector3IPSX cameraPos;
			Vector3IPSX cameraPosScaled; // cameraPos / 32

			MatrixTransform view;
			MatrixTransform matrixA;
			MatrixTransform matrixB;

			uint8_t unused[12];
		};

		extern CollisionMeshInstance g_collisionMeshInstances[300];
		extern int16_t g_motionScriptFlags;
		extern int32_t g_pushStrength;
		extern MathScratch g_mathScratch;
		extern CollisionGridCell g_collisionGrid[256];
		extern uint16_t g_collisionMeshList[2048];
		extern BuzzCollisionState g_buzzCollisionStates[2];
		extern int32_t g_candidateTriangleCount;
		extern CollisionTriangle* g_candidateTris[240];
		extern int16_t g_candidateMeshIdx[241];
		extern int16_t g_ceilingContactMeshIdx;
		extern int16_t g_groundQueryResult;
		extern int16_t g_unk7284A0;
		extern int16_t g_unk7284A2;
		extern int32_t g_unk729120;
		extern int32_t g_floorPlatformIdx;
		extern int32_t g_worldMaxY;
		extern int32_t g_standingPlatformIdx;
		extern int32_t g_carryingPlatformIdx;
		extern int32_t g_nearbyPlatformCount;
		extern int16_t g_nearbyPlatformIdx[32];
		extern int32_t g_unk72D2A8;
		extern int32_t g_wallSegmentPointCount;
		extern int16_t g_unk7291D8;
		extern int16_t g_unk72D298;
		extern CollisionTriangle* g_unk7286A0[19];
		extern int16_t g_unk729134[30];
		extern int32_t g_wallSegmentPoints[96];
		extern int16_t g_groundContactMeshIdx;
		extern Vector3I16 g_floorSlope;
		extern Vector3I16 g_floorSlopePrev;
		extern uint8_t* g_collisionCache;
		extern int32_t g_terrainListHeads[8];

		void BuildCollisionWorld(int32_t level, uint8_t** buffer, int32_t terrainNum);
		int32_t ResolveSubstep(
			Toy2::Collision::ResolvedVelocity* resolvedVelocity,
			Transform* transform,
			Vector3I* a3,
			Toy2::Collision::BuzzCollisionState* collisionState,
			uint16_t* meshList,
			int32_t* triangleList,
			int32_t triangleCount,
			int32_t advancePlatforms);
		int32_t ResolvePlatformFooting(
			Toy2::Collision::ResolvedVelocity* resolvedVelocity,
			Transform* transform,
			Vector3I* velocity,
			Toy2::Collision::BuzzCollisionState* collisionState);
		void MarkPlatformAsMoving(int32_t platformIdx);
		BOOL IsSafeFooting(int32_t a1, uint8_t* a2);
		BOOL IsMeshMoving();
		int32_t GetGroundContactIdx();

		STATIC_ASSERT(sizeof(CollisionTreeNode) == 0xC);
		STATIC_ASSERT(sizeof(CollisionTriangle) == 0x2C);
		STATIC_ASSERT(sizeof(CollisionGridCell) == 0x14);
		STATIC_ASSERT(sizeof(CollisionMeshInstance) == 0x34);
		STATIC_ASSERT(sizeof(CollisionCacheEntry) == 0x5C0);
		STATIC_ASSERT(sizeof(BuzzCollisionState) == 0x30);
		STATIC_ASSERT(sizeof(RaycastQuery) == 0x4C);
		STATIC_ASSERT(sizeof(ResolvedVelocity) == 0xE);
		STATIC_ASSERT(sizeof(MathScratch) == 0x400);
	}
}