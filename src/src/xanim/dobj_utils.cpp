#include <string.h>
#include <math.h>
#include <float.h>
#include "../../common/q_shared.h"
#include "../../common/cmdlib.h"
#include "../universal/assertive.h"
#include "../universal/com_math.h"
#include "../universal/com_vector.h"
#include "../universal/com_memory.h"
#include "dobj.h"
#include "xmodel.h"
#include "../universal/com_math_trig.h"

extern float R_GetBaseLodDist(const float origin[3]);
extern float R_GetAdjustedLodDist(float dist, XModelLodRampType lodRampType);
extern XModelLodRampType XModelGetLodRampType(const XModel *model);

inline float I_fres(float val)
{
#line 107 "c:\\trees\\cod3\\cod3src\\src\\universal\\com_math.h"
	iassert(val);
	return 1.0f / val;
}
#line 20 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_utils.cpp"
#include "../gfx_d3d/r_xsurface.h"
#include "../script/scr_memorytree.h"
#include "../script/scr_stringlist.h"
#include "../spu/spu_global.h"

/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/

/*
=============
DObjGetSurfaces
=============
*/
DObjAnimMat *DObjGetRotTransArray(const DObj_s *obj)
{
#line 29 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_utils.cpp"
	iassert(obj);
	return obj->skel.mat;
}

int DObjGetNumModels(const DObj_s *obj)
{
	return obj->numModels;
}

int DObjGetSurfaces(const DObj_s *obj, int *partBits, const char *lods)
{
	int j;
	int numBones;
	int boneIndex;
	int numModels;
	XModel *model;
	int surfaceCount;
	int targBoneIndexLow;
	int lod;
	int targBoneIndexHigh;
	int surfPartBits[7];
	XModel **models;

	numModels = obj->numModels;
#line 70 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_utils.cpp"
	iassert(numModels);
	models = obj->models;
	model = *models;
	numBones = XModelNumBones(model);
	lod = *lods;
	if (lod >= 0)
	{
		const XModelLodInfo *info = &model->lodInfo[lod];
		surfaceCount = info->numsurfs;
		partBits[0] = info->partBits[0];
		partBits[1] = info->partBits[1];
		partBits[2] = info->partBits[2];
		partBits[3] = info->partBits[3];
	}
	else
	{
		surfaceCount = 0;
		partBits[0] = 0;
		partBits[1] = 0;
		partBits[2] = 0;
		partBits[3] = 0;
	}
	boneIndex = numBones;
	surfPartBits[0] = 0;
	surfPartBits[1] = 0;
	surfPartBits[2] = 0;
	for (j = 1; j < numModels;)
	{
		model = models[j];
		numBones = XModelNumBones(model);
		lod = lods[j];
		if (lod >= 0)
		{
			const XModelLodInfo *info = &model->lodInfo[lod];
			surfaceCount += info->numsurfs;
			surfPartBits[3] = info->partBits[0];
			surfPartBits[4] = info->partBits[1];
			surfPartBits[5] = info->partBits[2];
			surfPartBits[6] = info->partBits[3];
			targBoneIndexHigh = boneIndex >> 5;
			targBoneIndexLow = boneIndex & 31;
			if ((boneIndex & 31) != 0)
			{
				const int leftShift = 32 - targBoneIndexLow;
				partBits[0] |= (unsigned int)surfPartBits[3 - targBoneIndexHigh] >> targBoneIndexLow;
				partBits[1] |= ((unsigned int)surfPartBits[4 - targBoneIndexHigh] >> targBoneIndexLow) | (surfPartBits[3 - targBoneIndexHigh] << leftShift);
				partBits[2] |= ((unsigned int)surfPartBits[5 - targBoneIndexHigh] >> targBoneIndexLow) | (surfPartBits[4 - targBoneIndexHigh] << leftShift);
				partBits[3] |= ((unsigned int)surfPartBits[6 - targBoneIndexHigh] >> targBoneIndexLow) | (surfPartBits[5 - targBoneIndexHigh] << leftShift);
			}
			else
			{
				partBits[0] |= surfPartBits[3 - targBoneIndexHigh];
				partBits[1] |= surfPartBits[4 - targBoneIndexHigh];
				partBits[2] |= surfPartBits[5 - targBoneIndexHigh];
				partBits[3] |= surfPartBits[6 - targBoneIndexHigh];
			}
		}
		++j;
		boneIndex += numBones;
	}
	return surfaceCount;
}

/*
=============
DObjCreateSkel
=============
*/
void DObjGetBoneInfo(const DObj_s *obj, XBoneInfo **boneInfo)
{
	int size;
	int i;
	int j;
	XModel *model;
	XModel **models;
	models = obj->models;
	for (j = 0; j < obj->numModels; j++)
	{
		model = models[j];
		size = model->numBones;
		for (i = 0; i < size; i++, boneInfo++)
			*boneInfo = &model->boneInfo[i];
	}
}

int DObjNumBones(const DObj_s *obj)
{
	return obj->numBones;
}

XModel *DObjGetModel(const DObj_s *obj, int modelIndex);

int DObjGetLodForDist(const DObj_s *obj, int modelIndex, float dist)
{
	return XModelGetLodForDist(obj->models[modelIndex], dist);
}

void DObjGetSetBones(const DObj_s *obj, int *setPartBits)
{
	for (int i = 0; i < DOBJ_MAX_PART_BITS; i++)
		setPartBits[i] = obj->skel.partBits.anim[i];
}


void DObjGetSurfaceData(const DObj_s *obj, const float origin[3], float scale, char lods[DOBJ_MAX_SUBMODELS])
{
	int modelIndex;
	int modelCount;
	float dist;
	XModel *model;
#line 162 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_utils.cpp"
	iassert(obj);
	modelCount = obj->numModels;
#line 165
	sanityCheck(modelCount <= DOBJ_MAX_SUBMODELS);
	dist = R_GetBaseLodDist(origin) * I_fres(scale);
	for (modelIndex = 0; modelIndex < modelCount; modelIndex++)
	{
		model = DObjGetModel(obj, modelIndex);
		lods[modelIndex] = (char)DObjGetLodForDist(obj, modelIndex, R_GetAdjustedLodDist(dist, XModelGetLodRampType(model)));
	}
}

unsigned int DObjGetRootBoneCount(const DObj_s *obj)
{
	XModel *model;
	model = DObjGetModel(obj, 0);
#line 255
	iassert(model->numRootBones);
	return model->numRootBones;
}

int DObjSetRotTransIndex(const DObj_s *obj, const int partBits[DOBJ_MAX_PART_BITS], int boneIndex)
{
	int boneIndexHigh;
	int boneIndexLow;
	DSkel *skel;
#line 271
	iassert(obj);
	iassert(obj->skel.mat);
	assertWithInt(boneIndex >= 0, boneIndex);
	assertWithInt(boneIndex < obj->numBones, boneIndex);
	boneIndexHigh = boneIndex >> 5;
	boneIndexLow = 0x80000000u >> (boneIndex & 31);
	skel = (DSkel *)&obj->skel;
	if (!(partBits[boneIndexHigh] & boneIndexLow))
		return 0;
	if (skel->partBits.anim[boneIndexHigh] & boneIndexLow)
		return 0;
#line 286
	iassert(!(skel->partBits.skel[boneIndexHigh] & boneIndexLow));
	skel->partBits.anim[boneIndexHigh] |= boneIndexLow;
	return 1;
}

bool DObjSetSkelRotTransIndex(const DObj_s *obj, const int partBits[DOBJ_MAX_PART_BITS], int boneIndex)
{
	int boneIndexHigh;
	int boneIndexLow;
	DSkel *skel;
#line 303
	iassert(obj);
	iassert(obj->skel.mat);
	assertWithInt(boneIndex >= 0, boneIndex);
	assertWithInt(boneIndex < obj->numBones, boneIndex);
	boneIndexHigh = boneIndex >> 5;
	boneIndexLow = 0x80000000u >> (boneIndex & 31);
	skel = (DSkel *)&obj->skel;
	if (!(partBits[boneIndexHigh] & boneIndexLow))
		return true;
	if (skel->partBits.anim[boneIndexHigh] & boneIndexLow)
		return false;
#line 318
	iassert(!(skel->partBits.skel[boneIndexHigh] & boneIndexLow));
	skel->partBits.anim[boneIndexHigh] |= boneIndexLow;
	skel->partBits.skel[boneIndexHigh] |= boneIndexLow;
	return true;
}

void DObjSetAngles(DObjAnimMat *rotTrans, const float angles[3]);
void DObjClearAngles(DObjAnimMat *rotTrans);
void DObjSetTrans(DObjAnimMat *rotTrans, const float trans[3]);
int DObjSetControlRotTransIndex(const DObj_s *obj, const int partBits[DOBJ_MAX_PART_BITS], int boneIndex);

void DObjSetLocalTagInternal(const DObj_s *obj, const float trans[3], const float angles[3], int boneIndex)
{
	DObjAnimMat *rotTrans;

	rotTrans = DObjGetRotTransArray(obj);
	if (!rotTrans)
		return;
	rotTrans += boneIndex;
	if (angles)
		DObjSetAngles(rotTrans, angles);
	else
		DObjClearAngles(rotTrans);
	DObjSetTrans(rotTrans, trans);
}

void DObjSetControlTagAngles(const DObj_s *obj, int partBits[DOBJ_MAX_PART_BITS], unsigned int boneIndex, float angles[3])
{
	if (boneIndex >= 254)
	{
#line 336
		assertWithInt((boneIndex == 254) || (boneIndex == 255), boneIndex);
		return;
	}
	if (DObjSetControlRotTransIndex(obj, partBits, boneIndex))
	{
		float trans[3] = { 0.0f, 0.0f, 0.0f };
		DObjSetLocalTagInternal(obj, trans, angles, boneIndex);
	}
}

XModel *DObjGetModel(const DObj_s *obj, int modelIndex)
{
#line 352
	iassert(obj);
	assertWithInt(modelIndex < obj->numModels, modelIndex);
	return obj->models[modelIndex];
}

void DObjSetLocalTag(const DObj_s *obj, int partBits[DOBJ_MAX_PART_BITS], unsigned int boneIndex, const float trans[3], const float angles[3])
{
	if (boneIndex >= 254)
	{
#line 369
		assertWithInt((boneIndex == 254) || (boneIndex == 255), boneIndex);
		return;
	}
	if (DObjSetRotTransIndex(obj, partBits, boneIndex))
		DObjSetLocalTagInternal(obj, trans, angles, boneIndex);
}

void DObjSetAngles(DObjAnimMat *rotTrans, const float angles[3])
{
	float yaw[2], pitch[2], roll[2];
	float q[4];

	FastSinCos(angles[1] * (float)((M_PI / 180.0f) * 0.5), &yaw[0], &yaw[1]);
	FastSinCos(angles[0] * (float)((M_PI / 180.0f) * 0.5), &pitch[0], &pitch[1]);
	FastSinCos(angles[2] * (float)((M_PI / 180.0f) * 0.5), &roll[0], &roll[1]);
	q[0] = -pitch[0] * yaw[0];
	q[1] = pitch[0] * yaw[1];
	q[2] = pitch[1] * yaw[0];
	q[3] = pitch[1] * yaw[1];
	rotTrans->quat[0] = roll[0] * q[3] + roll[1] * q[0];
	rotTrans->quat[1] = roll[0] * q[2] + roll[1] * q[1];
	rotTrans->quat[2] = roll[1] * q[2] - roll[0] * q[1];
	rotTrans->quat[3] = roll[1] * q[3] - roll[0] * q[0];
}

void DObjClearAngles(DObjAnimMat *rotTrans)
{
	Vec3Clear(rotTrans->quat);
	rotTrans->quat[3] = 1.0f;
}

void DObjSetTrans(DObjAnimMat *rotTrans, const float trans[3])
{
	rotTrans->transWeight = 0.0f;
	Vec3Copy(trans, rotTrans->trans);
}

void DObjCompleteHierarchyBits(const DObj_s *obj, int partBits[DOBJ_MAX_PART_BITS])
{
	int numModels;
	int j;
	XModel *subModel;
	const unsigned char *duplicateParts;
	unsigned char *parentList;
	int objBoneIndex;
	int localBoneIndex;
	const unsigned char *pos;
	int newBoneIndex;
	int startIndex[DOBJ_MAX_SUBMODELS];
	const int *duplicatePartBits;
	XModel **models;
	const byte *modelParents;
#line 480 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_utils.cpp"
	iassert(obj);
	iassert(obj->numBones > 0);
	objBoneIndex = obj->numBones - 1;
	numModels = obj->numModels;
#line 486
	iassert(numModels > 0);
#line 488
	iassert(obj->duplicateParts);
	duplicatePartBits = (const int *)SL_ConvertToStringOfSize(obj->duplicateParts, obj->duplicatePartsSize);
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
		if (newBoneIndex > objBoneIndex)
			break;
	}
#line 510
	iassert(j != numModels);
	partBits[0] |= 0x80000000u;
	parentList = subModel->parentList;
	for (;;)
	{
		localBoneIndex = objBoneIndex - startIndex[j];
		if (localBoneIndex < 0)
		{
			j--;
			if (j < 0)
				return;
			subModel = models[j];
			parentList = subModel->parentList;
			continue;
		}
		if (!(partBits[objBoneIndex >> 5] & (0x80000000u >> (objBoneIndex & 31))))
		{
			objBoneIndex--;
			continue;
		}
		if (!(duplicatePartBits[objBoneIndex >> 5] & (0x80000000u >> (objBoneIndex & 31))))
		{
			newBoneIndex = localBoneIndex - subModel->numRootBones;
			if (newBoneIndex >= 0)
			{
				newBoneIndex = objBoneIndex - parentList[newBoneIndex];
			}
			else
			{
				newBoneIndex = modelParents[j];
				if (newBoneIndex == 255)
				{
					objBoneIndex--;
					continue;
				}
			}
		}
		else
		{
			pos = duplicateParts;
			for (;;)
			{
#line 561
				iassert(*pos);
				if (objBoneIndex == *pos - 1)
				{
					newBoneIndex = pos[1] - 1;
					break;
				}
				pos += 2;
			}
		}
#line 571
		iassert((unsigned)newBoneIndex < obj->numBones);
		partBits[newBoneIndex >> 5] |= 0x80000000u >> (newBoneIndex & 31);
		objBoneIndex--;
	}
}

int DObjSetControlRotTransIndex(const DObj_s *obj, const int partBits[DOBJ_MAX_PART_BITS], int boneIndex)
{
	int boneIndexHigh;
	int boneIndexLow;
	DSkel *skel;
#line 589
	iassert(obj);
	iassert(obj->skel.mat);
	iassert(boneIndex >= 0);
	iassert(boneIndex < obj->numBones);
	boneIndexHigh = boneIndex >> 5;
	boneIndexLow = 0x80000000u >> (boneIndex & 31);
	skel = (DSkel *)&obj->skel;
	if (!(partBits[boneIndexHigh] & boneIndexLow))
		return 0;
	if (skel->partBits.anim[boneIndexHigh] & boneIndexLow)
		return 0;
#line 604
	iassert(!(skel->partBits.skel[boneIndexHigh] & boneIndexLow));
	skel->partBits.control[boneIndexHigh] |= boneIndexLow;
	skel->partBits.anim[boneIndexHigh] |= boneIndexLow;
	return 1;
}

int DObjSkelExists(const DObj_s *obj, int timeStamp)
{
	if (obj->skel.timeStamp == timeStamp)
		return obj->skel.mat != NULL;
	memset((DSkel *)&obj->skel, 0, sizeof(obj->skel));
	return 0;
}

void DObjClearSkel(const DObj_s *obj)
{
	memset((DSkelPartBits *)&obj->skel.partBits, 0, sizeof(obj->skel.partBits));
}

int DObjSkelAreBonesUpToDate(const DObj_s *obj, int *partBits)
{
	DSkel *skel;
	int i;
#line 646
	iassert(obj);
	skel = (DSkel *)&obj->skel;
#line 649
	iassert(skel);
	for (i = 0; i < DOBJ_MAX_PART_BITS; i++)
	{
		if (~skel->partBits.skel[i] & partBits[i])
			return 0;
	}
	return 1;
}

void DObjSkelSetSkel(const DObj_s *obj, int *partBits)
{
	DSkel *skel;
	int i;
#line 671
	iassert(obj);
	skel = (DSkel *)&obj->skel;
#line 674
	iassert(skel);
	for (i = 0; i < DOBJ_MAX_PART_BITS; i++)
	{
		skel->partBits.skel[i] |= partBits[i];
		skel->partBits.anim[i] |= partBits[i];
	}
}

int DObjGetAllocSkelSize(const DObj_s *obj)
{
	return (int)sizeof(DObjAnimMat) * obj->numBones;
}

void DObjCreateSkel(const DObj_s *obj, char *buf, int timeStamp)
{
	memset(buf, 255, DObjGetAllocSkelSize(obj));
	DSkel *skel = (DSkel *)(&obj->skel);
	skel->mat = (DObjAnimMat *)buf;
	skel->timeStamp = timeStamp;

    for (int i = 0; i < 4; ++i)
    {
#line 717 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_utils.cpp"
        iassert(!obj->skel.partBits.anim[i]);
        iassert(!obj->skel.partBits.control[i]);
        iassert(!obj->skel.partBits.skel[i]);
    }
}

DObjAnimMat *I_dmaGetDObjSkel(const DObj_s *obj)
{
#line 735
	iassert(obj->skel.mat);
	return obj->skel.mat;
}

void DObjGetHidePartBits(const DObj_s *obj, unsigned int partBits[DOBJ_MAX_PART_BITS])
{
	for (int i = 0; i < DOBJ_MAX_PART_BITS; i++)
		partBits[i] = obj->hidePartBits[i];
}
