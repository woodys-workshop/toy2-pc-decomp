#include "Toy2/Animation.h"
#include "Toy2/Toy2.h"
#include "Toy2/Buzz.h"
#include "Toy2/Collision.h"
#include "Nu3D/Creature.h"
#include "Nu3D/Math.h"
#include "NGNLoader/NGNLoader.h"
#include "AudioManager/AudioManager.h"
#include "CharacterLoader.h"
#include <string.h>
#include <directx6/ddraw.h>
#include <directx6/d3d.h>

namespace Toy2
{
	namespace Animation
	{
		// GLOBAL: TOY2 0x00B223C0
		CreatureActor** g_animActorList;

		// GLOBAL: TOY2 0x00E4D98C
		int32_t g_isLastActor;

		// GLOBAL: TOY2 0x00E4D990
		int32_t g_applyCachedNodeOffset;

		// GLOBAL: TOY2 0x00E4D9A4
		int32_t g_cachedOffsetNode;

		// GLOBAL: TOY2 0x00508D00
		int32_t g_specialNodeValue = -1;

		// GLOBAL: TOY2 0x00B223E8
		D3DMATRIX g_localBoneMatrices[2048];

		// GLOBAL: TOY2 0x00B62400
		Nu3D::Creature* g_curAnimCreature;

		// GLOBAL: TOY2 0x00B223DC
		int32_t g_curActorAnimSlot;

		// GLOBAL: TOY2 0x00B1C3C0
		Vector3I g_nodeAngles[2048];

		// GLOBAL: TOY2 0x00B223E0
		int16_t* g_nodeKeyOffsets;

		// GLOBAL: TOY2 0x00B423E8
		uint8_t* g_nodeScaleFlags;

		// GLOBAL: TOY2 0x00B423EC
		uint8_t* g_keyFrames;

		// GLOBAL: TOY2 0x00546D70
		int16_t g_unk546D70;

		// GLOBAL: TOY2 0x0053E4B8
		int16_t g_unk53E4B8;

		// GLOBAL: TOY2 0x0053E4BA
		int16_t g_unk53E4BA;

		// GLOBAL: TOY2 0x0053E4BC
		int16_t g_unk53E4BC;

		// GLOBAL: TOY2 0x0053E4BE
		int16_t g_unk53E4BE;

		// FUNCTION: TOY2 0x004CD120 [MATCHED]
		void ResetNodeAngles()
		{
			g_animActorList = 0;
			memset(g_nodeAngles, 0, sizeof(g_nodeAngles));
		}

		// FUNCTION: TOY2 0x004CD140
		void TransformByCachedLocalNode(Vector3F* out, int32_t index)
		{
			if (g_curAnimCreature != 0)
				Nu3D::Math::TransformPointByMatrix(out, out, &g_localBoneMatrices[index + 32 * g_curActorAnimSlot]);
		}

		// FUNCTION: TOY2 0x004CD170 [MATCHED]
		void ParseHeader(int16_t* animData)
		{
			int32_t headerSize;

			if (*animData < 0)
				headerSize = -*animData;
			else
				headerSize = 12;

			g_nodeKeyOffsets = (int16_t*)((uint8_t*)animData + headerSize);
			g_nodeScaleFlags = (uint8_t*)animData + headerSize + 2 * (uint16_t)animData[5];
			g_keyFrames = g_nodeScaleFlags + (uint16_t)animData[6];
		}

		// FUNCTION: TOY2 0x004CD1B0
		int32_t SampleNodeTransform(int32_t curNode, uint16_t* animData, uint32_t time, D3DMATRIX* matrix)
		{
			int32_t frac = time & 0xFFFF;
			float fracScale = (float)frac * (1.0f / 65535.0f);
			int32_t frame = time >> 16;

			if ((uint32_t)frame > (uint32_t)(animData[2] - 2))
				frame = animData[2] - 2;

			int32_t nextFrame = frame + 1;

			if (frame >= animData[2] - 2)
				nextFrame = frame;

			int32_t stride = animData[4];
			int16_t* frameA = (int16_t*)(g_keyFrames + 2 * frame * stride);
			int32_t boneOffset = g_nodeKeyOffsets[curNode];

			if (boneOffset == -3 || boneOffset == -2 || boneOffset == -1)
				return 0;

			int16_t* keyA = frameA + boneOffset;
			int16_t* keyB = (int16_t*)g_keyFrames + (boneOffset + nextFrame * stride);

			Vector3F offset;
			Vector3F scale;
			D3DMATRIX rotA;
			D3DMATRIX rotB;
			int32_t pitchA, yawA, rollA;
			int32_t pitchB, yawB, rollB;
			int32_t packed;

			if (frac)
			{
				int32_t a = keyA[0] >> 2;
				offset.x = (float)(a + ((frac * ((keyB[0] >> 2) - a)) >> 16));

				a = keyA[1] >> 2;
				offset.y = (float)(a + ((frac * ((keyB[1] >> 2) - a)) >> 16));

				a = keyA[2] >> 2;
				offset.z = (float)(a + ((frac * ((keyB[2] >> 2) - a)) >> 16));

				packed = (uint16_t)keyA[3] + ((uint16_t)keyA[4] << 16);
				pitchA = ((packed >> 14) & 0xFFC0) | (16 * (keyA[0] & 3));
				yawA = ((packed >> 4) & 0xFFC0) | (16 * (keyA[1] & 3));
				rollA = 16 * ((4 * (packed & 0x3FF)) | (keyA[2] & 3));

				packed = (uint16_t)keyB[3] + ((uint16_t)keyB[4] << 16);
				pitchB = ((packed >> 14) & 0xFFC0) | (16 * (keyB[0] & 3));
				yawB = ((packed >> 4) & 0xFFC0) | (16 * (keyB[1] & 3));
				rollB = 16 * ((4 * (packed & 0x3FF)) | (keyB[2] & 3));

				Nu3D::Math::BuildIdentityMatrix(&rotA);
				Nu3D::Math::MatrixRotatePitch(&rotA, pitchA);
				Nu3D::Math::MatrixRotateYaw(&rotA, yawA);
				Nu3D::Math::MatrixRotateRoll(&rotA, rollA);

				Nu3D::Math::BuildIdentityMatrix(&rotB);
				Nu3D::Math::MatrixRotatePitch(&rotB, pitchB);
				Nu3D::Math::MatrixRotateYaw(&rotB, yawB);
				Nu3D::Math::MatrixRotateRoll(&rotB, rollB);

				rotA._11 = (rotB._11 - rotA._11) * fracScale + rotA._11;
				rotA._12 = (rotB._12 - rotA._12) * fracScale + rotA._12;
				rotA._13 = (rotB._13 - rotA._13) * fracScale + rotA._13;
				rotA._21 = (rotB._21 - rotA._21) * fracScale + rotA._21;
				rotA._22 = (rotB._22 - rotA._22) * fracScale + rotA._22;
				rotA._23 = (rotB._23 - rotA._23) * fracScale + rotA._23;
				rotA._31 = (rotB._31 - rotA._31) * fracScale + rotA._31;
				rotA._32 = (rotB._32 - rotA._32) * fracScale + rotA._32;
				rotA._33 = (rotB._33 - rotA._33) * fracScale + rotA._33;
			}
			else
			{
				offset.x = (float)(int16_t)(keyA[0] >> 2);
				offset.y = (float)(int16_t)(keyA[1] >> 2);
				offset.z = (float)(int16_t)(keyA[2] >> 2);

				// Zero-fraction rotations combine A's packed bits with B's low bits.
				packed = (uint16_t)keyA[3] + ((uint16_t)keyA[4] << 16);
				pitchB = ((packed >> 14) & 0xFFC0) | (16 * (keyB[0] & 3));
				yawB = ((packed >> 4) & 0xFFC0) | (16 * (keyB[1] & 3));
				rollB = 16 * ((4 * (packed & 0x3FF)) | (keyB[2] & 3));

				Nu3D::Math::BuildIdentityMatrix(&rotA);
				Nu3D::Math::MatrixRotatePitch(&rotA, pitchB);
				Nu3D::Math::MatrixRotateYaw(&rotA, yawB);
				Nu3D::Math::MatrixRotateRoll(&rotA, rollB);
			}

			// Scale-mask bytes sign-extend before the variable bit test.
			if (((1 << (curNode % 8)) & (int8_t)g_nodeScaleFlags[curNode / 8]) != 0)
			{
				if (frac)
				{
					int32_t a = keyA[5];
					scale.x = (float)(a + ((frac * (keyB[5] - a)) >> 16));

					a = keyA[6];
					scale.y = (float)(a + ((frac * (keyB[6] - a)) >> 16));

					a = keyA[7];
					int32_t z = a + ((frac * (keyB[7] - a)) >> 16);

					scale.x = scale.x * 0.000244140625f;
					scale.y = scale.y * 0.000244140625f;
					scale.z = (float)z * 0.000244140625f;
				}
				else
				{
					scale.x = (float)keyA[5] * 0.000244140625f;
					scale.y = (float)keyA[6] * 0.000244140625f;
					scale.z = (float)keyA[7] * 0.000244140625f;
				}
			}
			else
			{
				scale.x = 1.0f;
				scale.y = 1.0f;
				scale.z = 1.0f;
			}

			int32_t rootNode = (int16_t)animData[7];

			if (rootNode == curNode)
				g_cachedOffsetNode = rootNode;
			else
				rootNode = g_cachedOffsetNode;

			if (g_applyCachedNodeOffset)
			{
				if (rootNode)
				{
					Vector3F rootPos;
					rootPos.x = 0.0f;
					rootPos.y = -200.0f;
					rootPos.z = 0.0f;

					TransformByCachedLocalNode(&rootPos, rootNode);

					offset.x = rootPos.x + offset.x;
					offset.y = rootPos.y + offset.y + 200.0f;
					offset.z = rootPos.z + offset.z;
				}
			}

			Nu3D::Math::MatrixApplyScale(matrix, &scale);
			Nu3D::Math::MultiplyMatrix3x4(matrix, matrix, &rotA);
			Nu3D::Math::AddWorldSpaceTransform(matrix, &offset);

			return 1;
		}

		// FUNCTION: TOY2 0x004CD7B0
		void EvaluateClipToMatrices(int32_t index, Nu3D::Creature* creature, D3DMATRIX* targetMatrix, int16_t* animData, uint32_t time, int32_t initialize)
		{
			int32_t curNode = 0;
			D3DMATRIX localMatrix;

			if (animData)
			{
				if (initialize)
				{
					g_cachedOffsetNode = 0;
					g_applyCachedNodeOffset = 0;
				}
				else
				{
					g_applyCachedNodeOffset = g_isLastActor;
				}

				ParseHeader(animData);

				if (creature->nodeCount > 0)
				{
					do
					{
						Nu3D::Math::BuildIdentityMatrix(&localMatrix);

						if (curNode == g_specialNodeValue || SampleNodeTransform(curNode, (uint16_t*)animData, time, &localMatrix) || initialize)
						{
							int32_t matrixIdx = curNode + 32 * index;

							memcpy(&g_localBoneMatrices[matrixIdx], &localMatrix, sizeof(D3DMATRIX));
							Nu3D::Math::MultiplyMatrix3x4((D3DMATRIX*)Nu3D::g_nodeMatrices + matrixIdx, &localMatrix, targetMatrix);
						}

						++curNode;
					} while (curNode < creature->nodeCount);
				}
			}
		}

		// FUNCTION: TOY2 0x004CD880
		void AnimateActors(CreatureActor** actorList)
		{
			CreatureActor** list;
			CreatureActor** actorNext;
			CreatureActor* selectedActor;
			Nu3D::Creature* creature;
			Vector3F offset;
			Vector3I* nodeAngle;
			Nu3D::NodeMatricesInner* nodeMatrices;
			float secondaryYOffset;
			int32_t slot;
			D3DMATRIX matrix1;
			D3DMATRIX matrix2;

			list = actorList;
			g_animActorList = actorList;

			slot = 0;

			if (NGNLoader::g_ngnImage->creatureCount && *actorList)
			{
				actorNext = actorList;

				nodeAngle = &g_nodeAngles[0];
				nodeMatrices = Nu3D::g_nodeMatrices;

				while (1)
				{
					g_isLastActor = actorNext[1] == 0;
					selectedActor = *list;
					creature = NGNLoader::g_ngnImage->creatureData[(*list)->creatureId];

					if (creature)
					{
						g_curAnimCreature = NGNLoader::g_ngnImage->creatureData[(*list)->creatureId];
						g_curActorAnimSlot = slot;

						Nu3D::Math::BuildIdentityMatrix(&matrix1);
						Nu3D::Math::BuildIdentityMatrix(&matrix2);

						secondaryYOffset = 0.0f;
						offset.x = (float)selectedActor->scale.x * 0.000244140625f;
						offset.y = (float)selectedActor->scale.y * 0.000244140625f;
						offset.z = (float)selectedActor->scale.z * 0.000244140625f;

						int16_t scaleControl = selectedActor->scaleControl;

						if (scaleControl)
						{
							if ((uint16_t)scaleControl == 0x8000)
								Nu3D::Math::MatrixApplyScale(&matrix2, &offset);

							if ((uint16_t)scaleControl == 0x8000 || (scaleControl & 1) != 0)
							{
								if ((uint16_t)scaleControl != 0x8000)
									secondaryYOffset = (1.0f - offset.y) * scaleControl;

								Nu3D::Math::MatrixApplyScale(&matrix1, &offset);
							}
						}

						Nu3D::Math::MatrixRotatePitch(&matrix1, 16 * selectedActor->transform.angles.pitch);
						Nu3D::Math::MatrixRotateYaw(&matrix1, 16 * (selectedActor->transform.angles.yaw + 2048));
						Nu3D::Math::MatrixRotateRoll(&matrix1, 16 * selectedActor->rollAngle);

						Nu3D::Math::MatrixRotatePitch(&matrix2, 16 * selectedActor->transform.angles.pitch);
						Nu3D::Math::MatrixRotateYaw(&matrix2, 16 * (selectedActor->transform.angles.yaw + 2048));
						Nu3D::Math::MatrixRotateRoll(&matrix2, 16 * selectedActor->rollAngle);

						offset.x = (float)selectedActor->transform.pos.x * 0.03125f;
						offset.y = (float)selectedActor->transform.pos.y * 0.03125f;
						offset.z = (float)selectedActor->transform.pos.z * 0.03125f;
						Nu3D::Math::AddWorldSpaceTransform(&matrix2, &offset);
						offset.y = secondaryYOffset + offset.y;
						Nu3D::Math::AddWorldSpaceTransform(&matrix1, &offset);

						if (selectedActor->secondaryAnimIdx != -1)
							EvaluateClipToMatrices(
								slot, creature, &matrix1, (int16_t*)creature->animData[selectedActor->secondaryAnimIdx], selectedActor->secondaryAnimTime, 1);

						if (selectedActor->primaryAnimIdx != -1)
							EvaluateClipToMatrices(
								slot, creature, &matrix2, (int16_t*)creature->animData[selectedActor->primaryAnimIdx], selectedActor->primaryAnimTime, 0);

						int32_t nodeIdx = 0;

						if (creature->nodeCount > 0)
						{
							D3DMATRIX* curMatrix = nodeMatrices->matrices;
							Vector3I* curAngle = nodeAngle;

							do
							{
								if (curAngle->z)
								{
									Nu3D::Math::MatrixRotateRoll(curMatrix, 16 * curAngle->z);
									curAngle->z = 0;
								}

								if (curAngle->y)
								{
									Nu3D::Math::MatrixRotateYaw(curMatrix, 16 * curAngle->y);
									curAngle->y = 0;
								}

								if (curAngle->x)
								{
									Nu3D::Math::MatrixRotatePitch(curMatrix, 16 * curAngle->x);
									curAngle->x = 0;
								}

								++nodeIdx;
								++curMatrix;
								++curAngle;
							} while (nodeIdx < creature->nodeCount);
						}
					}

					++actorNext;

					g_curAnimCreature = 0;
					++slot;

					++nodeMatrices;
					nodeAngle += 32;

					list = actorNext;

					if (*actorNext == 0)
						return;
				}
			}
		}

		// FUNCTION: TOY2 0x0043C0E0
		void TransformByBone(Vector3I* point, Toy2::CreatureActor* actor, int32_t boneIndex)
		{
			int32_t x = point->x;
			int32_t y = point->y;
			int32_t z = point->z;
			CharacterLoader::BoneTransform* bone =
				&CharacterLoader::g_boneTransforms[boneIndex + CharacterLoader::g_creatureAnimFiles[actor->creatureId]->firstBone];

			int32_t newX = (bone->rotation[0][0] * x + bone->rotation[0][1] * y + bone->rotation[0][2] * z) / 4096;
			int32_t newY = (bone->rotation[1][0] * x + bone->rotation[1][1] * y + bone->rotation[1][2] * z) / 4096;
			int32_t newZ = (bone->rotation[2][0] * x + bone->rotation[2][1] * y + bone->rotation[2][2] * z) / 4096;

			point->x = bone->translation.x + newX;
			point->y = bone->translation.y + newY;
			point->z = bone->translation.z + newZ;
		}

		// FUNCTION: TOY2 0x0043BA80
		void EvaluateClip(CharacterLoader::AnimClip* clipHeader, int32_t time, int32_t baseBone, uint8_t track)
		{
			int16_t headerSize;

			if (clipHeader->headerSize < 0)
			{
				headerSize = -clipHeader->headerSize;
				CharacterLoader::g_clipHeaderSize = headerSize;
				CharacterLoader::g_clipHasLongHeader = 1;
			}
			else
			{
				headerSize = 12;
				CharacterLoader::g_clipHasLongHeader = 0;
				CharacterLoader::g_clipHeaderSize = headerSize;
			}

			CharacterLoader::g_clipBoneOffsets = (int16_t*)((uint8_t*)clipHeader + headerSize);
			CharacterLoader::g_clipScaleFlags = (uint8_t*)clipHeader + headerSize + 2 * clipHeader->boneOffsetCount;

			int32_t frame = (int16_t)(time >> 16);

			if (frame <= (clipHeader->frameCount & 0x7FFF))
			{
				uint8_t* frameBase = (uint8_t*)clipHeader + headerSize + 2 * clipHeader->boneOffsetCount + clipHeader->scaleFlagsSize;
				uint8_t* frameA = frameBase + 2 * frame * clipHeader->frameStride;
				int32_t curBone;
				int32_t boneEnd;

				if (CharacterLoader::g_singleBoneIndex >= 0)
				{
					curBone = CharacterLoader::g_singleBoneIndex;
					boneEnd = curBone + 1;
					baseBone += curBone;
				}
				else
				{
					curBone = 0;
					boneEnd = clipHeader->boneCount;
				}

				for (; curBone < boneEnd; ++curBone)
				{
					int32_t boneValue = CharacterLoader::g_clipBoneOffsets[curBone];

					if (boneValue == -3)
					{
						++baseBone;
					}
					else if (boneValue != -2 && boneValue != -1)
					{
						CharacterLoader::BoneTransform* boneTransform = &CharacterLoader::g_boneTransforms[(int16_t)baseBone];

						boneTransform->track = track;

						boneValue = CharacterLoader::g_clipBoneOffsets[curBone];
						int16_t* keyA = (int16_t*)(frameA + 2 * boneValue);
						int16_t* keyB;

						if (frame >= (clipHeader->frameCount & 0x7FFF) - 1)
							keyB = (int16_t*)(frameBase + 2 * boneValue);
						else
							keyB = keyA + clipHeader->frameStride;

						if ((int16_t)time)
						{
							int32_t frac = time & 0xFFFF;
							int32_t a = keyA[0] >> 2;
							boneTransform->translation.x = a + ((frac * ((keyB[0] >> 2) - a)) >> 16);

							a = keyA[1] >> 2;
							boneTransform->translation.y = a + ((frac * ((keyB[1] >> 2) - a)) >> 16);

							a = keyA[2] >> 2;
							boneTransform->translation.z = a + ((frac * ((keyB[2] >> 2) - a)) >> 16);

							Vector3I16PSX* anglesA = (Vector3I16PSX*)&Collision::g_mathScratch.matrixA;
							Vector3I16PSX* anglesB = (Vector3I16PSX*)&Collision::g_mathScratch.matrixB;
							Matrix3I16* matA = &Collision::g_mathScratch.matrixA;
							Matrix3I16* matB = &Collision::g_mathScratch.matrixB;

							int32_t packed = (uint16_t)keyA[3] + ((uint16_t)keyA[4] << 16);
							anglesA->x = (keyA[0] & 3) | ((packed >> 18) & 0xFFC);
							anglesA->y = (keyA[1] & 3) | ((packed >> 8) & 0xFFC);
							anglesA->z = (keyA[2] & 3) | (4 * (packed & 0x3FF));
							Nu3D::Math::EulerToRotationMatrix(anglesA, matA);

							packed = (uint16_t)keyB[3] + ((uint16_t)keyB[4] << 16);
							anglesB->x = (keyB[0] & 3) | ((packed >> 18) & 0xFFC);
							anglesB->y = (keyB[1] & 3) | ((packed >> 8) & 0xFFC);
							anglesB->z = (keyB[2] & 3) | (4 * (packed & 0x3FF));
							Nu3D::Math::EulerToRotationMatrix(anglesB, matB);

							boneTransform->rotation[0][0] = matA->m[0][0] + ((frac * (matB->m[0][0] - matA->m[0][0])) >> 16);
							boneTransform->rotation[0][1] = matA->m[0][1] + ((frac * (matB->m[0][1] - matA->m[0][1])) >> 16);
							boneTransform->rotation[0][2] = matA->m[0][2] + ((frac * (matB->m[0][2] - matA->m[0][2])) >> 16);

							boneTransform->rotation[1][0] = matA->m[1][0] + ((frac * (matB->m[1][0] - matA->m[1][0])) >> 16);
							boneTransform->rotation[1][1] = matA->m[1][1] + ((frac * (matB->m[1][1] - matA->m[1][1])) >> 16);
							boneTransform->rotation[1][2] = matA->m[1][2] + ((frac * (matB->m[1][2] - matA->m[1][2])) >> 16);

							boneTransform->rotation[2][0] = matA->m[2][0] + ((frac * (matB->m[2][0] - matA->m[2][0])) >> 16);
							boneTransform->rotation[2][1] = matA->m[2][1] + ((frac * (matB->m[2][1] - matA->m[2][1])) >> 16);
							boneTransform->rotation[2][2] = matA->m[2][2] + ((frac * (matB->m[2][2] - matA->m[2][2])) >> 16);
						}
						else
						{
							boneTransform->translation.x = keyA[0] >> 2;
							boneTransform->translation.y = keyA[1] >> 2;
							boneTransform->translation.z = keyA[2] >> 2;

							int32_t packed = (uint16_t)keyA[3] + ((uint16_t)keyA[4] << 16);

							boneTransform->angles.x = (keyA[0] & 3) | ((packed >> 18) & 0xFFC);
							boneTransform->angles.y = (keyA[1] & 3) | ((packed >> 8) & 0xFFC);
							boneTransform->angles.z = (keyA[2] & 3) | (4 * (packed & 0x3FF));

							Nu3D::Math::EulerToRotationMatrix(&boneTransform->angles, (Matrix3I16*)boneTransform->rotation);
						}

						if (CharacterLoader::g_clipHasLongHeader && clipHeader->anchorBone == (int16_t)baseBone)
						{
							Vector3IPSX point;

							point.x = 0;
							point.z = 0;
							point.y = -200;

							TransformByBone(&point, (CreatureActor*)&g_buzzActor, (int16_t)baseBone);

							g_unk53E4BC = (int16_t)point.z;
							g_unk53E4B8 = (int16_t)point.x;
							g_unk53E4BA = (int16_t)point.y + 200;
							g_unk53E4BE = 1;
						}

						if (g_unk546D70 && g_unk53E4BE)
						{
							boneTransform->translation.x += g_unk53E4B8;
							boneTransform->translation.y = g_unk53E4BA + boneTransform->translation.y;
							boneTransform->translation.z = g_unk53E4BC + boneTransform->translation.z;
						}

						if (((1 << (curBone % 8)) & CharacterLoader::g_clipScaleFlags[curBone / 8]) != 0)
						{
							if ((int16_t)time)
							{
								int32_t frac = time & 0xFFFF;
								boneTransform->scale.x = keyA[5] + ((frac * (keyB[5] - keyA[5])) >> 16);
								boneTransform->scale.y = keyA[6] + ((frac * (keyB[6] - keyA[6])) >> 16);

								int16_t scaleZ = keyA[7];

								boneTransform->hasScale = 1;

								boneTransform->scale.z = scaleZ + ((frac * (keyB[7] - scaleZ)) >> 16);
							}
							else
							{
								boneTransform->scale.x = keyA[5];
								boneTransform->scale.y = keyA[6];
								boneTransform->scale.z = keyA[7];

								boneTransform->hasScale = 1;
							}
						}
						else
						{
							boneTransform->hasScale = 0;
						}

						++baseBone;
					}
				}

				if (g_unk546D70)
				{
					if (g_unk53E4BE)
						g_unk53E4BE = 0;
				}

				CharacterLoader::g_singleBoneIndex = -1;
			}
		}

		// FUNCTION: TOY2 0x00401000
		uint32_t StepEventTrack(uint8_t* animStream)
		{
			int32_t trackPos = g_buzzActor.animTrackPos;
			uint8_t* cur = &animStream[g_buzzActor.animTrackPos >> 16];

			if (cur[1] == 0xFF && cur[2] == 1)
			{
				trackPos = g_buzzActor.animTrackPos & 0xFFFF0000;
				g_buzzActor.animTrackPos &= 0xFFFF0000;
			}

			cur = &animStream[trackPos >> 16];
			uint32_t result = *cur;

			if (result >= 0x80)
			{
				while (1)
				{
					switch (result)
					{
						case 0x81:
							if (g_buzzActor.supportGraceTimer)
								Buzz::g_contactEffectFlags |= 1;
							break;

						case 0x82:
							if (g_buzzActor.supportGraceTimer)
								Buzz::g_contactEffectFlags |= 2;
							break;

						case 0x83:
							AudioManager::PlaySoundEffect(48, &g_buzzActor.transform.pos);
							break;

						case 0x84:
							AudioManager::PlaySoundEffect(16, &g_buzzActor.transform.pos);
							break;

						case 0x85:
							AudioManager::PlaySoundEffect(23, &g_buzzActor.transform.pos);
							break;

						case 0x86:
							AudioManager::PlaySoundEffect(67, &g_buzzActor.transform.pos);
							break;

						case 0xFE:
							result = (uint32_t)-1;
							g_buzzActor.animState = 0;
							g_buzzActor.prevAnimState = -1;
							Buzz::g_idleAnimState = 0;
							return result;

						case 0xFF:
							g_buzzActor.animTrackPos = -65536 - (cur[1] << 16) + trackPos;
							break;

						default:
							break;
					}

					g_buzzActor.animTrackPos += 0x10000;
					trackPos = g_buzzActor.animTrackPos;
					result = animStream[g_buzzActor.animTrackPos >> 16];
					cur = &animStream[g_buzzActor.animTrackPos >> 16];

					if (result < 0x80)
						return result;
				}
			}

			return result;
		}
	}
}
