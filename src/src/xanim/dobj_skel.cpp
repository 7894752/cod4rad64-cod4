#line 1 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_skel.cpp"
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
#include "../gfx_d3d/r_xsurface.h"
#include "../script/scr_memorytree.h"
#include "../script/scr_stringlist.h"
#include "../spu/spu_global.h"
#include "dobj_skel_inlines.h"

/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
// DObj skeleton calculation.


enum
{
	DUPLICATE_BONE_INDEX = 0,
	DUPLICATE_PARENT_INDEX = 1,
	DUPLICATE_RECORD_SIZE = 2,
	DUPLICATE_INDEX_BIAS = 1,
	DOBJ_PART_BITS_WORD_COUNT = 4
};

inline void LocalQuatMultiplyEquals(const float in[4], float inout[4]);
inline void LocalMatrixTransformVectorQuatTransEquals(const DObjAnimMat *parent, float vector[3]);
inline void LocalQuatMultiplyReverseEquals(const float in[4], float inout[4]);
inline void LocalQuatMultiplyReverseInverse(const float in1[4], const float in2[4], float out[4]);
static void GetControlAndDuplicatePartBits(
	const DObj_s *obj,
	const int partBits[4],
	const int ignorePartBits[4],
	const int *savedDuplicatePartBits,
	int calcPartBits[4],
	int controlPartBits[4]);
static const byte *CalcSkelDuplicateBones(
	const XModel *model,
	DSkel *skel,
	int minBoneIndex,
	const byte *pos);
static void CalcSkelRootBonesNoParentOrDuplicate(const XModel *model, DSkel *skel, int minBoneIndex, int calcPartBits[4]);
static void CalcSkelRootBonesWithParent(const XModel *model, DSkel *skel, unsigned int minBoneIndex, unsigned int modelParent, int calcPartBits[4], const int controlPartBits[4]);
static void CalcSkelNonRootBones(const XModel *model, DSkel *skel, int minBoneIndex, int calcPartBits[4], const int controlPartBits[4]);

/*
=============
LocalQuatMultiplyEquals
=============
*/
inline void LocalQuatMultiplyEquals(const float in[4], float inout[4])
{
	float temp[3];
	temp[0] = inout[0] * in[3] + inout[3] * in[0] + inout[2] * in[1] - inout[1] * in[2];
	temp[1] = inout[1] * in[3] - inout[2] * in[0] + inout[3] * in[1] + inout[0] * in[2];
	temp[2] = inout[2] * in[3] + inout[1] * in[0] - inout[0] * in[1] + inout[3] * in[2];
	inout[3] = inout[3] * in[3] - inout[0] * in[0] - inout[1] * in[1] - inout[2] * in[2];
	Vec3Copy(temp, inout);
}

/*
=============
LocalMatrixTransformVectorQuatTransEquals
=============
*/
inline void LocalMatrixTransformVectorQuatTransEquals(const DObjAnimMat *parent, float vector[3])
{
	float axis[3][3], transformed[2];
	LocalConvertQuatToMat(parent, axis);
	transformed[0] = vector[0] * axis[0][0] + vector[1] * axis[1][0] + vector[2] * axis[2][0] + parent->trans[0];
	transformed[1] = vector[0] * axis[0][1] + vector[1] * axis[1][1] + vector[2] * axis[2][1] + parent->trans[1];
	vector[2] = vector[0] * axis[0][2] + vector[1] * axis[1][2] + vector[2] * axis[2][2] + parent->trans[2];
	vector[0] = transformed[0];
	vector[1] = transformed[1];
}

/*
=============
LocalQuatMultiplyReverseEquals
=============
*/
inline void LocalQuatMultiplyReverseEquals(const float in[4], float inout[4])
{
	float temp[3];
	temp[0] = in[0] * inout[3] + in[3] * inout[0] + in[2] * inout[1] - in[1] * inout[2];
	temp[1] = in[1] * inout[3] - in[2] * inout[0] + in[3] * inout[1] + in[0] * inout[2];
	temp[2] = in[2] * inout[3] + in[1] * inout[0] - in[0] * inout[1] + in[3] * inout[2];
	inout[3] = in[3] * inout[3] - in[0] * inout[0] - in[1] * inout[1] - in[2] * inout[2];
	Vec3Copy(temp, inout);
}

/*
=============
LocalQuatMultiplyReverseInverse
=============
*/
inline void LocalQuatMultiplyReverseInverse(const float in1[4], const float in2[4], float out[4])
{
	out[0] = (in2[0] * in1[3] - in1[0] * in2[3]) - in2[2] * in1[1] + in2[1] * in1[2];
	out[1] = (in2[1] * in1[3] + in2[2] * in1[0]) - in1[1] * in2[3] - in1[2] * in2[0];
	out[2] = (in2[2] * in1[3] - in2[1] * in1[0]) + in1[1] * in2[0] - in1[2] * in2[3];
	out[3] = (in2[0] * in1[0] + in1[3] * in2[3]) + in2[1] * in1[1] + in2[2] * in1[2];
}

/*
=============
GetControlAndDuplicatePartBits
=============
*/
static void GetControlAndDuplicatePartBits(
	const DObj_s *obj,
	const int partBits[4],
	const int ignorePartBits[4],
	const int *savedDuplicatePartBits,
	int calcPartBits[4],
	int controlPartBits[4])
{
	int boneIndexLow;
	int i;
	int boneIndexHigh;
	DSkel *skel;
	int boneIndex;

	skel = (DSkel *)&obj->skel;
#line 86
	iassert(skel);
	for (i = 0; i < DOBJ_PART_BITS_WORD_COUNT; ++i)
	{
		skel->partBits.skel[i] |= partBits[i];
		controlPartBits[i] = skel->partBits.control[i];
		calcPartBits[i] = ~(savedDuplicatePartBits[i] | ignorePartBits[i]);
		if (controlPartBits[i] & savedDuplicatePartBits[i])
		{
			DObjDumpInfo(obj);
			for (boneIndex = 0; boneIndex < obj->numBones; ++boneIndex)
			{
				boneIndexHigh = boneIndex >> 5;
				boneIndexLow = HIGH_BIT >> (boneIndex & 31);
				if ((controlPartBits[boneIndexHigh] & boneIndexLow) && (savedDuplicatePartBits[boneIndexHigh] & boneIndexLow))
					break;
			}

			if (!alwaysfails)
			{
				Assert_MyHandler(
				    __FILE__,
				    __LINE__,
				    0,
				    va("control/meld conflict on bone %d - see the console log for details", boneIndex));
			}
		}
	}
}
#line 166

/*
=============
CalcSkelDuplicateBones
=============
*/
static const byte *CalcSkelDuplicateBones(
	const XModel *model,
	DSkel *skel,
	int minBoneIndex,
	const byte *pos)
{
	DObjAnimMat *mat = skel->mat;
	const unsigned int maxBoneIndex = minBoneIndex + model->numBones;

	for (int boneIndex = pos[DUPLICATE_BONE_INDEX] - DUPLICATE_INDEX_BIAS;
	     boneIndex < maxBoneIndex;
	     boneIndex = pos[DUPLICATE_BONE_INDEX] - DUPLICATE_INDEX_BIAS)
	{
		int parentIndex = pos[DUPLICATE_PARENT_INDEX] - DUPLICATE_INDEX_BIAS;
#line 131
		iassert(parentIndex < boneIndex);
		memcpy(
		    &mat[boneIndex],
		    &mat[parentIndex],
		    sizeof(DObjAnimMat));
		pos += DUPLICATE_RECORD_SIZE;
	}

	return pos;
}
#line 195

/*
=============
I_min
=============
*/
inline int I_min(int x, int y)
{
	return x <= y ? x : y;
}

/*
=============
CalcSkelRootBonesNoParentOrDuplicate
=============
*/
static void CalcSkelRootBonesNoParentOrDuplicate(
	const XModel *model,
	DSkel *skel,
	int minBoneIndex,
	int calcPartBits[4])
{
	DObjAnimMat *mat;
	int boneIndexHigh;
	int boneIndexLow;
	int bits;
	int boneBit;
	int maxBoneIndex;
	int maxBoneIndexHigh;
	int maxBoneIndexLow;
	int boneIndex;

	maxBoneIndex = minBoneIndex + model->numRootBones;
	boneIndexHigh = minBoneIndex >> 5;
	maxBoneIndexHigh = (maxBoneIndex - 1) >> 5;
	maxBoneIndex -= boneIndexHigh << 5;
	mat = skel->mat;

	for (; boneIndexHigh <= maxBoneIndexHigh; ++boneIndexHigh, maxBoneIndex -= 32)
	{
		bits = calcPartBits[boneIndexHigh];
		maxBoneIndexLow = I_min(maxBoneIndex, 32);

		for (;;)
		{
			boneIndexLow = CountLeadingZeros(bits);
			if (boneIndexLow >= maxBoneIndexLow)
				break;

			boneIndex = (boneIndexHigh << 5) + boneIndexLow;
			boneBit = 0x80000000u >> boneIndexLow;
#line 174 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_skel.cpp"
			iassert(bits & boneBit);
			bits &= ~boneBit;
			calcPartBits[boneIndexHigh] = bits;

			DObjAnimMat *boneMat = &mat[boneIndex];
			const float lengthSq = Vec4LengthSq(boneMat->quat);
			if (lengthSq != 0.0f)
			{
				boneMat->transWeight = 2.0f / lengthSq;
			}
			else
			{
				boneMat->quat[3] = 1.0f;
				boneMat->transWeight = 2.0f;
			}
#line 180 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_skel.cpp"
			iassert(!IS_NAN((mat[boneIndex].quat)[0]) && !IS_NAN((mat[boneIndex].quat)[1]) && !IS_NAN((mat[boneIndex].quat)[2]) && !IS_NAN((mat[boneIndex].quat)[3]));
#line 181 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_skel.cpp"
			iassert(!IS_NAN((mat[boneIndex].trans)[0]) && !IS_NAN((mat[boneIndex].trans)[1]) && !IS_NAN((mat[boneIndex].trans)[2]));
		}
	}
}
#line 266

/*
=============
CalcSkelRootBonesWithParent
=============
*/
static void CalcSkelRootBonesWithParent(const XModel *model, DSkel *skel, unsigned int minBoneIndex, unsigned int modelParent, int calcPartBits[4], const int controlPartBits[4])
{
	unsigned int maxBoneIndex = minBoneIndex + model->numRootBones;
	unsigned int boneIndexHigh = minBoneIndex >> 5;
	unsigned int maxBoneIndexHigh = (maxBoneIndex - 1) >> 5;
	maxBoneIndex -= boneIndexHigh << 5;
	DObjAnimMat *rootMat = skel->mat;
	const DObjAnimMat *parentMat = &rootMat[modelParent];
	while (boneIndexHigh <= maxBoneIndexHigh)
	{
		int bits = calcPartBits[boneIndexHigh];
		unsigned int maxBoneIndexLow = I_min(maxBoneIndex, 32);
		for (;;)
		{
			unsigned int boneIndexLow = CountLeadingZeros(bits);
			if (boneIndexLow >= maxBoneIndexLow)
				break;
			unsigned int boneIndex = (boneIndexHigh << 5) + boneIndexLow;
			unsigned int boneBit = 0x80000000u >> boneIndexLow;
#line 227
			iassert(bits & boneBit);
			bits &= ~boneBit;
			calcPartBits[boneIndexHigh] = bits;
#line 231
			iassert(modelParent < boneIndex);
			iassert(skel->partBits.anim[boneIndexHigh] & boneBit);
			iassert(skel->partBits.skel[modelParent >> 5] & (HIGH_BIT >> (modelParent & 31)));
			iassert(skel->partBits.anim[modelParent >> 5] & (HIGH_BIT >> (modelParent & 31)));
			DObjAnimMat *childMat = &skel->mat[boneIndex];
			if (!(controlPartBits[boneIndexHigh] & boneBit))
				LocalQuatMultiplyEquals(parentMat->quat, childMat->quat);
			else
			{
				float relative[4];
#line 243
				iassert(skel->partBits.skel[0] & HIGH_BIT);
				iassert(skel->partBits.anim[0] & HIGH_BIT);
				LocalQuatMultiplyReverseInverse(rootMat->quat, parentMat->quat, relative);
				LocalQuatMultiplyReverseEquals(relative, childMat->quat);
				LocalQuatMultiplyEquals(rootMat->quat, childMat->quat);
			}
#line 251
			assertVec4NotNaN(childMat->quat);
			assertVec3NotNaN(childMat->trans);
			SkelSetQuatWeight(childMat);
			LocalMatrixTransformVectorQuatTransEquals(parentMat, childMat->trans);
#line 257
			assertVec3NotNaN(childMat->trans);
		}
		++boneIndexHigh;
		maxBoneIndex -= 32;
	}
}
#line 312

/*
=============
CalcSkelNonRootBones
=============
*/
static void CalcSkelNonRootBones(const XModel *model, DSkel *skel, int minBoneIndex, int calcPartBits[4], const int controlPartBits[4])
{
	int maxBoneIndex;
	unsigned int boneBit;
	int boneIndexLow;
	int boneIndexHigh;
	int parentOffset;
	const unsigned char *parentList;
	int boneOffset;
	DObjAnimMat *mat;
	int bits;
	const float *trans;
	int maxBoneIndexLow;
	int maxBoneIndexHigh;
	int boneIndex;
	const DObjAnimMat *parentMat;
	DObjAnimMat *childMat;

	maxBoneIndex = minBoneIndex + (model->numBones - model->numRootBones);
	boneIndexHigh = minBoneIndex >> 5;
	maxBoneIndexHigh = (maxBoneIndex - 1) >> 5;
	maxBoneIndex -= boneIndexHigh << 5;
	mat = skel->mat;
	while (boneIndexHigh <= maxBoneIndexHigh)
	{
		bits = calcPartBits[boneIndexHigh];
		maxBoneIndexLow = I_min(maxBoneIndex, 32);
		for (;;)
		{
			boneIndexLow = CountLeadingZeros(bits);
			if (boneIndexLow >= maxBoneIndexLow)
				break;
			boneIndex = (boneIndexHigh << 5) + boneIndexLow;
			boneBit = 0x80000000u >> boneIndexLow;
#line 306
			iassert(bits & boneBit);
			bits &= ~boneBit;
			calcPartBits[boneIndexHigh] = bits;
			childMat = &mat[boneIndex];
			boneOffset = boneIndex - minBoneIndex;
			parentList = &model->parentList[boneOffset];
			parentOffset = *parentList;
			parentMat = childMat - parentOffset;
#line 317
			iassert(skel->partBits.anim[boneIndexHigh] & boneBit);
			iassert(skel->partBits.skel[(boneIndex - parentOffset) >> 5] & (HIGH_BIT >> ((boneIndex - parentOffset) & 31)));
			iassert(skel->partBits.anim[(boneIndex - parentOffset) >> 5] & (HIGH_BIT >> ((boneIndex - parentOffset) & 31)));
			if (!(controlPartBits[boneIndexHigh] & boneBit))
				LocalQuatMultiplyEquals(parentMat->quat, childMat->quat);
			else
			{
				float quat[4];
				#line 327
				iassert(skel->partBits.skel[0] & HIGH_BIT);
				iassert(skel->partBits.anim[0] & HIGH_BIT);
				LocalQuatMultiplyReverseInverse(mat->quat, parentMat->quat, quat);
				LocalQuatMultiplyReverseEquals(quat, childMat->quat);
				LocalQuatMultiplyEquals(mat->quat, childMat->quat);
			}
#line 335
			assertVec4NotNaN(childMat->quat);
			assertVec3NotNaN(childMat->trans);
			SkelSetQuatWeight(childMat);
			trans = &model->trans[3 * boneOffset];
			Vec3Add(childMat->trans, trans, childMat->trans);
			LocalMatrixTransformVectorQuatTransEquals(parentMat, childMat->trans);
#line 343
			assertVec3NotNaN(childMat->trans);
		}
		++boneIndexHigh;
		maxBoneIndex -= 32;
	}
}
#line 364

/*
=============
DObjCalcSkel
=============
*/
void DObjCalcSkel(const DObj_s *obj, int partBits[4])
{
	const byte *pos;
	int j;
	const byte *modelParents;
	const byte *duplicateParts;
	unsigned int boneIndex;
	int controlPartBits[DOBJ_PART_BITS_WORD_COUNT];
	int numModels;
	XModel *model;
	unsigned int modelParent;
	DSkel *skel;
	int calcPartBits[DOBJ_PART_BITS_WORD_COUNT];
	int ignorePartBits[DOBJ_PART_BITS_WORD_COUNT];
	int i;
	XModel **models;
	bool bFinished;
	const int *savedDuplicatePartBits;

#line 377
	iassert(obj);
	skel = (DSkel *)(&obj->skel);
#line 380
	iassert(skel);
	bFinished = true;
	for (i = 0; i < DOBJ_PART_BITS_WORD_COUNT; ++i)
	{
		ignorePartBits[i] = skel->partBits.skel[i] | ~partBits[i];
		if (~ignorePartBits[i])
			bFinished = false;
	}
	if (bFinished)
		return;

	DObjCalcAnim(obj, partBits);
#line 399
	iassert(obj->duplicateParts);
	savedDuplicatePartBits = (const int *)SL_ConvertToStringOfSize(obj->duplicateParts, obj->duplicatePartsSize);
	duplicateParts = (const byte *)(
	    savedDuplicatePartBits + DOBJ_PART_BITS_WORD_COUNT);
	GetControlAndDuplicatePartBits(obj, partBits, ignorePartBits,
	                               savedDuplicatePartBits, calcPartBits, controlPartBits);

	numModels = obj->numModels;
	boneIndex = 0;
	pos = duplicateParts;
	models = obj->models;
	modelParents = (const byte *)(&models[numModels]);
	for (j = 0; j < numModels; ++j, boneIndex += model->numBones)
	{
		model = models[j];
		modelParent = modelParents[j];
		pos = CalcSkelDuplicateBones(model, skel, boneIndex, pos);
		if (modelParent == 255)
			CalcSkelRootBonesNoParentOrDuplicate(model, skel, boneIndex, calcPartBits);
		else
		{
			CalcSkelRootBonesWithParent(model, skel, boneIndex,
			                            modelParent, calcPartBits, controlPartBits);
		}
		CalcSkelNonRootBones(model, skel, boneIndex + model->numRootBones,
		                     calcPartBits, controlPartBits);
	}
#line 428
	iassert(!(*pos));
	for (boneIndex = 0; boneIndex < obj->numBones; ++boneIndex)
	{
		if (skel->partBits.anim[boneIndex >> 5] & (HIGH_BIT >> (boneIndex & 31)))
		{
#line 435
			assertVec4NotNaN(skel->mat[boneIndex].quat);
			assertVec3NotNaN(skel->mat[boneIndex].trans);
		}
	}
}
#line 435

static void DObjCalcBaseAnim(const DObj_s *obj, DObjAnimMat *mat, int partBits[4])
{
#line 454 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_skel.cpp"
	iassert(obj);
	iassert(mat);
	int boneIndex = 0;
	for (int modelIndex = 0; modelIndex < obj->numModels; ++modelIndex)
	{
		const XModel *model = obj->models[modelIndex];
		int remaining = model->numRootBones;
		while (remaining)
		{
			float *trans = mat->trans;
			mat->quat[0] = 0.0f;
			mat->quat[1] = 0.0f;
			mat->quat[2] = 0.0f;
			mat->quat[3] = 1.0f;
			Vec3Set(trans, 0.0f, 0.0f, 0.0f);
			--remaining;
			++mat;
			++boneIndex;
		}
		const short *quats = model->quats;
		remaining = model->numBones - model->numRootBones;
		while (remaining)
		{
			float *trans = mat->trans;
			if (partBits[boneIndex >> 5] & (0x80000000u >> (boneIndex & 31)))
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

static void DObjGetBaseControlAndDuplicatePartBits(
	const DObj_s *obj,
	const int partBits[4],
	const int ignorePartBits[4],
	const int *savedDuplicatePartBits,
	int calcPartBits[4],
	int controlPartBits[4])
{
	int i;
	for (i = 0; i < 4; ++i)
	{
		controlPartBits[i] = 0;
		calcPartBits[i] = ~(savedDuplicatePartBits[i] | ignorePartBits[i]);
	}
}

void DObjCalcBaseSkel(const DObj_s *obj, DObjAnimMat *mat, int partBits[4])
{
	DSkel skel;
	int ignorePartBits[4];
	int calcPartBits[4];
	int controlPartBits[4];
	const int *savedDuplicatePartBits;
	const byte *pos;
	XModel **models;
	const byte *modelParents;
	int numModels;
	int j;
	unsigned int boneIndex;
	XModel *model;
	unsigned int modelParent;
	int i;
	const byte *duplicateParts;

#line 526 "C:\\trees\\cod3\\cod3src\\src\\xanim\\dobj_skel.cpp"
	iassert(obj);
	iassert(mat);
	skel.mat = mat;
	skel.timeStamp = 0;
	for (i = 0; i < 4; ++i)
	{
		skel.partBits.anim[i] = skel.partBits.skel[i] = partBits[i];
		skel.partBits.control[i] = 0;
		ignorePartBits[i] = ~partBits[i];
	}
	DObjCalcBaseAnim(obj, mat, partBits);
#line 541
	iassert(obj->duplicateParts);
	savedDuplicatePartBits = (const int *)SL_ConvertToStringOfSize(obj->duplicateParts, obj->duplicatePartsSize);
	duplicateParts = (const byte *)(savedDuplicatePartBits + 4);
	DObjGetBaseControlAndDuplicatePartBits(obj, partBits, ignorePartBits, savedDuplicatePartBits, calcPartBits, controlPartBits);

	numModels = obj->numModels;
	pos = duplicateParts;
	models = obj->models;
	modelParents = (const byte *)(&models[numModels]);
	for (boneIndex = 0, j = 0; j < numModels; ++j, boneIndex += model->numBones)
	{
		model = models[j];
		modelParent = modelParents[j];
		pos = CalcSkelDuplicateBones(model, &skel, boneIndex, pos);
		if (modelParent == 255)
			CalcSkelRootBonesNoParentOrDuplicate(model, &skel, boneIndex, calcPartBits);
		else
			CalcSkelRootBonesWithParent(model, &skel, boneIndex, modelParent, calcPartBits, controlPartBits);
		CalcSkelNonRootBones(model, &skel, boneIndex + model->numRootBones, calcPartBits, controlPartBits);
	}
}
