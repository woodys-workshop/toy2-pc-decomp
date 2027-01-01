#include "CharacterLoader.h"
#include "Nullsub.h"
#include "FileUtils.h"
#include "Toy2/Toy2.h"

#include <string.h>
#include <stdlib.h>

namespace CharacterLoader
{
	struct CharacterBoundData
	{
		Vector3I16 boundingOffset;
		int16_t boundingSphereRadius;
	};

	// an entry of the table in a .all file
	struct CharacterAllEntry
	{
		int32_t dataSize;
		Vector3I position;
		int32_t type;
		int32_t unused1;
		int16_t unused2;
		int16_t normalsKind;
		int32_t unused3;
		int32_t unused4;
		int32_t unused5;
		int16_t collisionFlags;
		int16_t unused6;
		Vector3I16 bounds;
		int16_t boundsRadius;
		Vector3I16 boxEdgeA;
		int16_t seamGroups;
		Vector3I16 boxEdgeB;
		int16_t seamMode;
		int16_t copySlot;
		uint8_t flags;
		uint8_t unused7;
		int32_t dataOffset;
	};

	struct AllFile
	{
		int32_t tableOffset;
		int16_t data[1];
	};

	struct AllTable
	{
		int32_t count;
		CharacterAllEntry entries[1];
	};

	struct QuadColor
	{
		uint8_t r;
		uint8_t g;
		uint8_t b;
		uint8_t code;
	};

	struct QuadUV
	{
		uint8_t u;
		uint8_t v;
	};

	struct QuadVertex : Vector3I16
	{
		QuadUV uv;
	};

	// a quad of a skin bone, the last one is followed by a code of 0
	struct BoneQuad
	{
		QuadColor color0;
		QuadVertex verts[4];
		QuadColor color1;
		QuadColor color2;
		QuadColor color3;
	};

	// the normals that the vertices of a quad use
	struct QuadNormals
	{
		uint16_t index[4];
	};

	struct VertexGroup
	{
		uint16_t count;
		uint16_t id;
		Vector3I16PSX verts[1];
	};

	STATIC_ASSERT(sizeof(CharacterBoundData) == 0x8);
	STATIC_ASSERT(sizeof(CharacterAllEntry) == 0x4C);
	STATIC_ASSERT(sizeof(BoneQuad) == 0x30);
	STATIC_ASSERT(sizeof(QuadNormals) == 0x8);
	STATIC_ASSERT(sizeof(VertexGroup) == 0xC);

	// GLOBAL: TOY2 0x0053EEE0
	BoneTransform g_boneTransforms[300];

	// GLOBAL: TOY2 0x0054717C
	int16_t g_skinBoneCount;

	// GLOBAL: TOY2 0x00546D78
	int16_t g_firstNewSkinBone;

	// GLOBAL: TOY2 0x00547CD0
	int16_t g_vertexGroupCount;

	// GLOBAL: TOY2 0x0053E4C8
	uint8_t* g_charAllDataCache[128];

	// GLOBAL: TOY2 0x0053E8C8
	uint8_t* g_charFileDataCache[128];

	// the hit volume that a character gets when its .all file has none
	// GLOBAL: TOY2 0x004F6EA0
	CreatureHitVolume g_defaultHitVolume = { { 0, -250, 0 }, 1, { 512, 256, 512 }, 250 };

	// GLOBAL: TOY2 0x0053E6C8
	CreatureHitVolume* g_hitVolumes[128];

	// GLOBAL: TOY2 0x0053EAC8
	CharacterBoundData g_boundingData[128];

	// GLOBAL: TOY2 0x0054DD88
	CharacterBoundData g_buzzBoundData;

	// GLOBAL: TOY2 0x00547180
	CharacterBoundData g_loadedBoundData;

	// GLOBAL: TOY2 0x0053EECC
	int32_t g_singleBoneIndex;

	// GLOBAL: TOY2 0x00546D7C
	void* g_markerListHeads[256];

	// GLOBAL: TOY2 0x00547188
	void* g_creatureMarkers[128][4];

	// GLOBAL: TOY2 0x00547988
	VertexGroup* g_vertexGroups[140];

	// GLOBAL: TOY2 0x00547BB8
	int16_t g_skinBones[140];

	// GLOBAL: TOY2 0x00547CD4
	AnimFile* g_creatureAnimFiles[128];

	// GLOBAL: TOY2 0x0053E4C0
	int16_t g_clipHasLongHeader;

	// GLOBAL: TOY2 0x0053EED8
	int16_t g_clipHeaderSize;

	// GLOBAL: TOY2 0x0053EEC8
	int16_t* g_clipBoneOffsets;

	// GLOBAL: TOY2 0x0053E4C4
	uint8_t* g_clipScaleFlags;

	// GLOBAL: TOY2 0x00559DF0
	int32_t g_tooManyBones;
}

namespace CharacterLoader
{
	// FUNCTION: TOY2 0x0043ABC0 [MATCHED]
	AnimClip* InitAnimFile(AnimFile* file, bool findSkinBones)
	{
		AnimClip* firstClip = 0;
		int16_t i;

		// the offsets of the clips are made into pointers
		for (i = 0; i < file->clipCount; i++)
		{
			int32_t offset = (int32_t)file->clips[i];

			if (offset)
			{
				file->clips[i] = (AnimClip*)((uint8_t*)file + offset);

				if (! firstClip)
					firstClip = file->clips[i];
			}
		}

		if (firstClip && findSkinBones)
		{
			if (firstClip->headerSize < 0)
			{
				g_clipHeaderSize = -firstClip->headerSize;
				g_clipHasLongHeader = 1;
			}
			else
			{
				g_clipHasLongHeader = 0;
				g_clipHeaderSize = 12;
			}

			g_clipBoneOffsets = (int16_t*)((uint8_t*)firstClip + g_clipHeaderSize);
			g_clipScaleFlags = (uint8_t*)firstClip + g_clipHeaderSize + 2 * firstClip->boneOffsetCount;

			for (i = 0; i < firstClip->boneOffsetCount; i++)
			{
				if (g_clipBoneOffsets[i] == -2)
					g_skinBones[g_skinBoneCount++] = file->firstBone + i;
			}
		}

		return firstClip;
	}

	// FUNCTION: TOY2 0x0043D6B0 [MATCHED]
	int32_t ParseAll(int32_t boneIndex, uint8_t** levelData)
	{
		int16_t** buffer = (int16_t**)levelData;

		AllFile* file = (AllFile*)*buffer;
		AllTable* table = (AllTable*)(*buffer + file->tableOffset);

		*buffer = file->data;

		int32_t boneCount = 0;

		g_markerListHeads[31] = 0;
		g_markerListHeads[5] = 0;

		for (int32_t i = 0; i < table->count; i++)
		{
			if (table->entries[i].type < 256)
			{
				boneCount++;

				memcpy(&g_boneTransforms[boneIndex].translation, &table->entries[i].position, 16);

				g_boneTransforms[boneIndex].data = (uint8_t*)*buffer;
				// always 0 for a mesh, only the hit volumes have a radius
				g_boneTransforms[boneIndex].seamMode = table->entries[i].boundsRadius;

				// seamFlipped only holds the mode until InitSkinBones moves it to seamMode
				g_boneTransforms[boneIndex].seamFlipped = table->entries[i].seamMode;
				g_boneTransforms[boneIndex].seamGroups = table->entries[i].seamGroups;
				g_boneTransforms[boneIndex].type = table->entries[i].type;

				if (g_boneTransforms[boneIndex].type == 9)
				{
					memcpy(&g_loadedBoundData, &table->entries[i].bounds, sizeof(g_loadedBoundData));
					g_boneTransforms[boneIndex].type = 12;
				}

				if (table->entries[i].normalsKind)
				{
					if (table->entries[i].normalsKind == 1)
						g_boneTransforms[boneIndex].type += 4;
					else
						g_boneTransforms[boneIndex].type += 8;

					// the normals are behind the last primitive, 0x34 is a triangle and 0x3C a quad
					uint8_t* primitive = g_boneTransforms[boneIndex].data;

					while (primitive[3])
					{
						switch (primitive[3] & 0x7C)
						{
							case 0x34:
								primitive += 0x24;
								break;
							case 0x3C:
								primitive += 0x30;
								break;
						}
					}

					g_boneTransforms[boneIndex].normals = primitive + 4;
				}

				if ((table->entries[i].flags & 0x40) == 0x40)
					g_boneTransforms[boneIndex].type += 2;

				boneIndex++;
			}
			else
			{
				if (*(int32_t*)*buffer == 0x12345678)
				{
					*(int32_t*)*buffer = (int32_t)g_markerListHeads[table->entries[i].type - 256];

					g_markerListHeads[table->entries[i].type - 256] = *buffer + 2;
				}
				else
				{
					g_markerListHeads[table->entries[i].type - 256] = *buffer;
				}
			}

			*buffer += table->entries[i].dataSize;
		}

		return boneCount;
	}

	// FUNCTION: TOY2 0x0043D820 [MATCHED]
	int32_t LoadAll(const char* fileName, int32_t boneIndex, uint8_t** levelData)
	{
		int16_t** buffer = (int16_t**)levelData;

		char allFileName[100];

		strcpy(allFileName, fileName);
		strcat(allFileName, ".all");
		FileUtils::LoadFile(allFileName, *buffer);

		AllFile* file = (AllFile*)*buffer;
		AllTable* table = (AllTable*)(*buffer + file->tableOffset);

		*buffer = file->data;

		int32_t boneCount = 0;

		g_markerListHeads[31] = 0;
		g_markerListHeads[5] = 0;

		for (int32_t i = 0; i < table->count; i++)
		{
			if (table->entries[i].type < 256)
			{
				boneCount++;

				memcpy(&g_boneTransforms[boneIndex].translation, &table->entries[i].position, 16);

				g_boneTransforms[boneIndex].data = (uint8_t*)*buffer;

				// always 0 for a mesh, only the hit volumes have a radius
				g_boneTransforms[boneIndex].seamMode = table->entries[i].boundsRadius;

				// seamFlipped only holds the mode until InitSkinBones moves it to seamMode
				g_boneTransforms[boneIndex].seamFlipped = table->entries[i].seamMode;
				g_boneTransforms[boneIndex].seamGroups = table->entries[i].seamGroups;
				g_boneTransforms[boneIndex].type = (uint8_t)table->entries[i].type;

				if (g_boneTransforms[boneIndex].type == 9)
				{
					memcpy(&g_loadedBoundData, &table->entries[i].bounds, sizeof(g_loadedBoundData));
					g_boneTransforms[boneIndex].type = 12;
				}

				if ((table->entries[i].flags & 0x40) == 0x40)
					g_boneTransforms[boneIndex].type += 2;

				boneIndex++;
			}
			else
			{
				// types above 255 are markers, the slot in the data is added to the list of that type
				if (*(int32_t*)*buffer == 0x12345678)
				{
					*(int32_t*)*buffer = (int32_t)g_markerListHeads[table->entries[i].type - 256];

					g_markerListHeads[table->entries[i].type - 256] = *buffer + 2;
				}
				else
				{
					g_markerListHeads[table->entries[i].type - 256] = *buffer;
				}
			}

			*buffer += table->entries[i].dataSize;
		}

		return boneCount;
	}

	// FUNCTION: TOY2 0x0043C750 [MATCHED]
	void InitSkinBones(int32_t firstBone)
	{
		BoneTransform* bone;
		int16_t* normals = 0;
		QuadNormals* quadNormals;
		QuadNormals* foundNormals;

		BoneQuad temp;

		// memory must have been tight on the ps1 lol
		QuadNormals* tempNormals = (QuadNormals*)&temp;

		int32_t i;
		int32_t j;

		for (i = g_vertexGroupCount; i < 140; i++)
			g_vertexGroups[i] = 0;

		int16_t groupCount = g_vertexGroupCount;
		VertexGroup* group = (VertexGroup*)g_markerListHeads[31];

		while (group)
		{
			group->id = (group->id / 100 + firstBone - 1) * 100 + group->id % 100;

			int32_t groupIndex = g_vertexGroupCount + group->id % 100;

			if (groupIndex >= groupCount)
				groupCount = g_vertexGroupCount + group->id % 100 + 1;

			if (g_vertexGroups[groupIndex])
			{
				// the original spins here forever
				while (1)
					;
			}

			g_vertexGroups[groupIndex] = group;
			group = *((VertexGroup**)group - 1);
		}

		for (i = g_firstNewSkinBone; i < g_skinBoneCount; i++)
		{
			bone = &g_boneTransforms[g_skinBones[i]];

			if (bone->type != 9)
			{
				bone->type = 2;
			}
			else
			{
				bone->type = 10;
				quadNormals = (QuadNormals*)(bone->normals + *(int16_t*)bone->normals * 8 + 4);
				normals = (int16_t*)(bone->normals + 4);
			}

			bone->seamMode = bone->seamFlipped; // the loader left the mode of the entry here
			bone->seamGroups += (g_vertexGroupCount << 8) + g_vertexGroupCount;

			if (bone->seamMode < 2)
			{
				group = g_vertexGroups[bone->seamGroups >> 8];

				if (group)
				{
					BoneQuad* quad = (BoneQuad*)bone->data;
					bone->seamFlipped = 0;

					while (quad->color0.code)
					{
						int16_t match = 0;

						// turns the quad so that its first edge is the edge of the group
						for (j = 0; j < group->count; j++)
						{
							if (abs(quad->verts[0].x - group->verts[j].x) < 2 && abs(quad->verts[0].y - group->verts[j].y) < 2
								&& abs(quad->verts[0].z - group->verts[j].z) < 2 && abs(quad->verts[1].x - group->verts[j + 1].x) < 2
								&& abs(quad->verts[1].y - group->verts[j + 1].y) < 2 && abs(quad->verts[1].z - group->verts[j + 1].z) < 2)
							{
								j = group->count;
								match = j + 1;
							}
							else if (
								abs(quad->verts[1].x - group->verts[j].x) < 2 && abs(quad->verts[1].y - group->verts[j].y) < 2
								&& abs(quad->verts[1].z - group->verts[j].z) < 2 && abs(quad->verts[2].x - group->verts[j + 1].x) < 2
								&& abs(quad->verts[2].y - group->verts[j + 1].y) < 2 && abs(quad->verts[2].z - group->verts[j + 1].z) < 2)
							{
								j = group->count;
								match = j + 1;

								temp = *quad;

								quad->verts[0] = temp.verts[1];
								quad->verts[1] = temp.verts[2];
								quad->verts[2] = temp.verts[3];
								quad->verts[3] = temp.verts[0];

								quad->color0 = temp.color1;
								quad->verts[0].uv = temp.verts[1].uv;
								quad->color1 = temp.color2;
								quad->verts[1].uv = temp.verts[2].uv;
								quad->color3 = temp.color0;
								quad->verts[3].uv = temp.verts[0].uv;
								quad->color2 = temp.color3;
								quad->verts[2].uv = temp.verts[3].uv;

								quad->color0.code = temp.color0.code;
								quad->color3.code = temp.color3.code;

								if (bone->type == 10)
								{
									*tempNormals = *quadNormals;

									quadNormals->index[0] = tempNormals->index[1];
									quadNormals->index[1] = tempNormals->index[2];
									quadNormals->index[2] = tempNormals->index[3];
									quadNormals->index[3] = tempNormals->index[0];
								}
							}
							else if (
								abs(quad->verts[2].x - group->verts[j].x) < 2 && abs(quad->verts[2].y - group->verts[j].y) < 2
								&& abs(quad->verts[2].z - group->verts[j].z) < 2 && abs(quad->verts[3].x - group->verts[j + 1].x) < 2
								&& abs(quad->verts[3].y - group->verts[j + 1].y) < 2 && abs(quad->verts[3].z - group->verts[j + 1].z) < 2)
							{
								j = group->count;
								match = j + 1;

								temp = *quad;

								quad->verts[0] = temp.verts[2];
								quad->verts[1] = temp.verts[3];
								quad->verts[2] = temp.verts[0];
								quad->verts[3] = temp.verts[1];

								quad->color0 = temp.color2;
								quad->verts[0].uv = temp.verts[2].uv;
								quad->color1 = temp.color3;
								quad->verts[1].uv = temp.verts[3].uv;
								quad->color3 = temp.color1;
								quad->verts[3].uv = temp.verts[1].uv;
								quad->color2 = temp.color0;
								quad->verts[2].uv = temp.verts[0].uv;

								quad->color0.code = temp.color0.code;
								quad->color3.code = temp.color3.code;

								if (bone->type == 10)
								{
									*tempNormals = *quadNormals;

									quadNormals->index[0] = tempNormals->index[2];
									quadNormals->index[1] = tempNormals->index[3];
									quadNormals->index[2] = tempNormals->index[0];
									quadNormals->index[3] = tempNormals->index[1];
								}
							}
							else if (
								abs(quad->verts[3].x - group->verts[j].x) < 2 && abs(quad->verts[3].y - group->verts[j].y) < 2
								&& abs(quad->verts[3].z - group->verts[j].z) < 2 && abs(quad->verts[0].x - group->verts[j + 1].x) < 2
								&& abs(quad->verts[0].y - group->verts[j + 1].y) < 2 && abs(quad->verts[0].z - group->verts[j + 1].z) < 2)
							{
								j = group->count;
								match = j + 1;

								temp = *quad;

								quad->verts[0] = temp.verts[3];
								quad->verts[1] = temp.verts[0];
								quad->verts[2] = temp.verts[1];
								quad->verts[3] = temp.verts[2];

								quad->color0 = temp.color3;
								quad->verts[0].uv = temp.verts[3].uv;
								quad->color1 = temp.color0;
								quad->verts[1].uv = temp.verts[0].uv;
								quad->color3 = temp.color2;
								quad->verts[3].uv = temp.verts[2].uv;
								quad->color2 = temp.color1;
								quad->verts[2].uv = temp.verts[1].uv;

								quad->color0.code = temp.color0.code;
								quad->color3.code = temp.color3.code;

								if (bone->type == 10)
								{
									*tempNormals = *quadNormals;

									quadNormals->index[0] = tempNormals->index[3];
									quadNormals->index[1] = tempNormals->index[0];
									quadNormals->index[2] = tempNormals->index[1];
									quadNormals->index[3] = tempNormals->index[2];
								}
							}
						}

						// the edge can run the other way too
						if (match == 0)
						{
							for (j = 0; j < group->count; j++)
							{
								if (abs(quad->verts[0].x - group->verts[j + 1].x) < 2 && abs(quad->verts[0].y - group->verts[j + 1].y) < 2
									&& abs(quad->verts[0].z - group->verts[j + 1].z) < 2 && abs(quad->verts[1].x - group->verts[j].x) < 2
									&& abs(quad->verts[1].y - group->verts[j].y) < 2 && abs(quad->verts[1].z - group->verts[j].z) < 2)
								{
									j = group->count;
									match = -1 - j;
								}
								else if (
									abs(quad->verts[1].x - group->verts[j + 1].x) < 2 && abs(quad->verts[1].y - group->verts[j + 1].y) < 2
									&& abs(quad->verts[1].z - group->verts[j + 1].z) < 2 && abs(quad->verts[2].x - group->verts[j].x) < 2
									&& abs(quad->verts[2].y - group->verts[j].y) < 2 && abs(quad->verts[2].z - group->verts[j].z) < 2)
								{
									j = group->count;
									match = -1 - j;

									temp = *quad;

									quad->verts[0] = temp.verts[1];
									quad->verts[1] = temp.verts[2];
									quad->verts[2] = temp.verts[3];
									quad->verts[3] = temp.verts[0];

									quad->color0 = temp.color1;
									quad->verts[0].uv = temp.verts[1].uv;
									quad->color1 = temp.color2;
									quad->verts[1].uv = temp.verts[2].uv;
									quad->color3 = temp.color0;
									quad->verts[3].uv = temp.verts[0].uv;
									quad->color2 = temp.color3;
									quad->verts[2].uv = temp.verts[3].uv;

									quad->color0.code = temp.color0.code;
									quad->color3.code = temp.color3.code;

									if (bone->type == 10)
									{
										*tempNormals = *quadNormals;

										quadNormals->index[0] = tempNormals->index[1];
										quadNormals->index[1] = tempNormals->index[2];
										quadNormals->index[2] = tempNormals->index[3];
										quadNormals->index[3] = tempNormals->index[0];
									}
								}
								else if (
									abs(quad->verts[2].x - group->verts[j + 1].x) < 2 && abs(quad->verts[2].y - group->verts[j + 1].y) < 2
									&& abs(quad->verts[2].z - group->verts[j + 1].z) < 2 && abs(quad->verts[3].x - group->verts[j].x) < 2
									&& abs(quad->verts[3].y - group->verts[j].y) < 2 && abs(quad->verts[3].z - group->verts[j].z) < 2)
								{
									j = group->count;
									match = -1 - j;

									temp = *quad;

									quad->verts[0] = temp.verts[2];
									quad->verts[1] = temp.verts[3];
									quad->verts[2] = temp.verts[0];
									quad->verts[3] = temp.verts[1];

									quad->color0 = temp.color2;
									quad->verts[0].uv = temp.verts[2].uv;
									quad->color1 = temp.color3;
									quad->verts[1].uv = temp.verts[3].uv;
									quad->color3 = temp.color1;
									quad->verts[3].uv = temp.verts[1].uv;
									quad->color2 = temp.color0;
									quad->verts[2].uv = temp.verts[0].uv;

									quad->color0.code = temp.color0.code;
									quad->color3.code = temp.color3.code;

									if (bone->type == 10)
									{
										*tempNormals = *quadNormals;

										quadNormals->index[0] = tempNormals->index[2];
										quadNormals->index[1] = tempNormals->index[3];
										quadNormals->index[2] = tempNormals->index[0];
										quadNormals->index[3] = tempNormals->index[1];
									}
								}
								else if (
									abs(quad->verts[3].x - group->verts[j + 1].x) < 2 && abs(quad->verts[3].y - group->verts[j + 1].y) < 2
									&& abs(quad->verts[3].z - group->verts[j + 1].z) < 2 && abs(quad->verts[0].x - group->verts[j].x) < 2
									&& abs(quad->verts[0].y - group->verts[j].y) < 2 && abs(quad->verts[0].z - group->verts[j].z) < 2)
								{
									j = group->count;
									match = -1 - j;

									temp = *quad;

									quad->verts[0] = temp.verts[3];
									quad->verts[1] = temp.verts[0];
									quad->verts[2] = temp.verts[1];
									quad->verts[3] = temp.verts[2];

									quad->color0 = temp.color3;
									quad->verts[0].uv = temp.verts[3].uv;
									quad->color1 = temp.color0;
									quad->verts[1].uv = temp.verts[0].uv;
									quad->color3 = temp.color2;
									quad->verts[3].uv = temp.verts[2].uv;
									quad->color2 = temp.color1;
									quad->verts[2].uv = temp.verts[1].uv;

									quad->color0.code = temp.color0.code;
									quad->color3.code = temp.color3.code;

									if (bone->type == 10)
									{
										*tempNormals = *quadNormals;

										quadNormals->index[0] = tempNormals->index[3];
										quadNormals->index[1] = tempNormals->index[0];
										quadNormals->index[2] = tempNormals->index[1];
										quadNormals->index[3] = tempNormals->index[2];
									}
								}
							}
						}

						if (match < 0)
							bone->seamFlipped = 1;

						quad++;
						quadNormals++;
					}
				}
			}
			else
			{
				bone->seamFlipped = 0;
				bone->seamGroupBase = g_vertexGroupCount;
			}
		}

		for (i = g_firstNewSkinBone; i < g_skinBoneCount; i++)
		{
			bone = &g_boneTransforms[g_skinBones[i]];

			if (bone->type == 10)
				normals = (int16_t*)(bone->normals + 4);

			if (bone->seamMode < 2)
			{
				group = g_vertexGroups[bone->seamGroups >> 8];

				// puts the quads in the order of the vertices of the group
				if (! bone->seamFlipped)
				{
					for (j = 0; j < group->count; j++)
					{
						BoneQuad* quads = (BoneQuad*)bone->data;
						BoneQuad* quad = (BoneQuad*)bone->data;

						if (bone->type == 10)
							quadNormals = (QuadNormals*)normals + normals[-2] + j;

						BoneQuad* found = 0;
						quad += j;

						for (; quad->color0.code && ! found; quad++)
						{
							if (abs(quad->verts[0].x - group->verts[j].x) < 2 && abs(quad->verts[0].y - group->verts[j].y) < 2
								&& abs(quad->verts[0].z - group->verts[j].z) < 2)
							{
								found = quad;
								foundNormals = quadNormals;
							}

							quadNormals++;
						}

						if (! found)
						{
							while (1)
								;
						}

						quad = &quads[j];

						if (normals)
							quadNormals = (QuadNormals*)normals + normals[-2] + j;

						temp = *quad;
						*quad = *found;
						*found = temp;

						if (bone->type == 10)
						{
							*tempNormals = *quadNormals;
							*quadNormals = *foundNormals;
							*foundNormals = *tempNormals;
						}
					}
				}
				else
				{
					for (j = 0; j < group->count; j++)
					{
						BoneQuad* quads = (BoneQuad*)bone->data;
						BoneQuad* quad = (BoneQuad*)bone->data;

						if (bone->type == 10)
							quadNormals = (QuadNormals*)normals + normals[-2] + j;

						BoneQuad* found = 0;
						quad += j;

						for (; quad->color0.code && ! found; quad++)
						{
							if (abs(quad->verts[0].x - group->verts[j + 1].x) < 2 && abs(quad->verts[0].y - group->verts[j + 1].y) < 2
								&& abs(quad->verts[0].z - group->verts[j + 1].z) < 2)
							{
								found = quad;
								foundNormals = quadNormals;
							}

							quadNormals++;
						}

						if (! found)
						{
							for (;;)
								;
						}

						quad = &quads[j];

						if (normals)
							quadNormals = (QuadNormals*)normals + normals[-2] + j;

						temp = *quad;
						*quad = *found;
						*found = temp;

						if (bone->type == 10)
						{
							*tempNormals = *quadNormals;
							*quadNormals = *foundNormals;
							*foundNormals = *tempNormals;
						}
					}
				}
			}
		}

		g_firstNewSkinBone = g_skinBoneCount;
		g_vertexGroupCount = groupCount;
	}

	// FUNCTION: TOY2 0x0043ACA0 [MATCHED]
	void Load(const char* fileName, int32_t* boneCursor, uint8_t** levelData, int16_t creatureId, CreatureHitVolume** hitVolumes, CharacterBoundData* boundData)
	{
		char fullFilePath[256];

		if (! g_creatureAnimFiles[creatureId])
		{
			uint8_t* data;

			if (! g_charFileDataCache[creatureId])
			{
				strcpy(fullFilePath, fileName);
				strcat(fullFilePath, ".anm");

				data = *levelData;
				int32_t fileSize = FileUtils::LoadFile(fullFilePath, data);
				*levelData += 4 * ((fileSize + 3) / 4);
			}
			else
			{
				data = g_charFileDataCache[creatureId];
			}

			AnimFile* anim = (AnimFile*)data;

			g_creatureAnimFiles[creatureId] = anim;
			anim->loaded = 1;
			anim->firstBone = (int16_t)*boneCursor;

			InitAnimFile(anim, true);

			if (! g_charAllDataCache[creatureId])
			{
				strcpy(fullFilePath, fileName);
				*boneCursor += LoadAll(fullFilePath, *boneCursor, levelData);
			}
			else
			{
				data = g_charAllDataCache[creatureId];
				*boneCursor += ParseAll(*boneCursor, &data);
				*levelData = data;
			}

			// the last bone can hold the hit volumes instead of geometry, it is not kept as a bone
			if (g_boneTransforms[*boneCursor - 1].type == 12)
			{
				--*boneCursor;
				*hitVolumes = (CreatureHitVolume*)g_boneTransforms[*boneCursor].data;
				*boundData = g_loadedBoundData;
			}

			anim->endBone = (int16_t)*boneCursor;

			int32_t* marker = (int32_t*)g_markerListHeads[5];

			while (marker)
			{
				g_creatureMarkers[creatureId][marker[0] % 4] = &marker[1];
				marker = (int32_t*)marker[-1];
			}

			InitSkinBones(anim->firstBone);
		}
	}

	// FUNCTION: TOY2 0x0043AED0 [MATCHED]
	void LoadBuzzLight(
		const char* charName,
		int32_t* boneCursor,
		uint8_t** buffer,
		int16_t creatureId,
		CreatureHitVolume** hitVolumes,
		CharacterBoundData* boundData)
	{
		char fileName[256];

		if (! g_creatureAnimFiles[creatureId])
		{
			// the original never sets this, it uses whatever is on the stack
			uint8_t* data;
			AnimFile* anim = (AnimFile*)data;

			g_creatureAnimFiles[creatureId] = anim;
			anim->loaded = 1;
			anim->firstBone = (int16_t)*boneCursor;

			if (! g_charAllDataCache[creatureId])
			{
				strcpy(fileName, charName);
				*boneCursor += LoadAll(fileName, *boneCursor, buffer);
			}
			else
			{
				data = g_charAllDataCache[creatureId];
				*boneCursor += ParseAll(*boneCursor, &data);
			}

			if (g_boneTransforms[*boneCursor - 1].type == 12)
			{
				--*boneCursor;
				*hitVolumes = (CreatureHitVolume*)g_boneTransforms[*boneCursor].data;
				*boundData = g_loadedBoundData;
			}

			anim->endBone = (int16_t)*boneCursor;

			int32_t* marker = (int32_t*)g_markerListHeads[5];

			while (marker)
			{
				g_creatureMarkers[creatureId][marker[0] % 4] = &marker[1];
				marker = (int32_t*)marker[-1];
			}

			// the light of Buzz does not move on its own
			for (int32_t boneIdx = anim->firstBone; boneIdx < anim->endBone; boneIdx++)
			{
				g_boneTransforms[boneIdx].translation.x = 0;
				g_boneTransforms[boneIdx].translation.y = 0;
				g_boneTransforms[boneIdx].translation.z = 0;
			}
		}
	}

	// FUNCTION: TOY2 0x0043B0C0 [MATCHED]
	void LoadCharacterData(int32_t* boneCursor, uint8_t** levelData, uint8_t* creatureList)
	{
		for (int32_t listIndex = 0; creatureList[listIndex] != 255; listIndex++)
		{
			int32_t creatureId = creatureList[listIndex];

			switch (creatureList[listIndex])
			{
				case 0:
					Load("chars\\buzz", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 1:
					Load("chars\\woody", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 2:
					Load("chars\\buzzint", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 3:
					Load("chars\\zurg1", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 4:
					Load("chars\\zurg3", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 5:
					Load("chars\\tinman", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 6:
					Load("chars\\sheep", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 7:
					Load("chars\\bopeep", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 8:
					Load("chars\\rc", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 9:
					Load("chars\\mrpot", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 10:
					Load("chars\\hamm", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 11:
					Load("chars\\cotbit", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 12:
					Load("chars2\\lawn", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 13:
					Load("chars\\army", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 14:
					Load("chars2\\zgcar", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 15:
					Load("chars2\\zkite", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 16:
					Load("chars2\\slime", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 17:
					Load("chars2\\paint", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 18:
					Load("chars2\\ftyke", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 19:
					Load("chars2\\ltyke", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 20:
					Load("chars2\\zpod", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 21:
					Load("chars2\\shiny", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 22:
					Load("chars2\\drill", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 23:
					Load("chars2\\mouse", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 24:
					Load("chars3\\bplane", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 25:
					Load("chars3\\box", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 26:
					Load("chars3\\dino", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 27:
					Load("chars2\\zboat", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 28:
					Load("chars3\\chick", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 29:
					Load("chars3\\hoola", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 30:
					Load("chars3\\lock", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 31:
					Load("chars3\\gunsp", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 32:
					Load("chars3\\clown", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 33:
					Load("chars3\\rattle", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 34:
					Load("chars3\\mum", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 35:
					Load("chars3\\roost", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 36:
					Load("chars4\\mother", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 37:
					Load("chars4\\fsauce", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 38:
					Load("chars4\\martian", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 39:
					Load("chars4\\jessie", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 40:
					Load("chars6\\rabid", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 41:
					Load("chars3\\buzzard", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 42:
					Load("chars4\\bullseye", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 43:
					Load("chars4\\ducks", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 44:
					Load("chars4\\slinky", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 45:
					Load("chars4\\gunsl", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 46:
					Load("chars4\\fatbloke", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 47:
					Load("chars5\\bbuggy", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 48:
					Load("chars5\\bi", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 49:
					Load("chars4\\rocky", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 50:
					Load("chars4\\george", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 51:
					Load("chars4\\mildred", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 52:
					Load("chars4\\karen", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 53:
					Load("chars4\\pilot", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 54:
					Load("chars5\\zpod", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 55:
					Load("chars5\\bub", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 56:
					LoadBuzzLight("chars5\\buzl", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 57:
					Load("chars5\\zemp", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 58:
					Load("chars5\\smith", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 59:
					Load("chars5\\luggage", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 60:
					Load("chars6\\lugman", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 61:
					Load("chars6\\prosp", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				case 62:
					Load("chars6\\rex", boneCursor, levelData, creatureId, &g_hitVolumes[creatureId], &g_boundingData[creatureId]);
					break;

				default:
					break;
			}
		}

		g_buzzBoundData = g_boundingData[0];

		for (int32_t actorIndex = 0; actorIndex < 64; actorIndex++)
		{
			Toy2::CreatureActor* actor = &Toy2::g_levelActors[actorIndex];

			if (actor->creatureId > 0)
			{
				Toy2::g_levelActors[actorIndex].hitVolumes = g_hitVolumes[actor->creatureId];
				Toy2::g_levelActors[actorIndex].boundingOffset.x = g_boundingData[actor->creatureId].boundingOffset.x;
				Toy2::g_levelActors[actorIndex].boundingOffset.y = g_boundingData[actor->creatureId].boundingOffset.y;
				Toy2::g_levelActors[actorIndex].boundingOffset.z = g_boundingData[actor->creatureId].boundingOffset.z;
				Toy2::g_levelActors[actorIndex].boundingSphereRadius = g_boundingData[actor->creatureId].boundingSphereRadius;
			}
		}

		if (*boneCursor > 300)
			g_tooManyBones = 1;
	}

	// FUNCTION: TOY2 0x0043C700 [MATCHED]
	int32_t ResetSkinBones()
	{
		g_skinBoneCount = 0;
		g_firstNewSkinBone = 0;
		g_vertexGroupCount = 0;

		return 0;
	}

	// FUNCTION: TOY2 0x0043B9B0 [MATCHED]
	void Start(int32_t* boneCursor, uint8_t** buffer, uint8_t* creatureList)
	{
		// The first part of this method before LoadCharacterData is most likely
		// an inlined version of 0043B040. Since the method still exists in the binary
		// after being inlined, theres also a good chance it was extern in the header
		// and "inline" in the .cpp

		g_singleBoneIndex = -1;

		Nullsub4();
		ResetSkinBones();

		int32_t i;

		memset(g_boneTransforms, 0, sizeof(g_boneTransforms));

		for (i = 0; i < 128; i++)
			g_hitVolumes[i] = &g_defaultHitVolume;

		memset(g_creatureMarkers, 0, sizeof(g_creatureMarkers));

		for (i = 0; i < 128; i++)
		{
			g_creatureAnimFiles[i] = 0;

			g_boundingData[i].boundingOffset.z = 0;
			g_boundingData[i].boundingOffset.x = 0;
			g_boundingData[i].boundingSphereRadius = 500;
			g_boundingData[i].boundingOffset.y = 500;
		}

		LoadCharacterData(boneCursor, buffer, creatureList);
	}
}
