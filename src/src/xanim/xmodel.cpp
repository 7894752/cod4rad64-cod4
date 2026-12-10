#include <string.h>
#include <math.h>
#include <float.h>
#include "../../common/q_shared.h"
#include "../../common/con_channels.h"
#include "../universal/assertive.h"
#include "../universal/com_math.h"
#include "../universal/com_vector.h"
#include "../universal/com_memory.h"
#include "../qcommon/cm_tracebox.h"
#include "dobj.h"
#include "xmodel.h"
#include "../gfx_d3d/r_xsurface.h"
#include "../script/scr_memorytree.h"
#include "../script/scr_stringlist.h"

#define ASSET_TYPE_XMODEL_SURFS 3
#define ASSET_TYPE_XMODELPARTS 4
#define ASSET_TYPE_XMODEL 5

struct XModelSurfs;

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

struct XSurfaceCollisionAabb
{
	unsigned short mins[3];
	unsigned short maxs[3];
};

struct XSurfaceCollisionNode
{
	XSurfaceCollisionAabb aabb;
	unsigned short childBeginIndex;
	unsigned short childCount;
};

struct XSurfaceCollisionLeaf
{
	unsigned short triangleBeginIndex;
};

struct XSurfaceCollisionTree
{
	float trans[3];
	float scale[3];
	unsigned int nodeCount;
	XSurfaceCollisionNode *nodes;
	unsigned int leafCount;
	XSurfaceCollisionLeaf *leafs;
};

extern "C" const char *Hunk_SetDataForFile(int type, const char *name, void *data, void *(*alloc)(int));
extern "C" void *Hunk_FindDataForFile(int type, const char *name);
extern void DObjGetHidePartBits(const DObj_s *obj, unsigned int partBits[4]);
XModel *XModelPrecache(const char *name, void *(*alloc)(int), void *(*allocColl)(int));

inline void LocalConvertQuatToInverseMat(const DObjAnimMat *mat, float axis[4][3])
{
	float scaledQuat[3];
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;

#line 538 "c:\\trees\\cod3\\cod3src\\src\\xanim\\xanim_public.h"
	assertVec4NotNaN(mat->quat);
	iassert(!IS_NAN(mat->transWeight));
	Vec3Scale(mat->quat, mat->transWeight, scaledQuat);
	xx = scaledQuat[0] * mat->quat[0];
	xy = scaledQuat[0] * mat->quat[1];
	xz = scaledQuat[0] * mat->quat[2];
	xw = scaledQuat[0] * mat->quat[3];
	yy = scaledQuat[1] * mat->quat[1];
	yz = scaledQuat[1] * mat->quat[2];
	yw = scaledQuat[1] * mat->quat[3];
	zz = scaledQuat[2] * mat->quat[2];
	zw = scaledQuat[2] * mat->quat[3];
	axis[0][0] = 1.0f - (yy + zz);
	axis[0][1] = xy - zw;
	axis[0][2] = xz + yw;
	axis[1][0] = xy + zw;
	axis[1][1] = 1.0f - (xx + zz);
	axis[1][2] = yz - xw;
	axis[2][0] = xz - yw;
	axis[2][1] = yz + xw;
	axis[2][2] = 1.0f - (xx + yy);
	axis[3][0] = -(mat->trans[0] * axis[0][0] + mat->trans[1] * axis[1][0] + mat->trans[2] * axis[2][0]);
	axis[3][1] = -(mat->trans[0] * axis[0][1] + mat->trans[1] * axis[1][1] + mat->trans[2] * axis[2][1]);
	axis[3][2] = -(mat->trans[0] * axis[0][2] + mat->trans[1] * axis[1][2] + mat->trans[2] * axis[2][2]);
}

#line 46 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
int XModelBad(const XModel *model)
{
#line 49 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
	iassert(model);
	return model->bad;
}

void XModelPartsFree(XModelPartsLoad *modelParts)
{
#line 95 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
	iassert(modelParts);
	unsigned short *boneNames = modelParts->boneNames;
	const int numBones = modelParts->numBones;
	for (int i = 0; i < numBones; ++i)
		SL_RemoveRefToString(boneNames[i]);
}

XModelPartsLoad *XModelPartsFindData(const char *name)
{
	return (XModelPartsLoad *)Hunk_FindDataForFile(ASSET_TYPE_XMODELPARTS, name);
}

void XModelPartsSetData(const char *name, XModelPartsLoad *data, void *(*alloc)(int))
{
	Hunk_SetDataForFile(ASSET_TYPE_XMODELPARTS, name, data, alloc);
}

XModelSurfs *XModelSurfsFindData(const char *name)
{
	return (XModelSurfs *)Hunk_FindDataForFile(ASSET_TYPE_XMODEL_SURFS, name);
}

void XModelSurfsSetData(const char *name, XModelSurfs *data, void *(*alloc)(int))
{
	Hunk_SetDataForFile(ASSET_TYPE_XMODEL_SURFS, name, data, alloc);
}

/* Dead-code reconstruction (not original source): XModelFindData. Model file-cache lookup wrapper used
   by precache; inlined at call sites, leaving an unreferenced standalone copy. Its original name is
   not known. */
#line 151
XModel *XModelFindData(const char *name)
{
	return (XModel *)Hunk_FindDataForFile(ASSET_TYPE_XMODEL, name);
}

/* Dead-code reconstruction (not original source): XModelReplaceModel. Rejects a bad replacement,
   copies model data, and preserves the destination asset name; unreferenced standalone copy. Its
   original name is not known. */
#line 134
void XModelReplaceModel(XModel *model, const XModel *replacement)
{
	if (XModelBad(replacement))
		Com_Error(ERR_DROP, "Could not load replacement model.");
	const char *name = model->name;
	*model = *replacement;
	model->name = name;
}

/* Dead-code reconstruction (not original source): XModelPrecacheInternal. Private implementation
   shared with XModelPrecache; inlined into the public wrapper, leaving an unreferenced copy. Its
   original name is not known. */
#line 176
static XModel *XModelPrecacheInternal(const char *name, void *(*alloc)(int), void *(*allocColl)(int))
{
	XModel *model = XModelFindData(name);
	if (model)
		return model;
	model = XModelLoad(name, alloc, allocColl);
	if (model)
	{
		model->name = Hunk_SetDataForFile(ASSET_TYPE_XMODEL, name, model, alloc);
		return model;
	}
	return 0;
}

XModel *XModelPrecache(const char *name, void *(*alloc)(int), void *(*allocColl)(int))
{
	return XModelPrecacheInternal(name, alloc, allocColl);
}

unsigned short *XModelBoneNames(XModel *model)
{
	return model->boneNames;
}

float XModelGetRadius(const XModel *model)
{
	return model->radius;
}

void XModelGetBounds(const XModel *model, float mins[3], float maxs[3])
{
	Vec3Copy(model->mins, mins);
	Vec3Copy(model->maxs, maxs);
}

int XModelGetMemUsage(const XModel *model)
{
	return model->memUsage;
}

int XModelTraceLine(const XModel *model, trace_t *results, const float localStart[3], const float localEnd[3], int contentmask)
{
	TraceExtents extents;
	float delta[3];
	float hitpoint[3];
	int partIndex;
	unsigned int surfIndex;
	int triIndex;
	const XModelCollSurf_s *collSurf;
	const XModelCollTri_s *collTri;
	float endDist, startDist;
	float frac, hitFrac;
	float s, t;

	if (model->collLod < 0)
		return -1;
	partIndex = -1;
	Vec3Copy(localStart, extents.start);
	Vec3Copy(localEnd, extents.end);
	CM_CalcTraceExtents(&extents);
	Vec3Sub(extents.end, extents.start, delta);
	for (surfIndex = 0; surfIndex < (unsigned int)model->numCollSurfs; ++surfIndex)
	{
		collSurf = &model->collSurfs[surfIndex];
		if (!(collSurf->contents & contentmask))
			continue;
		if (CM_TraceBox(&extents, collSurf->mins, collSurf->maxs, results->fraction))
			continue;
		for (triIndex = 0; triIndex < collSurf->numCollTris; ++triIndex)
		{
			collTri = &collSurf->collTris[triIndex];
			endDist = Vec3Dot(extents.end, collTri->plane) - collTri->plane[3];
			if (endDist >= 0.0f)
				continue;
			startDist = Vec3Dot(extents.start, collTri->plane) - collTri->plane[3];
			if (startDist <= 0.0f)
				continue;
			frac = (startDist - 0.125f) / (startDist - endDist);
			frac = I_fmax(frac, 0.0f);
			if (frac >= results->fraction)
				continue;
			hitFrac = startDist / (startDist - endDist);
			Vec3Mad(extents.start, hitFrac, delta, hitpoint);
			s = Vec3Dot(hitpoint, collTri->svec) - collTri->svec[3];
			if (s < -0.001f || s > 1.001f)
				continue;
			t = Vec3Dot(hitpoint, collTri->tvec) - collTri->tvec[3];
			if (t < -0.001f || s + t > 1.001f)
				continue;
			partIndex = collSurf->boneIdx;
			results->fraction = frac;
			results->startsolid = false;
			results->allsolid = false;
#line 513 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
			sanityCheckWithFloat(results->fraction >= 0 && results->fraction <= 1.0f, results->fraction);
			results->surfaceFlags = collSurf->surfFlags;
			results->contents = collSurf->contents;
			Vec3Copy(collTri->plane, results->normal);
		}
	}
	return partIndex;
}

inline void LocalMatrixTransposeTransformVector(const float in[3], const float mat[3][3], float out[3])
{
	out[0] = in[0] * mat[0][0] + in[1] * mat[0][1] + in[2] * mat[0][2];
	out[1] = in[0] * mat[1][0] + in[1] * mat[1][1] + in[2] * mat[1][2];
	out[2] = in[0] * mat[2][0] + in[1] * mat[2][1] + in[2] * mat[2][2];
}

int XModelTraceLineAnimated(const DObj_s *obj, unsigned int modelIndex, int baseBoneIndex, trace_t *results, const DObjAnimMat *boneMtxList, float localStart[3], float localEnd[3], int contentmask)
{
	const XModel *model = obj->models[modelIndex];
	if (model->collLod < 0)
		return -1;

	TraceExtents extents;
	float delta[3];
	float baseInvMat[4][3];
	float boneMat[4][3];
	float transformMat[4][3];
	float tempStart[3];
	float tempEnd[3];
	int partIndex = -1;
	const DObjAnimMat *basePose = XModelGetBasePose(model);
	unsigned int hidePartBits[4];
	DObjGetHidePartBits(obj, hidePartBits);

	for (unsigned int surfIndex = 0; surfIndex < (unsigned int)model->numCollSurfs; ++surfIndex)
	{
		const XModelCollSurf_s *collSurf = &model->collSurfs[surfIndex];
		if (!(collSurf->contents & contentmask))
			continue;
		int boneIdx = collSurf->boneIdx;
		int boneIndex = boneIdx + baseBoneIndex;
		if (hidePartBits[boneIndex >> 5] & (0x80000000u >> (boneIndex & 31)))
			continue;

		const DObjAnimMat *boneMtx = &boneMtxList[boneIdx];
		const DObjAnimMat *baseMtx = &basePose[boneIdx];
		if (Vec4Compare(boneMtx->quat, baseMtx->quat) && Vec3Compare(boneMtx->trans, baseMtx->trans))
		{
			Vec3Copy(localStart, extents.start);
			Vec3Copy(localEnd, extents.end);
		}
		else
		{
			LocalConvertQuatToInverseMat(baseMtx, baseInvMat);
			LocalConvertQuatToMat(boneMtx, boneMat);
			Vec3Copy(boneMtx->trans, boneMat[3]);
			MatrixMultiply43(baseInvMat, boneMat, transformMat);
			Vec3Sub(localStart, transformMat[3], tempStart);
			Vec3Sub(localEnd, transformMat[3], tempEnd);
			LocalMatrixTransposeTransformVector(tempStart, transformMat, extents.start);
			LocalMatrixTransposeTransformVector(tempEnd, transformMat, extents.end);
		}
		CM_CalcTraceExtents(&extents);
		if (CM_TraceBox(&extents, collSurf->mins, collSurf->maxs, results->fraction))
			continue;
		Vec3Sub(extents.end, extents.start, delta);
		for (int triIndex = 0; triIndex < collSurf->numCollTris; ++triIndex)
		{
			const XModelCollTri_s *collTri = &collSurf->collTris[triIndex];
			float endDist = Vec3Dot(extents.end, collTri->plane) - collTri->plane[3];
			if (endDist >= 0.0f)
				continue;
			float startDist = Vec3Dot(extents.start, collTri->plane) - collTri->plane[3];
			if (startDist <= 0.0f)
				continue;
			float frac = (startDist - 0.125f) / (startDist - endDist);
			frac = I_fmax(frac, 0.0f);
			if (frac >= results->fraction)
				continue;
			float hitFrac = startDist / (startDist - endDist);
			float hitpoint[3];
			Vec3Mad(extents.start, hitFrac, delta, hitpoint);
			float s = Vec3Dot(hitpoint, collTri->svec) - collTri->svec[3];
			if (s < -0.001f || s > 1.001f)
				continue;
			float t = Vec3Dot(hitpoint, collTri->tvec) - collTri->tvec[3];
			if (t < -0.001f || s + t > 1.001f)
				continue;
			partIndex = collSurf->boneIdx;
			results->fraction = frac;
			results->startsolid = false;
			results->allsolid = false;
#line 755 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
			sanityCheckWithFloat(results->fraction >= 0 && results->fraction <= 1.0f, results->fraction);
			results->surfaceFlags = collSurf->surfFlags;
			results->contents = collSurf->contents;
			Vec3Copy(collTri->plane, results->normal);
		}
	}
	return partIndex;
}

void XModelTraceLineAnimatedPartBits(const DObj_s *obj, unsigned int modelIndex, int baseBoneIndex, int contentmask, int partBits[4])
{
	unsigned int hidePartBits[4];
	const XModel *model = obj->models[modelIndex];
	if (model->collLod < 0)
		return;
	DObjGetHidePartBits(obj, hidePartBits);
	for (unsigned int surfIndex = 0; surfIndex < (unsigned int)model->numCollSurfs; ++surfIndex)
	{
		const XModelCollSurf_s *collSurf = &model->collSurfs[surfIndex];
		if (collSurf->contents & contentmask)
		{
			int boneIndex = collSurf->boneIdx + baseBoneIndex;
			if (!(hidePartBits[boneIndex >> 5] & (0x80000000u >> (boneIndex & 31))))
				partBits[boneIndex >> 5] |= 0x80000000u >> (boneIndex & 31);
		}
	}
}


#define Prefetch(addr) ((void)0)

template<typename T>
static void PrefetchArray(const T *mem, unsigned int elementCount)
{
#line 897 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
	iassert(elementCount);
	const unsigned char *cur = (const unsigned char *)mem;
	const unsigned char *end = (const unsigned char *)(mem + elementCount);
	for (; cur < end; cur += 128)
		Prefetch(cur);
}

struct XSurfaceVisitQueueItem
{
	unsigned int begin;
	unsigned int count;
};

struct XSurfaceVisitTrianglesInAabb_Locals
{
	int mins[3];
	int maxs[3];
	const XSurfaceCollisionTree *tree;
	const unsigned short *triIndices;
	const GfxPackedVertex *verts;
	bool (*visitorFunc)(void *, const GfxPackedVertex **, const GfxPackedVertex **);
	void *visitorContext;
	unsigned int nodeQueueBegin;
	unsigned int nodeQueueEnd;
	unsigned int leafQueueBegin;
	unsigned int leafQueueEnd;
	unsigned int triQueueBegin;
	unsigned int triQueueEnd;
	unsigned int vertQueueBegin;
	unsigned int vertQueueEnd;
	XSurfaceVisitQueueItem nodeQueue[64];
	XSurfaceVisitQueueItem leafQueue[4];
	XSurfaceVisitQueueItem triQueue[4];
	unsigned short vertQueue[4][3];
};

static void XSurfaceVisitTrianglesInAabb_ConvertAabb(const XSurfaceCollisionTree *tree, const float mins[3], const float maxs[3], int minsOut[3], int maxsOut[3])
{
	float tempMins[3];
	float tempMaxs[3];
	float scaledMins[3];
	float scaledMaxs[3];

	Vec3Add(mins, tree->trans, tempMins);
	Vec3Add(maxs, tree->trans, tempMaxs);
	Vec3Mul(tree->scale, tempMins, scaledMins);
	Vec3Mul(tree->scale, tempMaxs, scaledMaxs);
	minsOut[0] = (int)ClampFloat(scaledMins[0] - 0.5f, -1000000.0f, 1000000.0f);
	minsOut[1] = (int)ClampFloat(scaledMins[1] - 0.5f, -1000000.0f, 1000000.0f);
	minsOut[2] = (int)ClampFloat(scaledMins[2] - 0.5f, -1000000.0f, 1000000.0f);
	maxsOut[0] = (int)ClampFloat(scaledMaxs[0] + 0.5f, -1000000.0f, 1000000.0f);
	maxsOut[1] = (int)ClampFloat(scaledMaxs[1] + 0.5f, -1000000.0f, 1000000.0f);
	maxsOut[2] = (int)ClampFloat(scaledMaxs[2] + 0.5f, -1000000.0f, 1000000.0f);
}

static bool XSurfaceVisitTrianglesInAabb_ProcessVertices(XSurfaceVisitTrianglesInAabb_Locals &locals)
{
	const GfxPackedVertex *verts[3];
	const GfxPackedVertex *vertsBase = locals.verts;
	for (unsigned int i = 0; i != 3; ++i)
		verts[i] = &vertsBase[locals.vertQueue[locals.vertQueueBegin][i]];
	locals.vertQueueBegin = (locals.vertQueueBegin + 1) & 3;
	return locals.visitorFunc(locals.visitorContext, verts, verts);
}


static bool XSurfaceVisitTrianglesInAabb_ProcessTriangles(XSurfaceVisitTrianglesInAabb_Locals &locals)
{
	unsigned int triBegin = locals.triQueue[locals.triQueueBegin].begin;
	unsigned int triCount = locals.triQueue[locals.triQueueBegin].count;
	locals.triQueueBegin = (locals.triQueueBegin + 1) & 3;
	const unsigned short *triIndices = &locals.triIndices[triBegin * 3];
	for (unsigned int triIndex = 0; triIndex != triCount; ++triIndex)
	{
		for (unsigned int i = 0; i != 3; ++i)
		{
			unsigned int vertIndex = *triIndices++;
			PrefetchArray(&locals.verts[vertIndex], 1);
			locals.vertQueue[locals.vertQueueEnd][i] = (unsigned short)vertIndex;
		}
		locals.vertQueueEnd = (locals.vertQueueEnd + 1) & 3;
		if (locals.vertQueueBegin == locals.vertQueueEnd)
		{
			if (!XSurfaceVisitTrianglesInAabb_ProcessVertices(locals))
				return false;
		}
	}
	return true;
}

static bool XSurfaceVisitTrianglesInAabb_ProcessLeaf(XSurfaceVisitTrianglesInAabb_Locals &locals)
{
	unsigned int leafBegin = locals.leafQueue[locals.leafQueueBegin].begin;
	unsigned int leafEnd = leafBegin + locals.leafQueue[locals.leafQueueBegin].count;
	locals.leafQueueBegin = (locals.leafQueueBegin + 1) & 3;
	for (unsigned int leafIndex = leafBegin; leafIndex != leafEnd; ++leafIndex)
	{
		const XSurfaceCollisionLeaf *leaf = &locals.tree->leafs[leafIndex];
		unsigned int triBegin;
		unsigned int triCount;
		if (leaf->triangleBeginIndex >= 0x8000)
		{
			triBegin = leaf->triangleBeginIndex - 0x8000;
			triCount = 2;
		}
		else
		{
			triBegin = leaf->triangleBeginIndex;
			triCount = 1;
		}
		PrefetchArray(&locals.triIndices[triBegin * 3], triCount * 3);
		locals.triQueue[locals.triQueueEnd].begin = triBegin;
		locals.triQueue[locals.triQueueEnd].count = triCount;
		locals.triQueueEnd = (locals.triQueueEnd + 1) & 3;
		if (locals.triQueueBegin == locals.triQueueEnd)
		{
			if (!XSurfaceVisitTrianglesInAabb_ProcessTriangles(locals))
				return false;
		}
	}
	return true;
}

static bool XSurfaceVisitTrianglesInAabb_ProcessNode(XSurfaceVisitTrianglesInAabb_Locals &locals)
{
	unsigned int nodeBegin = locals.nodeQueue[locals.nodeQueueBegin].begin;
	unsigned int nodeEnd = nodeBegin + locals.nodeQueue[locals.nodeQueueBegin].count;
	locals.nodeQueueBegin = (locals.nodeQueueBegin + 1) & 63;
	for (unsigned int nodeIndex = nodeBegin; nodeIndex != nodeEnd; ++nodeIndex)
	{
		const XSurfaceCollisionNode *node = &locals.tree->nodes[nodeIndex];
		if (locals.maxs[0] >= node->aabb.mins[0] && locals.mins[0] <= node->aabb.maxs[0] &&
			locals.maxs[1] >= node->aabb.mins[1] && locals.mins[1] <= node->aabb.maxs[1] &&
			locals.maxs[2] >= node->aabb.mins[2] && locals.mins[2] <= node->aabb.maxs[2])
		{
			unsigned int childCount = node->childCount;
			unsigned int childBeginIndex = node->childBeginIndex;
			if (childCount >= 0x8000)
			{
				childCount -= 0x8000;
				PrefetchArray(&locals.tree->leafs[childBeginIndex], childCount);
				locals.leafQueue[locals.leafQueueEnd].begin = childBeginIndex;
				locals.leafQueue[locals.leafQueueEnd].count = childCount;
				locals.leafQueueEnd = (locals.leafQueueEnd + 1) & 3;
				if (locals.leafQueueBegin == locals.leafQueueEnd)
				{
					if (!XSurfaceVisitTrianglesInAabb_ProcessLeaf(locals))
						return false;
				}
			}
			else
			{
				PrefetchArray(&locals.tree->nodes[childBeginIndex], childCount);
				locals.nodeQueue[locals.nodeQueueEnd].begin = childBeginIndex;
				locals.nodeQueue[locals.nodeQueueEnd].count = childCount;
				locals.nodeQueueEnd = (locals.nodeQueueEnd + 1) & 63;
#line 1093 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
				iassert(locals.nodeQueueBegin != locals.nodeQueueEnd);
			}
		}
	}
	return true;
}

bool XSurfaceVisitTrianglesInAabb(const XSurface *surface, unsigned int vertListIndex, const float aabbMins[3], const float aabbMaxs[3], bool (*visitorFunc)(void *, const GfxPackedVertex **, const GfxPackedVertex **), void *visitorContext)
{
	XSurfaceVisitTrianglesInAabb_Locals locals;
#line 1107 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
	iassert(!surface->deformed);
#line 1109
	assertWithInt(vertListIndex >= 0 && vertListIndex < surface->vertListCount, vertListIndex);
	locals.tree = surface->vertList[vertListIndex].collisionTree;
#line 1112
	iassert(locals.tree);
	locals.visitorFunc = visitorFunc;
	locals.visitorContext = visitorContext;
	locals.triIndices = surface->triIndices;
	locals.verts = surface->verts0;
	XSurfaceVisitTrianglesInAabb_ConvertAabb(locals.tree, aabbMins, aabbMaxs, locals.mins, locals.maxs);
	locals.nodeQueue[0].begin = 0;
	locals.nodeQueue[0].count = 1;
	locals.nodeQueueBegin = 0;
	locals.nodeQueueEnd = 1;
	locals.leafQueueBegin = 0;
	locals.leafQueueEnd = 0;
	locals.triQueueBegin = 0;
	locals.triQueueEnd = 0;
	locals.vertQueueBegin = 0;
	locals.vertQueueEnd = 0;
	do
	{
		if (!XSurfaceVisitTrianglesInAabb_ProcessNode(locals))
			return false;
	}
	while (locals.nodeQueueBegin != locals.nodeQueueEnd);
	while (locals.leafQueueBegin != locals.leafQueueEnd)
	{
		if (!XSurfaceVisitTrianglesInAabb_ProcessLeaf(locals))
			return false;
	}
	while (locals.triQueueBegin != locals.triQueueEnd)
	{
		if (!XSurfaceVisitTrianglesInAabb_ProcessTriangles(locals))
			return false;
	}
	while (locals.vertQueueBegin != locals.vertQueueEnd)
	{
		if (!XSurfaceVisitTrianglesInAabb_ProcessVertices(locals))
			return false;
	}
	return true;
}

/*
=============
XModelGetBoneIndex
=============
*/
int XModelGetBoneIndex(
	const XModel *model,
	unsigned int name,
	unsigned int offset,
	unsigned char *index)
{
#line 1198 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
	iassert(index);
	const unsigned short *boneNames = model->boneNames;
	const unsigned int numBones = model->numBones;
#line 1203 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
	iassert(numBones < DOBJ_MAX_PARTS);
	for (unsigned int localBoneIndex = 0;
	     localBoneIndex < numBones;
	     ++localBoneIndex)
	{
		if (name == boneNames[localBoneIndex])
		{
			*index = localBoneIndex + offset;
#line 1210 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel.cpp"
			iassert(*index == offset + localBoneIndex);
			return 1;
		}
	}
	return 0;
}

void XModelDumpInfo()
{
	Com_PrintError(CON_CHANNEL_ERROR, "Could not dump model info.  Not implemented for this platform.\n");
}


struct XModelDefault
{
	unsigned short boneNames[1];
	unsigned char parentList[1];
	XModelPartsLoad modelParts;
	XBoneInfo boneInfo;
	unsigned char partClassification[1];
	unsigned short surfNames[1];
	const char *defaultMaterialName;
};

int marker_xmodel;
XModelDefault g_default;
