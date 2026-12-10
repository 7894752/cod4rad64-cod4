#line 1 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
#include <string.h>
#include <math.h>
#include <float.h>
#include "../../common/q_shared.h"
#include "../../common/con_channels.h"
#include "../universal/assertive.h"
#include "../universal/com_math.h"
#include "../universal/com_vector.h"
#include "../universal/com_memory.h"
#include "dobj.h"
#include "xmodel.h"
#include "../gfx_d3d/r_xsurface.h"
#include "../script/scr_memorytree.h"
#include "../script/scr_stringlist.h"

/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/

enum
{
	NO_BONEINDEX = 255
};
static unsigned int g_empty = 0u;

extern int DObjSetRotTransIndex(const DObj_s *obj, const int partBits[4], int boneIndex);
extern void DObjSetLocalTagInternal(const DObj_s *obj, const float trans[3], const float angles[3], int boneIndex);
extern void XModelTraceLineAnimatedPartBits(const DObj_s *obj, unsigned int modelIndex, int baseBoneIndex, int contentmask, int partBits[4]);
extern void DObjCompleteHierarchyBits(const DObj_s *obj, int partBits[4]);


struct trace_t
{
	float fraction;
	float normal[3];
	int surfaceFlags;
	int contents;
	const char *material;
	int hitType;
	unsigned short hitId;
	unsigned short modelIndex;
	unsigned short partName;
	unsigned short partGroup;
	bool allsolid;
	bool startsolid;
	bool walkable;
};

struct DObjTrace_s
{
	float fraction;
	int surfaceflags;
	float normal[3];
	unsigned short modelIndex;
	unsigned short partName;
	unsigned short partGroup;
};

extern float Vec2NormalizeTo(const float v[2], float out[2]);
extern DObjAnimMat *DObjGetRotTransArray(const DObj_s *obj);
extern int XModelTraceLineAnimated(const DObj_s *obj, unsigned int modelIndex, int baseBoneIndex, trace_t *results, const DObjAnimMat *boneMtxList, float localStart[3], float localEnd[3], int contentmask);

#line 34 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"


/*
=============
DObjInit
=============
*/
/* Dead-code reconstruction (not original source): DObjInit. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 34
void DObjInit()
{
	unsigned int duplicatePartBits[5];

	memset(duplicatePartBits, 0, sizeof(duplicatePartBits));
	g_empty = SL_GetStringOfSize(
	    (const char *)duplicatePartBits,
	    0,
	    4 * sizeof(unsigned int) + 1,
	    MT_TYPE_MODEL_DUPLICATE_PARTS);
}

/*
=============
DObjSetTree
=============
*/
void DObjShutdown()
{
	if (g_empty)
	{
		SL_RemoveRefToStringOfSize(g_empty, DOBJ_MAX_PART_BITS * sizeof(int) + 1);
		g_empty = 0;
	}
}

bool DObjIgnoreCollision(const DObj_s *obj, int modelIndex)
{
	return (obj->ignoreCollision & (1 << modelIndex)) != 0;
}

void DObjDumpInfo(const DObj_s *obj)
{
	if (!obj)
	{
		Com_Printf(CON_CHANNEL_ANIM, "No Dobj\n");
		return;
	}
	int i;
	int j;
	int numBones;
	int numModels;
	int boneIndex;
	const unsigned char *pos;
	const XModel *model;
	XModel **models;

	Com_Printf(CON_CHANNEL_ANIM, "\nModels:\n");
	numModels = obj->numModels;
	boneIndex = 0;
	models = obj->models;
	for (j = 0; j < numModels; ++j)
	{
		model = models[j];
		Com_Printf(CON_CHANNEL_ANIM, "%d: '%s'\n", boneIndex, model->name);
		boneIndex += XModelNumBones(model);
	}
	Com_Printf(CON_CHANNEL_ANIM, "\nBones:\n");
	numBones = obj->numBones;
	for (i = 0; i < numBones; ++i)
		Com_Printf(CON_CHANNEL_ANIM, "Bone %d: '%s'\n", i, DObjGetBoneName(obj, i));
	if (obj->duplicateParts)
	{
		Com_Printf(CON_CHANNEL_ANIM, "\nPart duplicates:\n");
		pos = (const unsigned char *)SL_ConvertToString(obj->duplicateParts) + 16;
		while (*pos)
		{
			Com_Printf(CON_CHANNEL_ANIM, "%d ('%s') -> %d ('%s')\n", pos[0] - 1,
			           DObjGetBoneName(obj, pos[0] - 1), pos[1] - 1, DObjGetBoneName(obj, pos[1] - 1));
			pos += 2;
		}
	}
	else
		Com_Printf(CON_CHANNEL_ANIM, "\nNo part duplicates.\n");
	Com_Printf(CON_CHANNEL_ANIM, "\n");
}

static void DObjDumpCreationInfo(
	DObjModel_s *dobjModels,
	unsigned int numModels)
{
	int i;
	unsigned int j;
	int numBones;
	XModel *model;
	unsigned int boneIndex;

	boneIndex = 0;
	for (j = 0; j < numModels; ++j)
	{
		model = dobjModels[j].model;
		Com_Printf(CON_CHANNEL_ANIM, "Model '%s':\n", XModelGetName(model));
		numBones = XModelNumBones(model);
		for (i = 0; i < numBones; ++i)
		{
			Com_Printf(CON_CHANNEL_ANIM, "Bone %d: '%s'\n", boneIndex, SL_ConvertToString(model->boneNames[i]));
			++boneIndex;
		}
	}
}

/*
=============
DObjCreateDuplicateParts
=============
*/
static void DObjCreateDuplicateParts(DObj_s *obj, DObjModel_s *dobjModels, unsigned int numModels)
{
	XModel *models[DOBJ_MAX_SUBMODELS];
	int matOffset[DOBJ_MAX_SUBMODELS];
	byte modelParents[DOBJ_MAX_SUBMODELS];
	int duplicatePartBits[4 * sizeof(int) + 128 * 2 + 1];

	byte *duplicateParts = (byte *)(duplicatePartBits + 4);
	memset(duplicatePartBits, 0, 4 * sizeof(int));
	int len = 0;
	int boneCount = 0;
	DObjModel_s *dobjModel = dobjModels;
	for (unsigned int currNumModels = 0; currNumModels < numModels; ++currNumModels, ++dobjModel)
	{
		int boneIndex = boneCount;
		XModel *model = dobjModel->model;
#line 193 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
		iassert(model);
		boneCount += XModelNumBones(model);
		if (boneCount > DOBJ_MAX_PARTS)
		{
#line 198 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
			iassert(currNumModels);
			DObjDumpCreationInfo(dobjModels, numModels);
			Com_Error(ERR_DROP, "dobj for xmodel '%s' has more than %d bones (see console for details)", models[0]->name, DOBJ_MAX_PARTS);
		}
		models[currNumModels] = model;
		modelParents[currNumModels] = NO_BONEINDEX;
		matOffset[currNumModels] = boneIndex;
		if (dobjModel->ignoreCollision)
			obj->ignoreCollision |= 1u << currNumModels;
		if (!currNumModels)
			continue;

		unsigned int name = dobjModel->boneName;
		int modelIndex;
		if (name && SL_ConvertToString(name)[0])
		{
			for (modelIndex = currNumModels - 1; modelIndex >= 0; --modelIndex)
			{
				if (XModelGetBoneIndex(models[modelIndex], name, matOffset[modelIndex], &modelParents[currNumModels]))
					goto nextModel;
			}
			iassert(currNumModels);
			Com_PrintWarning(CON_CHANNEL_ANIM, "WARNING: Part '%s' not found in model '%s' or any of its descendants\n",
			                 SL_ConvertToString(name), models[0]->name);
#line 224 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
			iassert(modelParents[currNumModels] == NO_BONEINDEX);
			continue;
		}

		{
			int numBones = model->numBones;
			unsigned short *boneNames = model->boneNames;
			bool bRootMeld = false;
			for (int localBoneIndex = 0; localBoneIndex < numBones; ++localBoneIndex)
			{
				name = boneNames[localBoneIndex];
				byte parentIndex;
				for (modelIndex = currNumModels - 1; modelIndex >= 0; --modelIndex)
				{
					if (XModelGetBoneIndex(models[modelIndex], name, matOffset[modelIndex], &parentIndex))
					{
#line 247 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
						assertWithInt(parentIndex != 255, parentIndex);
#line 248 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
						assertWithInt(parentIndex != 254, parentIndex);
#line 249 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
						iassert(parentIndex != boneIndex + localBoneIndex);
						if (!localBoneIndex)
							bRootMeld = true;
#line 255 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
						iassert(boneIndex + localBoneIndex + 1 < 256);
#line 256 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
						iassert(parentIndex + 1 < 256);
#line 257 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
						iassert(parentIndex < boneIndex + localBoneIndex);
						int index = boneIndex + localBoneIndex;
						duplicateParts[len] = (byte)(index + 1);
						duplicatePartBits[index >> 5] |= 0x80000000u >> (index & 31);
#line 262 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
						iassert(duplicateParts[len]);
						++len;
						duplicateParts[len] = (byte)(parentIndex + 1);
#line 265 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
						iassert(duplicateParts[len]);
						++len;
						break;
					}
				}
			}
			if (!bRootMeld)
			{
				iassert(currNumModels);
				Com_PrintWarning(CON_CHANNEL_ANIM, "WARNING: Attempting to meld model, but root part '%s' of model '%s' not found in model '%s' or any of its descendants\n",
				                 SL_ConvertToString(boneNames[0]), model->name, models[0]->name);
			}
		}
	nextModel:;
	}
#line 278 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(numModels == (byte)numModels);
	obj->numModels = (byte)numModels;
#line 281 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(boneCount == (byte)boneCount);
	obj->numBones = (byte)boneCount;
#line 284 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(numModels > 0);
	obj->models = (XModel **)(MT_Alloc((sizeof(*obj->models) + sizeof(byte)) * numModels, MT_TYPE_MODEL_LIST));
	memcpy(obj->models, models, sizeof(models[0]) * numModels);
	memcpy(obj->models + numModels, modelParents, numModels);
	if (!g_empty)
		DObjInit();
#line 295 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(g_empty);
#line 296 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(!obj->duplicateParts);
	if (len)
	{
		duplicateParts[len] = 0;
		++len;
		unsigned int size = 4 * sizeof(int) + len;
		obj->duplicatePartsSize = (byte)size;
#line 305 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
		iassert(obj->duplicatePartsSize == size);
		obj->duplicateParts = SL_GetStringOfSize((const char *)duplicatePartBits, 0, obj->duplicatePartsSize, MT_TYPE_MODEL_DUPLICATE_PARTS);
	}
	else
	{
		obj->duplicatePartsSize = 17;
		obj->duplicateParts = (unsigned short)g_empty;
	}
}
#line 253

/*
=============
DObjComputeBounds
=============
*/
void DObjGetHierarchyBits(const DObj_s *obj, int boneIndex, int partBits[DOBJ_MAX_PART_BITS])
{
	int numModels;
	int j;
	XModel *subModel;
	const unsigned char *duplicateParts;
	unsigned char *parentList;
	int localBoneIndex;
	const unsigned char *pos;
	int newBoneIndex;
	int startIndex[DOBJ_MAX_SUBMODELS];
	const int *duplicatePartBits;
	XModel **models;
	const byte *modelParents;
	int bit;
	int highBoneIndex;
#line 344 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(obj);
#line 346
	bcassert(boneIndex, obj->numBones);
	partBits[0] = 0;
	partBits[1] = 0;
	partBits[2] = 0;
	partBits[3] = 0;
	numModels = obj->numModels;
#line 354
	iassert(numModels > 0);
#line 356
	iassert(obj->duplicateParts);
	duplicatePartBits = (const int *)SL_ConvertToString(obj->duplicateParts);
	duplicateParts = (const unsigned char *)(duplicatePartBits + DOBJ_MAX_PART_BITS);
	pos = duplicateParts;
	newBoneIndex = 0;
	subModel = NULL;
	models = obj->models;
	modelParents = (const byte *)&models[numModels];
	for (j = 0; j < numModels; j++)
	{
		startIndex[j] = newBoneIndex;
		subModel = models[j];
		newBoneIndex = startIndex[j] + subModel->numBones;
		if (newBoneIndex > boneIndex)
			break;
	}
	if (j == numModels)
		return;
	partBits[0] = 0x80000000u;
	parentList = subModel->parentList;
	for (;;)
	{
		localBoneIndex = boneIndex - startIndex[j];
	setPartUsed:
#line 394
		iassert(localBoneIndex >= 0);
		bit = 0x80000000u >> (boneIndex & 31);
		highBoneIndex = boneIndex >> 5;
		partBits[highBoneIndex] |= bit;
		if (!(duplicatePartBits[highBoneIndex] & bit))
		{
			newBoneIndex = localBoneIndex - subModel->numRootBones;
			if (newBoneIndex >= 0)
			{
				boneIndex -= parentList[newBoneIndex];
				continue;
			}
			boneIndex = modelParents[j];
			if (boneIndex == NO_BONEINDEX)
				return;
		}
		else
		{
			pos = duplicateParts;
			for (;;)
			{
#line 422
				iassert(*pos);
				if (boneIndex == *pos - 1)
				{
					boneIndex = pos[1] - 1;
					break;
				}
				pos += 2;
			}
		}
		do
		{
			j--;
#line 435
			iassert(j >= 0);
			localBoneIndex = boneIndex - startIndex[j];
		}
		while (localBoneIndex < 0);
		subModel = models[j];
		parentList = subModel->parentList;
		goto setPartUsed;
	}
}
int DObjSkelIsBoneUpToDate(DObj_s *obj, int boneIndex)
{
	DSkel *skel;
#line 458
	iassert(obj);
	skel = &obj->skel;
#line 461
	iassert(skel);
	return (skel->partBits.skel[boneIndex >> 5] & (0x80000000u >> (boneIndex & 31))) != 0;
}

void DObjSetTree(DObj_s *obj, XAnimTree_s *tree)
{
	obj->tree = tree;
}

static void DObjComputeBounds(DObj_s *obj)
{
#line 487 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
    iassert(obj);
    int numModels = obj->numModels;
    float radius = 0.0f;
    XModel **models = obj->models;
    for (int modelIndex = 0; modelIndex < numModels; ++modelIndex)
    {
#line 497 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
        iassert(models[modelIndex]);
        radius += XModelGetRadius(models[modelIndex]);
    }
    obj->radius = radius;
}

/*
=============
DObjCreate
=============
*/


void DObjCreate(DObjModel_s *dobjModels, unsigned int numModels, XAnimTree_s *tree, char *buf, unsigned int entnum)
{
#line 518 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(dobjModels);
	iassert(numModels > 0);
	iassert((unsigned)numModels <= DOBJ_MAX_SUBMODELS);
	DObj_s *obj = (DObj_s *)buf;
#line 523 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(obj);
	memset(&obj->skel, 0, sizeof(obj->skel));
	obj->duplicatePartsSize = 0;
	obj->duplicateParts = 0;
	obj->ignoreCollision = 0;
	obj->locked = 0;
	obj->entnum = entnum;
	memset(obj->hidePartBits, 0, sizeof(obj->hidePartBits));
	DObjCreateDuplicateParts(obj, dobjModels, numModels);
	DObjComputeBounds(obj);
	DObjSetTree(obj, tree);
}

/*
=============
DObjFree
=============
*/
void DObjClone(const DObj_s *from, char *buf)
{
	DObj_s *obj;
	obj = (DObj_s *)buf;
#line 553
	iassert(obj);
	memcpy(obj, from, sizeof(DObj_s));
	memset(&obj->skel, 0, sizeof(obj->skel));
	if (obj->duplicateParts && obj->duplicateParts != g_empty)
		SL_AddRefToString(obj->duplicateParts);
	DObjSetTree(obj, NULL);
	obj->models = (XModel **)MT_Alloc((sizeof(*obj->models) + sizeof(byte)) * from->numModels, MT_TYPE_MODEL_LIST);
	memcpy(obj->models, from->models, (sizeof(*obj->models) + sizeof(byte)) * from->numModels);
}

void DObjFree(DObj_s *obj)
{
#line 579 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
    iassert(obj);
    XModel **models = obj->models;
    if (models)
    {
        int size = (sizeof(*obj->models) + sizeof(byte)) * obj->numModels;
        MT_Free(models, size);
        obj->models = 0;
    }
    XAnimTree_s *tree = obj->tree;
    if (tree)
    {
#line 591 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
        iassert(tree->anims);
        obj->tree = 0;
    }
#line 595 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
    iassert(g_empty);
    if (obj->duplicateParts)
    {
        if (obj->duplicateParts != g_empty)
            SL_RemoveRefToStringOfSize(obj->duplicateParts, obj->duplicatePartsSize);
        obj->duplicatePartsSize = 0;
        obj->duplicateParts = 0;
    }
}

/*
=============
DObjGetSurface
=============
*/
void DObjGetCreateParms(const DObj_s *obj, DObjModel_s dobjModels[DOBJ_MAX_SUBMODELS], unsigned short *numModels, XAnimTree_s **tree, unsigned short *entnum)
{
	int modelIndex;
	DObjModel_s *dobjModel;
	int startBoneIndex;
	XModel *model;
	int matOffset[DOBJ_MAX_SUBMODELS];
	int boneIndex;
	unsigned short *boneNames;
	XModel **models;
	const byte *modelParents;
#line 621 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(obj);
	iassert(obj->numModels > 0 && obj->numModels <= DOBJ_MAX_SUBMODELS);
	iassert(dobjModels);
	iassert(numModels);
	iassert(tree);
	*numModels = obj->numModels;
	*tree = obj->tree;
	*entnum = obj->entnum;
	startBoneIndex = 0;
	models = obj->models;
	modelParents = (const byte *)&models[obj->numModels];
	for (modelIndex = 0, dobjModel = dobjModels; modelIndex < obj->numModels; ++modelIndex, ++dobjModel)
	{
		model = models[modelIndex];
		matOffset[modelIndex] = startBoneIndex;
		startBoneIndex += XModelNumBones(model);
		dobjModel->model = models[modelIndex];
		dobjModel->boneName = 0;
		dobjModel->ignoreCollision = DObjIgnoreCollision(obj, modelIndex);
		if (modelParents[modelIndex] != NO_BONEINDEX)
		{
			for (int parentModelIndex = modelIndex - 1; parentModelIndex >= 0; --parentModelIndex)
			{
				if (modelParents[modelIndex] < matOffset[parentModelIndex])
					continue;
				boneIndex = modelParents[modelIndex] - matOffset[parentModelIndex];
#line 653
				iassert(boneIndex < XModelNumBones( models[parentModelIndex] ));
				boneNames = XModelBoneNames(models[parentModelIndex]);
				dobjModel->boneName = boneNames[boneIndex];
				break;
			}
		}
	}
}

int DObjSkelExistsConst(const DObj_s *obj, int timeStamp)
{
	if (obj->skel.timeStamp == timeStamp && obj->skel.mat)
		return 1;
	return 0;
}

void DObjSkelClear(const DObj_s *obj)
{
	memset((DSkel *)&obj->skel, 0, sizeof(obj->skel));
}

void DObjGetBounds(const DObj_s *obj, float mins[3], float maxs[3])
{
#line 772
	iassert(obj);
	Vec3Set(mins, -obj->radius, -obj->radius, -obj->radius);
	Vec3Set(maxs, obj->radius, obj->radius, obj->radius);
}

void DObjPhysicsGetBounds(const DObj_s *obj, float mins[3], float maxs[3])
{
#line 781
	iassert(obj);
	iassert(obj->models[0]);
	XModelGetBounds(obj->models[0], mins, maxs);
}

enum PhysWorld
{
	PHYS_WORLD_DYNENT = 0,
	PHYS_WORLD_FX = 1,
	PHYS_WORLD_RAGDOLL = 2,
	PHYS_WORLD_COUNT = 3,
};

void DObjPhysicsSetCollisionFromXModel(const DObj_s *obj, PhysWorld worldIndex, int physId)
{
}

float DObjGetRadius(const DObj_s *obj)
{
#line 803
	iassert(obj);
	return obj->radius;
}

PhysPreset *DObjGetPhysPreset(const DObj_s *obj)
{
#line 811
	iassert(obj);
	iassert(obj->numModels > 0);
	iassert(obj->models[0]);
	return obj->models[0]->physPreset;
}

const char *DObjGetName(const DObj_s *obj)
{
#line 821
	iassert(obj);
	iassert(obj->numModels > 0);
	iassert(obj->models[0]);
	return obj->models[0]->name;
}

void DObjGetSkelMatrices(const DObj_s *obj, const int partBits[4], DObjSkelMat *mats)
{
	int boneCount;
	DObjAnimMat *mat;
	int boneIndex;

	boneCount = obj->numBones;
#line 843 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(boneCount <= DOBJ_MAX_PARTS);
	mat = DObjGetRotTransArray(obj);
#line 846
	iassert(mat);
	for (boneIndex = 0; boneIndex < boneCount; boneIndex++, mat++)
	{
		if (partBits[boneIndex >> 5] & (0x80000000u >> (boneIndex & 31)))
			LocalConvertQuatToSkelMat(mat, &mats[boneIndex]);
	}
}

XSurface *DObjGetSurface(const DObj_s *obj, int modelIndex, int subMatIndex, int lod)
{
#line 867 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	iassert(lod >= 0);
	const XModel *model = obj->models[modelIndex];
	unsigned int surfIndex = model->lodInfo[lod].surfIndex + subMatIndex;
	#line 871 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	bcassert(surfIndex, model->numsurfs);
	return &model->surfs[surfIndex];
}

/*
=============
DObjGetSurfaceName
=============
*/
const char *DObjGetSurfaceName(DObj_s *obj, int modelIndex, int subMatIndex, int lod)
{
#line 890 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
    iassert(lod >= 0);
    bcassert(subMatIndex, obj->models[modelIndex]->lodInfo[lod].numsurfs);
    const XModel *model = obj->models[modelIndex];
    unsigned int surfIndex = model->lodInfo[lod].surfIndex + subMatIndex;
#line 895 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
    bcassert(surfIndex, model->numsurfs);
    const char *name = (const char *)model->materialHandles[surfIndex];
    return name ? name : "DEFAULT";
}

/*
=============
DObjGetBoneName
=============
*/
int DObjGetNumSurfaces(const DObj_s *obj, char *lods)
{
	int numSurfaces;
	int j;

#line 918
	iassert(lods);
	XModel **models = obj->models;
	numSurfaces = 0;
	for (j = obj->numModels - 1; j >= 0; j--)
	{
		if (lods[j] < 0)
			continue;
		numSurfaces += models[j]->lodInfo[lods[j]].numsurfs;
	}
	return numSurfaces;
}

const char *DObjGetBoneName(const DObj_s *obj, int boneIndex)
{
#line 952 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
    iassert(obj);
    int numModels = obj->numModels;
    int offset = 0;
    XModel **models = obj->models;
    for (int modelIndex = 0; modelIndex < numModels; ++modelIndex)
    {
        const unsigned short *names = models[modelIndex]->boneNames;
        int numBones = models[modelIndex]->numBones;
        int index = boneIndex - offset;
#line 964 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
        iassert(index >= 0);
        if (index < numBones)
            return SL_ConvertToString(names[index]);
#line 967 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
        assertWithInt(numBones >= 0, numBones);
        offset += numBones;
    }
    return 0;
}
#line 971

/*
=============
DObjCalcAnim
=============
*/
const char *DObjGetModelParentBoneName(const DObj_s *obj, int modelIndex)
{
#line 984
	iassert(obj);
	assertWithInt(modelIndex < obj->numModels, modelIndex);
	return DObjGetBoneName(obj, ((const byte *)&obj->models[obj->numModels])[modelIndex]);
}

XAnimTree_s *DObjGetTree(const DObj_s *obj)
{
#line 1001
	iassert(obj);
	return obj->tree;
}

int DObjBad(const DObj_s *obj)
{
	int i;
	for (i = obj->numModels - 1; i >= 0; --i)
	{
		if (XModelBad(obj->models[i]))
			return 1;
	}
	return 0;
}

static void LocalInvMatrixTransformVectorQuatTrans(const vec3_t in, const DObjAnimMat *mat, vec3_t out)
{
	vec3_t temp;
	vec3_t axis[3];

	Vec3Sub(in, mat->trans, temp);
	LocalConvertQuatToMat(mat, axis);
	out[0] = temp[0] * axis[0][0] + temp[1] * axis[0][1] + temp[2] * axis[0][2];
	out[1] = temp[0] * axis[1][0] + temp[1] * axis[1][1] + temp[2] * axis[1][2];
	out[2] = temp[0] * axis[2][0] + temp[1] * axis[2][1] + temp[2] * axis[2][2];
}

void DObjTraceline(DObj_s *obj, vec3_t start, vec3_t end, unsigned char *priorityMap, DObjTrace_s *trace)
{
	vec3_t delta, center, diff, closest;
	float invL2;
	unsigned int localBoneIndex;
	XModel *model;
	unsigned int size;
	DObjAnimMat *boneMatrix;
	DObjAnimMat *hitBoneMatrix;
	vec3_t axis[3];
	float sphereFraction;
	float cappedSphereFraction;
	float diff2;
	vec3_t localStart;
	vec3_t localEnd;
	float enterFrac;
	float leaveFrac;
	float solidHitFrac;
	float dist1;
	float dist2;
	int t;
	float *bounds;
	unsigned char bStartSolid;
	unsigned char bEndSolid;
	float sign;
	float hitSign;
	int hitT;
	int traceHitT;
	unsigned int globalBoneIndex;
	unsigned int j;
	unsigned int numModels;
	unsigned int lowestPriority;
	unsigned int currentPriority;
	unsigned short *names;
	const unsigned char *pos;
	XBoneInfo *boneInfo;
	int ignoreCollision;
	unsigned char parentIndex;
	unsigned short classification;
	float deltaLengthSq;
	unsigned short classificationArray[DOBJ_MAX_PARTS];
	DSkel *skel;
	XModel **models;
	const byte *modelParents;

	trace->surfaceflags = 0;
	trace->modelIndex = 0;
	trace->partName = 0;
	trace->partGroup = 0;
	Vec3Clear(trace->normal);
	Vec3Sub(end, start, delta);
	deltaLengthSq = Vec3LengthSq(delta);
	if (deltaLengthSq == 0.0f)
		return;

	boneMatrix = DObjGetRotTransArray(obj);
	if (!boneMatrix)
		return;

	invL2 = 1.0f / deltaLengthSq;
	lowestPriority = 2;
	skel = &obj->skel;
#line 1132
	iassert(skel);
#line 1134
	iassert(obj->duplicateParts);
	pos = (const unsigned char *)SL_ConvertToString(obj->duplicateParts) + 16;
#line 1138
	assertVec3NotNaN(start);
	assertVec3NotNaN(end);

	models = obj->models;
	globalBoneIndex = 0;
	hitT = -1;
	traceHitT = -1;
	hitSign = 0.0f;
	solidHitFrac = trace->fraction;
	hitBoneMatrix = NULL;
	numModels = obj->numModels;
	modelParents = (const unsigned char *)&models[obj->numModels];
	for (j = 0; j < numModels; j++)
	{
		model = models[j];
		names = model->boneNames;
		size = model->numBones;
		ignoreCollision = obj->ignoreCollision & (1 << j);
		for (localBoneIndex = 0; localBoneIndex < size; localBoneIndex++, boneMatrix++, globalBoneIndex++)
		{
			classification = model->partClassification[localBoneIndex];
			currentPriority = priorityMap[classification];
			if (globalBoneIndex == pos[0] - 1)
			{
				pos += 2;
				if (currentPriority == 1)
				{
					classification = classificationArray[pos[-1] - 1];
					currentPriority = priorityMap[classification];
				}
			}
			else if (currentPriority == 1)
			{
				if (localBoneIndex < model->numRootBones)
				{
					parentIndex = modelParents[j];
					if (parentIndex != 255)
						classification = classificationArray[parentIndex];
					else
						classification = 0;
				}
				else
				{
					classification = classificationArray[globalBoneIndex - model->parentList[localBoneIndex - model->numRootBones]];
				}
				currentPriority = priorityMap[classification];
			}
			classificationArray[globalBoneIndex] = classification;

			if (ignoreCollision)
				continue;
			boneInfo = &model->boneInfo[localBoneIndex];
			if (!*(int *)&boneInfo->radiusSquared)
				continue;
			if (obj->hidePartBits[globalBoneIndex >> 5] & (0x80000000u >> (globalBoneIndex & 31)))
				continue;
#line 1201
			iassert(skel->partBits.skel[globalBoneIndex >> 5] & (HIGH_BIT >> (globalBoneIndex & 31)));
			if (lowestPriority > currentPriority)
				continue;
#line 1206
			assertVec4NotNaN(boneMatrix->quat);
			assertVec3NotNaN(boneMatrix->trans);

			LocalMatrixTransformVectorQuatTrans(boneInfo->offset, boneMatrix, center);
			Vec3Sub(start, center, diff);
			sphereFraction = -Vec3Dot(delta, diff) * invL2;
			cappedSphereFraction = I_fclamp(sphereFraction, 0.0f, 1.0f);
			Vec3Mad(diff, cappedSphereFraction, delta, closest);
			diff2 = boneInfo->radiusSquared - Vec3LengthSq(closest);
			if (diff2 <= 0.0f)
				continue;
			if (lowestPriority == currentPriority && sphereFraction - sqrtf(diff2 * invL2) >= trace->fraction)
				continue;

			LocalInvMatrixTransformVectorQuatTrans(start, boneMatrix, localStart);
			LocalInvMatrixTransformVectorQuatTrans(end, boneMatrix, localEnd);
#line 1231
			assertVec3NotNaN(localStart);
			assertVec3NotNaN(localEnd);

			enterFrac = 0.0f;
			leaveFrac = lowestPriority == currentPriority ? trace->fraction : solidHitFrac;
			bStartSolid = true;
			bEndSolid = true;
			sign = -1.0f;
			bounds = boneInfo->bounds[0];
			for (;;)
			{
#line 1247
				assertVec3NotNaN(bounds);
				for (t = 0; t < 3; t++)
				{
					dist1 = (localStart[t] - bounds[t]) * sign;
					dist2 = (localEnd[t] - bounds[t]) * sign;
					if (dist1 > 0.0f)
					{
						if (dist2 > 0.0f)
							goto nextBone;
						bStartSolid = false;
						float dist = dist1 - dist2;
#line 1261
						iassert(dist > 0);
						if (dist1 > dist * enterFrac)
						{
							enterFrac = dist1 / dist;
							if (enterFrac >= leaveFrac)
								goto nextBone;
							hitSign = sign;
							hitT = t;
						}
					}
					else if (dist2 > 0.0f)
					{
						bEndSolid = false;
						float dist = dist1 - dist2;
						iassert(dist < 0);
						if (dist1 > dist * leaveFrac)
						{
							leaveFrac = dist1 / dist;
							if (enterFrac >= leaveFrac)
								goto nextBone;
						}
					}
				}
				if (sign == 1.0f)
					break;
				sign = 1.0f;
				bounds += 3;
			}

			if (bStartSolid)
			{
				if (!bEndSolid)
					continue;
				if (Vec2Dot(start, delta) >= 0.0f)
					continue;
				trace->fraction = 0.0f;
				trace->modelIndex = j;
#line 1304
				sanityCheck(trace->modelIndex == j);
				trace->partName = names[localBoneIndex];
				trace->partGroup = classification;
				Vec2NormalizeTo(start, trace->normal);
#line 1310
				assertMsg(Vec3IsNormalized( trace->normal ), va("(%g %g %g) len %g", trace->normal[0], trace->normal[1], trace->normal[2], Vec3Length(trace->normal)));
				return;
			}

			if (lowestPriority == currentPriority)
			{
				if (enterFrac >= trace->fraction)
					continue;
			}
			else
			{
				lowestPriority = currentPriority;
			}
			trace->fraction = enterFrac;
#line 1327
			sanityCheckWithFloat(trace->fraction >= 0.0f && trace->fraction <= 1.0f, trace->fraction);
			trace->modelIndex = j;
			sanityCheck(trace->modelIndex == j);
			trace->partName = names[localBoneIndex];
			trace->partGroup = classification;
			iassert(hitT >= 0);
			iassert(hitT < 3);
			traceHitT = hitT;
			hitBoneMatrix = boneMatrix;
nextBone:
			;
		}
	}

	if (hitBoneMatrix)
	{
		iassert(traceHitT >= 0);
		iassert(traceHitT < 3);
		LocalConvertQuatToMat(hitBoneMatrix, axis);
		Vec3Scale(axis[traceHitT], hitSign, trace->normal);
	}
}
void DObjTracelinePartBits(DObj_s *obj, int partBits[4])
{
	unsigned int i;
	unsigned int j;
	unsigned int numModels;
	unsigned int numBones;
	unsigned int boneIndex;
	XModel **models;
	XModel *model;

	memset(partBits, 0, sizeof(int) * 4);
	models = obj->models;
	numModels = obj->numModels;
	boneIndex = 0;
	for (i = 0; i < numModels; ++i)
	{
		model = models[i];
		numBones = model->numBones;
		if (obj->ignoreCollision & (1 << i))
		{
			boneIndex += numBones;
			continue;
		}
		for (j = 0; j < numBones; ++j, ++boneIndex)
		{
			if (FloatAsInt(&model->boneInfo[j].radiusSquared))
			{
				if (!(obj->hidePartBits[boneIndex >> 5] & (0x80000000u >> (boneIndex & 31))))
					partBits[boneIndex >> 5] |= 0x80000000u >> (boneIndex & 31);
			}
		}
	}
	DObjCompleteHierarchyBits(obj, partBits);
}

void DObjGeomTraceline(DObj_s *obj, float localStart[3], float localEnd[3], int contentmask, DObjTrace_s *results)
{
	trace_t trace;
	DObjAnimMat *mat;
	XModel **models;
	unsigned int numModels;
	unsigned int i;
	int boneOffset;
	XModel *model;
	int partIndex;

	trace.fraction = results->fraction;
	results->modelIndex = 0;
	results->partName = 0;
	results->partGroup = 0;
#line 1431 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj.cpp"
	sanityCheckWithFloat(trace.fraction >= 0.0f && trace.fraction <= 1.0f, trace.fraction);
	Vec3Clear(trace.normal);
	trace.surfaceFlags = 0;
	mat = DObjGetRotTransArray(obj);
	if (mat)
	{
		models = obj->models;
		boneOffset = 0;
		numModels = obj->numModels;
		for (i = 0; i < numModels; ++i)
		{
			model = models[i];
			partIndex = XModelTraceLineAnimated(obj, i, boneOffset, &trace, mat, localStart, localEnd, contentmask);
			if (partIndex >= 0)
			{
				results->modelIndex = i;
#line 1450
				sanityCheck(results->modelIndex == i);
				results->partName = model->boneNames[partIndex];
			}
			boneOffset += model->numBones;
			mat += model->numBones;
		}
	}
	results->fraction = trace.fraction;
#line 1456
	sanityCheckWithFloat(results->fraction >= 0.0f && results->fraction <= 1.0f, results->fraction);
	results->surfaceflags = trace.surfaceFlags;
	Vec3Copy(trace.normal, results->normal);
}

void DObjGeomTracelinePartBits(DObj_s *obj, int contentmask, int partBits[4])
{
	unsigned int i;
	unsigned int numModels;
	XModel **models;
	int boneOffset;
	XModel *model;

	memset(partBits, 0, sizeof(int) * 4);
	models = obj->models;
	numModels = obj->numModels;
	boneOffset = 0;
	for (i = 0; i < numModels; ++i, boneOffset += model->numBones)
	{
		model = models[i];
		XModelTraceLineAnimatedPartBits(obj, i, boneOffset, contentmask, partBits);
	}
	DObjCompleteHierarchyBits(obj, partBits);
}

void DObjCalcAnim(const DObj_s *obj, int partBits[4])
{
#line 1512
	iassert(obj);
	DSkel *skel = (DSkel *)(&obj->skel);
#line 1515
	iassert(skel);
	int animPartBits[4];
	bool endEarly = true;
	for (int i = 0; i < 4; ++i)
	{
		animPartBits[i] = ~partBits[i] | skel->partBits.anim[i];
		if (~animPartBits[i])
			endEarly = false;
	}
	if (endEarly)
		return;

	for (int i = 0; i < 4; ++i)
		skel->partBits.anim[i] |= partBits[i];

	DObjAnimMat *mat = skel->mat;
	int boneIndex = 0;
	for (int modelIndex = 0; modelIndex < obj->numModels; ++modelIndex)
	{
		const XModel *model = obj->models[modelIndex];
		int remaining = model->numRootBones;
		while (remaining)
		{
			float *trans = mat->trans;
			if (!(animPartBits[boneIndex >> 5] & (0x80000000u >> (boneIndex & 31))))
			{
				mat->quat[0] = 0.0f;
				mat->quat[1] = 0.0f;
				mat->quat[2] = 0.0f;
				mat->quat[3] = 1.0f;
				Vec3Set(trans, 0.0f, 0.0f, 0.0f);
			}
			--remaining;
			++mat;
			++boneIndex;
		}

		const short *quats = model->quats;
		remaining = model->numBones - model->numRootBones;
		while (remaining)
		{
			float *trans = mat->trans;
			if (!(animPartBits[boneIndex >> 5] & (0x80000000u >> (boneIndex & 31))))
			{
				mat->quat[0] = quats[0] * (1.0f / 32767.0f);
				mat->quat[1] = quats[1] * (1.0f / 32767.0f);
				mat->quat[2] = quats[2] * (1.0f / 32767.0f);
				mat->quat[3] = quats[3] * (1.0f / 32767.0f);
				Vec3Set(trans, 0.0f, 0.0f, 0.0f);
			}
			--remaining;
			++mat;
			++boneIndex;
			quats += 4;
		}
	}
}

int DObjHasContents(DObj_s *obj, int contentmask)
{
	int i;
	XModel **models;
	models = obj->models;
	for (i = 0; i < obj->numModels; ++i)
	{
		if (XModelGetContents(models[i]) & contentmask)
			return 1;
	}
	return 0;
}

int DObjGetContents(const DObj_s *obj)
{
	int contents;
	int i;
	contents = 0;
	for (i = 0; i < obj->numModels; ++i)
		contents |= XModelGetContents(obj->models[i]);
	return contents;
}

int DObjSetLocalBoneIndex(DObj_s *obj, int partBits[4], int boneIndex, const float trans[3], const float angles[3])
{
	if (!DObjSetRotTransIndex(obj, partBits, boneIndex))
		return 0;
	DObjSetLocalTagInternal(obj, trans, angles, boneIndex);
	return 1;
}

int DObjGetBoneIndex(const DObj_s *obj, unsigned int name, byte *index)
{
	int numModels;
	unsigned int boneIndex;
	int modelIndex;
	XModel *model;
	unsigned int localBoneIndex;
	XModel **models;

#line 1644
	iassert(obj);
	iassert(name);
#line 1647
	assertWithString(SL_IsLowercaseString( name ), SL_ConvertToString( name ));
	localBoneIndex = *index;
	if (localBoneIndex == NO_BONEINDEX)
		return 0;
	numModels = obj->numModels;
	models = obj->models;
	if (localBoneIndex < obj->numBones)
	{
		for (modelIndex = 0; modelIndex < numModels; ++modelIndex)
		{
			model = models[modelIndex];
			if (localBoneIndex < model->numBones)
			{
				if (name == model->boneNames[localBoneIndex])
					return 1;
				break;
			}
			localBoneIndex -= model->numBones;
		}
	}
	boneIndex = 0;
	for (modelIndex = 0; modelIndex < numModels; ++modelIndex)
	{
		model = models[modelIndex];
		if (XModelGetBoneIndex(model, name, boneIndex, index))
			return 1;
		boneIndex += model->numBones;
	}
	*index = NO_BONEINDEX;
	return 0;
}

#line 1038

#line 1042
int DObjGetModelBoneIndex(const DObj_s *obj, const char *modelName, unsigned int name, byte *index)
{
	int numModels;
	unsigned int boneIndex;
	int modelIndex;
	XModel *model;
	unsigned int localBoneIndex;
	XModel **models;

#line 1698
	iassert(obj);
	iassert(name);
#line 1701
	assertWithString(SL_IsLowercaseString( name ), SL_ConvertToString( name ));
	localBoneIndex = *index;
	if (localBoneIndex == NO_BONEINDEX)
		return 0;
	models = obj->models;
	numModels = obj->numModels;
	if (localBoneIndex < obj->numBones)
	{
		for (modelIndex = 0; modelIndex < numModels; ++modelIndex)
		{
			model = models[modelIndex];
			if (localBoneIndex < model->numBones)
			{
				if (name == model->boneNames[localBoneIndex] && !I_stricmp(modelName, model->name))
					return 1;
				break;
			}
			localBoneIndex -= model->numBones;
		}
	}
	boneIndex = 0;
	for (modelIndex = 0; modelIndex < numModels; ++modelIndex)
	{
		model = models[modelIndex];
		if (!I_stricmp(modelName, model->name) && XModelGetBoneIndex(model, name, boneIndex, index))
			return 1;
		boneIndex += model->numBones;
	}
	*index = NO_BONEINDEX;
	return 0;
}

void DObjSetHidePartBits(DObj_s *obj, const unsigned int partBits[4])
{
	memcpy(obj->hidePartBits, partBits, sizeof(obj->hidePartBits));
}

int marker_dobj;
