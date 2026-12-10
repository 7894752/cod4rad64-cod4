#line 1 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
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
#include "dobj_skel_inlines.h"
#include "../universal/surfaceflags.h"
void QuatMultiply(const float *in1, const float *in2, float *out);
char *I_strlwr(char *s);

/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/


#define XMODEL_VERSION 25


extern "C" int FS_ReadFile(const char *, void **);
extern "C" void FS_FreeFile(void *buffer);
static int XModelSurfsPrecache(
	XModel *model, const char *name, void *(*alloc)(int),
	short numSurfs, const char *modelName, XModelSurfs *outSurfs);

#line 39
#include "../universal/consumedata.h"

extern PhysPreset *PhysPresetPrecache( const char *name, void *(*alloc)(int) );

/*
=============
XModel_LoadPhysPreset
=============
*/
PhysPreset *XModel_LoadPhysPreset( const char *name, void *(*alloc)(int) )
{
#line 37 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	assert( name );
	return PhysPresetPrecache( name, alloc );
}
/*
=============
ConsumeQuatNoSwap
=============
*/
static void ConsumeQuatNoSwap(const byte **position, short *quaternion)
{
	quaternion[0] = ConsumeShort(position);
	quaternion[1] = ConsumeShort(position);
	quaternion[2] = ConsumeShort(position);
	int iQ[4];
	iQ[0] = quaternion[0];
	iQ[1] = quaternion[1];
	iQ[2] = quaternion[2];
	int t = 32767 * 32767 - iQ[2] * iQ[2] - iQ[1] * iQ[1] - iQ[0] * iQ[0];
	if (t > 0)
		iQ[3] = (int)floorf(sqrt((float)t) + 0.5f);
	else
		iQ[3] = 0;
#line 60 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	iassert(iQ[3] == (short)iQ[3]);
	quaternion[3] = (short)iQ[3];
}
/*
=============
XModelCalcBasePose
=============
*/
static void XModelCalcBasePose(XModelPartsLoad *parts)
{
	float tempQuat[4];
	unsigned char *parentList = parts->parentList;
	const int numBones = parts->numBones;
	short *quats = parts->quats;
	float *trans = parts->trans;
	DObjAnimMat *quatTrans = parts->baseMat;
	int remaining;

	for (remaining = parts->numRootBones; remaining; --remaining, ++quatTrans)
	{
		Vec3Set(quatTrans->quat, 0.0f, 0.0f, 0.0f);
		quatTrans->quat[3] = 1.0f;
		Vec3Set(quatTrans->trans, 0.0f, 0.0f, 0.0f);
		quatTrans->transWeight = 2.0f;
	}

	for (remaining = numBones - parts->numRootBones; remaining;
	     --remaining, quats += 4, trans += 3, ++quatTrans, ++parentList)
	{
		tempQuat[0] = quats[0] * (1.0f / 32767.0f);
		tempQuat[1] = quats[1] * (1.0f / 32767.0f);
		tempQuat[2] = quats[2] * (1.0f / 32767.0f);
		tempQuat[3] = quats[3] * (1.0f / 32767.0f);
		QuatMultiply(tempQuat, (quatTrans - *parentList)->quat, quatTrans->quat);

		SkelSetQuatWeight(quatTrans);

		LocalMatrixTransformVectorQuatTrans(
		    trans, quatTrans - *parentList, quatTrans->trans);
	}
}
/*
=============
XModelPartsLoadFile
=============
*/
static XModelPartsLoad *XModelPartsLoadFile(
	XModel *model, const char *name, void *(*alloc)(int))
{
	char filename[MAX_QPATH];
	unsigned char *buf;
	if (Com_sprintf(filename, sizeof(filename), "xmodelparts/%s", name) < 0)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: filename '%s' too long\n", filename);
		return 0;
	}

	const int fileSize = FS_ReadFile(filename, (void **)(&buf));
	if (fileSize < 0)
	{
#line 144 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(!buf);
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodelparts '%s' not found\n", name);
		return 0;
	}
	if (!fileSize)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodelparts '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return 0;
	}
#line 156 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	iassert(buf);

	const byte *pos = buf;
	const short version = ConsumeShort(&pos);
	if (version != XMODEL_VERSION)
	{
		FS_FreeFile(buf);
		Com_PrintError(
		    CON_CHANNEL_ANIM, "ERROR: xmodelparts '%s' out of date (version %d, expecting %d).\n",
		    name, version, XMODEL_VERSION);
		return 0;
	}

	int i;
	const short numChildBones = ConsumeShort(&pos);
	const int numRootBones = ConsumeShort(&pos);
	const int numBones = numRootBones + numChildBones;
	unsigned short *boneNames = (unsigned short *)alloc(2 * numBones);
	model->memUsage += 2 * numBones;
	if (numBones >= DOBJ_MAX_PARTS)
	{
		FS_FreeFile(buf);
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodel '%s' has more than %d bones\n", name, DOBJ_MAX_PARTS - 1);
		return 0;
	}

	const int parentListBytes = numChildBones * sizeof(unsigned char);
	unsigned char *parentList = parentListBytes
	                                ? (unsigned char *)alloc(parentListBytes)
	                                : 0;
	model->memUsage += parentListBytes;
	XModelPartsLoad *modelParts = (XModelPartsLoad *)alloc(sizeof(XModelPartsLoad));
	model->memUsage += sizeof(XModelPartsLoad);
	modelParts->parentList = parentList;
	modelParts->boneNames = boneNames;
	int allocationSize = sizeof(DObjAnimMat) * numBones;
	modelParts->baseMat = (DObjAnimMat *)alloc(allocationSize);
	model->memUsage += allocationSize;
	if (numChildBones)
	{
		modelParts->quats = (short *)alloc(4 * sizeof(short) * numChildBones);
		model->memUsage += 4 * sizeof(short) * numChildBones;
		allocationSize = 4 * sizeof(float) * numChildBones;
		modelParts->trans = (float *)alloc(allocationSize);
		model->memUsage += allocationSize;
	}
	else
	{
		modelParts->quats = 0;
		modelParts->trans = 0;
	}
	modelParts->partClassification = (unsigned char *)alloc(numBones);
	model->memUsage += numBones;
	modelParts->numBones = (unsigned char)numBones;
#line 219 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	iassert(modelParts->numBones == numBones);
	modelParts->numRootBones = (unsigned char)numRootBones;
#line 222 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	iassert(modelParts->numRootBones == numRootBones);

	short *quats = modelParts->quats;
	float *trans = modelParts->trans;
	for (i = numRootBones; i < numBones; ++i)
	{
		const int index = *pos++;
#line 232 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(index >= 0);
#line 233 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(index < i);
		*parentList = (unsigned char)(i - index);
#line 235 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(i - index == *parentList);
		trans[0] = ConsumeFloat(&pos);
		trans[1] = ConsumeFloat(&pos);
		trans[2] = ConsumeFloat(&pos);
		ConsumeQuatNoSwap(&pos, quats);
		quats += 4;
		trans += 3;
		++parentList;
	}
	for (i = 0; i < numBones; ++i)
	{
		const char *boneName = (const char *)pos;
		const int length = strlen(boneName) + 1;
		boneNames[i] = (unsigned short)SL_GetStringOfSize(boneName, 0, length, MT_TYPE_MODEL_PART);
		pos += length;
	}
	memcpy(modelParts->partClassification, pos, numBones);
	pos += numBones;
	const bool useBones = *pos++ != 0;
	FS_FreeFile(buf);
	XModelCalcBasePose(modelParts);
	if (!useBones)
		memset(modelParts->trans, 0, 4 * sizeof(float) * numChildBones);
	return modelParts;
}
/*
=============
XModelLoadConfigFile
=============
*/
static bool XModelLoadConfigFile(const char *name, const byte **pos, XModelConfig *config)
{
	const short version = ConsumeShort(pos);
	if (version != XMODEL_VERSION)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodel '%s' out of date (version %d, expecting %d).\n",
		               name, version, XMODEL_VERSION);
		return false;
	}
	config->flags = **pos;
	++*pos;
	config->mins[0] = ConsumeFloat(pos);
	config->mins[1] = ConsumeFloat(pos);
	config->mins[2] = ConsumeFloat(pos);
	config->maxs[0] = ConsumeFloat(pos);
	config->maxs[1] = ConsumeFloat(pos);
	config->maxs[2] = ConsumeFloat(pos);
	strcpy(config->physicsPresetFilename, (const char *)(*pos));
	*pos += strlen((const char *)(*pos)) + 1;
	for (int lod = 0; lod < MAX_LODS; ++lod)
	{
		config->entries[lod].dist = ConsumeFloat(pos);
		strcpy(config->entries[lod].filename, (const char *)(*pos));
		*pos += strlen((const char *)(*pos)) + 1;
	}
	config->collLod = ConsumeLong(pos);
	return true;
}
/*
=============
XModelLoadCollData
=============
*/
static void XModelLoadCollData(
	const byte **pos, XModel *model, void *(*alloc)(int), const char *name)
{
#line 319 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	iassert(!model->contents);
	float plane[4], svec[4], tvec[4];
	model->numCollSurfs = ConsumeLong(pos);
	if (!model->numCollSurfs)
	{
#line 323 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(!model->collSurfs);
		return;
	}
	model->collSurfs = (XModelCollSurf_s *)alloc(sizeof(XModelCollSurf_s) * model->numCollSurfs);
	for (int surfIndex = 0; surfIndex < model->numCollSurfs; ++surfIndex)
	{
		XModelCollSurf_s *surf = &model->collSurfs[surfIndex];
		const int numCollTris = ConsumeLong(pos);
#line 334 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(numCollTris);
		surf->numCollTris = numCollTris;
		surf->collTris = (XModelCollTri_s *)alloc(sizeof(XModelCollTri_s) * numCollTris);
		for (int triIndex = 0; triIndex < numCollTris; ++triIndex)
		{
			plane[0] = ConsumeFloat(pos);
			plane[1] = ConsumeFloat(pos);
			plane[2] = ConsumeFloat(pos);
			plane[3] = ConsumeFloat(pos);
#line 348 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
			assertWithString( I_fabs( Vec3Length( plane ) - 1.0f ) < 0.01f, name );
			svec[0] = ConsumeFloat(pos);
			svec[1] = ConsumeFloat(pos);
			svec[2] = ConsumeFloat(pos);
			svec[3] = ConsumeFloat(pos);
			tvec[0] = ConsumeFloat(pos);
			tvec[1] = ConsumeFloat(pos);
			tvec[2] = ConsumeFloat(pos);
			tvec[3] = ConsumeFloat(pos);
			XModelCollTri_s *tri = &surf->collTris[triIndex];
			Vec4Copy(plane, tri->plane);
			Vec4Copy(svec, tri->svec);
			Vec4Copy(tvec, tri->tvec);
		}
		surf->mins[0] = ConsumeFloat(pos) - 0.001f;
		surf->mins[1] = ConsumeFloat(pos) - 0.001f;
		surf->mins[2] = ConsumeFloat(pos) - 0.001f;
		surf->maxs[0] = ConsumeFloat(pos) + 0.001f;
		surf->maxs[1] = ConsumeFloat(pos) + 0.001f;
		surf->maxs[2] = ConsumeFloat(pos) + 0.001f;
		surf->boneIdx = ConsumeLong(pos);
		surf->contents = ConsumeLong(pos) & ~(CONTENTS_TRANSLUCENT | CONTENTS_NONCOLLIDING);
#line 379 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(!surf->contents || (surf->boneIdx >= 0));
		surf->surfFlags = ConsumeLong(pos);
		model->contents |= surf->contents;
	}
}
#line 1220
/*
=============
XModelPartsPrecache
=============
*/
static XModelPartsLoad *XModelPartsPrecache(XModel *model, const char *name, void *(*alloc)(int))
{
	XModelPartsLoad *parts = XModelPartsFindData(name);
	if (parts)
		return parts;
	parts = XModelPartsLoadFile(model, name, alloc);
	if (!parts)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: Cannot find xmodelparts '%s'.\n", name);
		return 0;
	}
	XModelPartsSetData(name, parts, alloc);
	return parts;
}
/*
=============
XModelCopyXModelParts
=============
*/
void XModelCopyXModelParts(const XModelPartsLoad *modelParts, XModel *model)
{
	model->numBones = modelParts->numBones;
	model->numRootBones = modelParts->numRootBones;
	model->boneNames = modelParts->boneNames;
	model->parentList = modelParts->parentList;
	model->quats = modelParts->quats;
	model->trans = modelParts->trans;
	model->partClassification = modelParts->partClassification;
	model->baseMat = modelParts->baseMat;
}

static bool XModelAllowLoadMesh();
void R_GetXModelBounds( XModel *model, const float axis[3][3], float mins[3], float maxs[3] );

/*
=============
XModelLoadFile
=============
*/
static XModel *XModelLoadFile(const char *name, void *(*alloc)(int), void *(*allocColl)(int))
{
	int i;
	char path[MAX_QPATH];
	char materialName[256];
	void *buf;
	XModelConfig config;
	XModelSurfs loadedSurfs;
	float axis[3][3];

	if (Com_IsLegacyXModelName(name))
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: Remove xmodel prefix from model name '%s'\n", name);
		return 0;
	}
	if (Com_sprintf(path, sizeof(path), "xmodel/%s", name) < 0)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: filename '%s' too long\n", path);
		return 0;
	}

	const int length = FS_ReadFile(path, &buf);
	if (length < 0)
	{
#line 478
		iassert(!buf);
		if (strstr(name, "shadow"))
			return 0;
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodel '%s' not found\n", name);
		return 0;
	}
	if (!length)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodel '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return 0;
	}
	const byte *pos = (unsigned char *)buf;
	if (!XModelLoadConfigFile(name, &pos, &config))
	{
		FS_FreeFile(buf);
		return 0;
	}

	XModel *model = (XModel *)alloc(sizeof(XModel));
	model->memUsage = sizeof(XModel);
	XModelLoadCollData(&pos, model, allocColl, name);
	model->numLods = 0;
	const byte *surfaceNames = pos;
	int numsurfs = 0;
	for (i = 0; i < MAX_LODS; ++i)
	{
		XModelLodInfo *info = &model->lodInfo[i];
		if (config.entries[i].filename[0])
		{
#line 518
			iassert(i == model->numLods);
			++model->numLods;
			info->numsurfs = (unsigned short)ConsumeShort(&pos);
			numsurfs += info->numsurfs;
			for (int surface = 0; surface < info->numsurfs; ++surface)
			{
				const char *surfaceName = (const char *)pos;
				pos += strlen(surfaceName) + 1;
			}
		}
		info->dist = config.entries[i].dist != 0.0f ? config.entries[i].dist : 1000000.0f;
	}
#line 533
	iassert(model->numLods);
	XModelPartsLoad *parts = XModelPartsPrecache(model, config.entries[0].filename, alloc);
	if (!parts)
	{
		FS_FreeFile(buf);
		return 0;
	}
	XModelCopyXModelParts(parts, model);
	const int numBones = model->numBones;
	XBoneInfo *boneInfos = (XBoneInfo *)alloc(sizeof(XBoneInfo) * numBones);
	model->memUsage += sizeof(XBoneInfo) * numBones;
	for (int bone = 0; bone < numBones; ++bone)
	{
		XBoneInfo *info = &boneInfos[bone];
		info->bounds[0][0] = ConsumeFloat(&pos);
		info->bounds[0][1] = ConsumeFloat(&pos);
		info->bounds[0][2] = ConsumeFloat(&pos);
		float *maxs = info->bounds[1];
		maxs[0] = ConsumeFloat(&pos);
		maxs[1] = ConsumeFloat(&pos);
		maxs[2] = ConsumeFloat(&pos);
		float *offset = info->offset;
		Vec3Avg(info->bounds[0], maxs, offset);
		float diff[3];
		Vec3Sub(info->bounds[1], offset, diff);
		info->radiusSquared = diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2];
	}
	model->boneInfo = boneInfos;
	model->lodRampType = XMODEL_LOD_RAMP_RIGID;
	pos = surfaceNames;
	if (XModelAllowLoadMesh())
	{
#line 579
		iassert(config.entries[0].filename[0]);
		model->numsurfs = (unsigned char)numsurfs;
#line 582
		iassert(model->numsurfs == numsurfs);
		model->surfs = (XSurface *)alloc(sizeof(XSurface) * numsurfs);
		model->materialHandles = (Material **)alloc(sizeof(Material *) * numsurfs);
		int surfIndex = 0;
		for (i = 0; i < MAX_LODS; ++i)
		{
			XModelLodInfo *modelLodInfo = &model->lodInfo[i];
			if (!config.entries[i].filename[0])
				continue;
			pos += sizeof(unsigned short);
			if (!XModelSurfsPrecache(model, config.entries[i].filename, alloc,
			                         modelLodInfo->numsurfs, name, &loadedSurfs))
			{
				FS_FreeFile(buf);
				return 0;
			}
			memcpy(modelLodInfo->partBits, loadedSurfs.partBits, sizeof(modelLodInfo->partBits));
			modelLodInfo->surfIndex = (unsigned short)surfIndex;
#line 611
			iassert(modelLodInfo->surfIndex == surfIndex);
			for (int surface = 0; surface < modelLodInfo->numsurfs; ++surface)
			{
				const char *material = (const char *)pos;
				pos += strlen(material) + 1;
				if (!strcmp(material, "$default"))
					material = "$default3d";
				I_strncpyz(materialName, material, sizeof(materialName));
				I_strlwr(materialName);
				int len = strlen(materialName) + 1;
				model->materialHandles[surfIndex] = (Material *)alloc(len);
				strcpy((char *)model->materialHandles[surfIndex], materialName);
				if (loadedSurfs.surfs[surface].deformed)
					model->lodRampType = XMODEL_LOD_RAMP_SKINNED;
				memcpy(&model->surfs[surfIndex], &loadedSurfs.surfs[surface], sizeof(XSurface));
				++surfIndex;
			}
		}
#line 667
		iassert(surfIndex == numsurfs);
		Vec3Set(axis[0], 1.0f, 0.0f, 0.0f);
		Vec3Set(axis[1], 0.0f, 1.0f, 0.0f);
		Vec3Set(axis[2], 0.0f, 0.0f, 1.0f);
		R_GetXModelBounds(model, axis, model->mins, model->maxs);
	}
	FS_FreeFile(buf);
#line 684
	iassert(config.maxs[0] >= 0.0f);
	model->radius = config.maxs[0];
	model->collLod = (short)config.collLod;
#line 689
	iassert(model->collLod < model->numLods);
	model->flags = config.flags;
	model->physPreset = 0;
	model->physGeoms = 0;
	return model;
}
/*
=============
XModelAllowLoadMesh
=============
*/
static bool XModelAllowLoadMesh()
{
	return true;
}
/*
=============
XModelReadSurfaces
=============
*/
void XModelReadSurface(XModel *, const unsigned char **, void *(*)(int), XSurface *);

static void XModelReadSurfaces(XModel *model, const char *name, XModelSurfs *surfaces, int modelPartBits[4], int surfCount, const byte **pos, void *(*alloc)(int))
{
	XSurface *surfs = surfaces->surfs;
#line 720 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	iassert(surfs);
	iassert(modelPartBits);
	iassert(surfCount > 0);
	iassert(pos);
	iassert(*pos);
	for (int i = 0; i < surfCount; ++i)
	{
		XSurface *surface = &surfs[i];
		XModelReadSurface(model, pos, alloc, surface);
		modelPartBits[0] |= surface->partBits[0];
		modelPartBits[1] |= surface->partBits[1];
		modelPartBits[2] |= surface->partBits[2];
		modelPartBits[3] |= surface->partBits[3];
	}
}
/*
=============
R_XModelSurfsLoadFile
=============
*/
static XModelSurfs *R_XModelSurfsLoadFile(
	XModel *model, const char *name, void *(*alloc)(int),
	short modelNumSurfs, const char *modelName)
{
	const byte *pos;
	char filename[MAX_QPATH];
	unsigned char *buf;
	if (Com_sprintf(filename, sizeof(filename), "xmodelsurfs/%s", name) < 0)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: filename '%s' too long\n", filename);
		return 0;
	}
	const int fileSize = FS_ReadFile(filename, (void **)(&buf));
	if (fileSize < 0)
	{
#line 835 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		assert(!buf);
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodelsurf '%s' not found\n", name);
		return 0;
	}
	if (!fileSize)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodelsurf '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return 0;
	}
#line 847 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	assert(buf);
	pos = buf;
	const short version = ConsumeShort(&pos);
	if (version != XMODEL_VERSION)
	{
		FS_FreeFile(buf);
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodelsurfs '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return 0;
	}
	const short numSurfs = ConsumeShort(&pos);
	if (numSurfs != modelNumSurfs)
	{
		FS_FreeFile(buf);
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: File conflict (between non-iwd and iwd file) on xmodelsurfs '%s' for xmodel '%s'.\n"
		               "Rename the export file to fix.\n",
		               name, modelName);
		return 0;
	}
	const int surfCount = modelNumSurfs;
	const int size = (int)sizeof(XSurface) * surfCount + (int)sizeof(XModelSurfs);
	XModelSurfs *modelSurfs = (XModelSurfs *)alloc(size);
	model->memUsage += size;
	modelSurfs->surfs = (XSurface *)(modelSurfs + 1);
	XModelReadSurfaces(model, name, modelSurfs, modelSurfs->partBits, surfCount, &pos, alloc);
	FS_FreeFile(buf);
	return modelSurfs;
}
/*
=============
XModelSurfsPrecache
=============
*/
static int XModelSurfsPrecache(
	XModel *model, const char *name, void *(*alloc)(int),
	short numSurfs, const char *modelName, XModelSurfs *outSurfs)
{
	XModelSurfs *modelSurfs = XModelSurfsFindData(name);
	if (modelSurfs)
	{
#line 890 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(modelSurfs);
		memcpy(outSurfs, modelSurfs, sizeof(*outSurfs));
		return 1;
	}
	modelSurfs = R_XModelSurfsLoadFile(model, name, alloc, numSurfs, modelName);
	if (!modelSurfs)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: Cannot find 'xmodelsurfs '%s'.\n", name);
		return 0;
	}
	XModelSurfsSetData(name, modelSurfs, alloc);
	memcpy(outSurfs, modelSurfs, sizeof(*outSurfs));
	return 1;
}
/*
=============
R_GetXModelBounds
=============
*/
void R_GetXModelBounds( XModel *model, const float axis[3][3], float mins[3], float maxs[3] )
{
	Vec3Set( mins, FLT_MAX, FLT_MAX, FLT_MAX );
	Vec3Set( maxs, -FLT_MAX, -FLT_MAX, -FLT_MAX );
	XSurface *surfaces;
	int surfaceCount = XModelGetSurfaces( model, &surfaces, 0 );
#line 922 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	assert( surfaces );
	float (*verts)[3] = (float (*)[3])Hunk_AllocateTempMemoryInternal( 32768 * 3 * sizeof( float ) );
#line 926 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	assert( surfaceCount > 0 );

	for ( int surfIndex = 0; surfIndex < surfaceCount; ++surfIndex )
	{
		XSurface *surface = &surfaces[surfIndex];
		int vertCount = XSurfaceGetNumVerts( surface );
		XSurfaceGetVerts( surface, verts[0], NULL, NULL );
#line 933 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		assert( vertCount > 0 );
		for ( int vertIndex = 0; vertIndex < vertCount; ++vertIndex )
			for ( int component = 0; component < 3; ++component )
			{
				float coordinate = verts[vertIndex][0] * axis[0][component] + verts[vertIndex][1] * axis[1][component] + verts[vertIndex][2] * axis[2][component];
				if ( mins[component] > coordinate )
					mins[component] = coordinate;
				if ( maxs[component] < coordinate )
					maxs[component] = coordinate;
			}
	}
	Hunk_FreeTempMemory( verts );
}
/*
=============
IteratePointKMeans
=============
*/
static unsigned int IteratePointKMeans(const float points[][3], unsigned int pointCount, float samples[][3], unsigned int sampleCount, float *maxMoveSq)
{
	float newMeans[16][3];
	unsigned int newCounts[16];
	float newMean[3];
	float distSq;
#line 966 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	vassert(sampleCount <= ARRAY_COUNT( newMeans ), "%i, %i", sampleCount, (int)ARRAY_COUNT( newMeans ));
	memset(newMeans, 0, sampleCount * sizeof(newMeans[0]));
	memset(newCounts, 0, sampleCount * sizeof(newCounts[0]));
	unsigned int meanIndex;
	for (unsigned int pointIndex = 0; pointIndex < pointCount; ++pointIndex)
	{
		unsigned int bestIndex = 0;
		float bestDistSq = Vec3DistanceSq(points[pointIndex], samples[0]);
		for (meanIndex = 1; meanIndex < sampleCount; ++meanIndex)
		{
			distSq = Vec3DistanceSq(points[pointIndex], samples[meanIndex]);
			if (bestDistSq > distSq)
			{
				bestDistSq = distSq;
				bestIndex = meanIndex;
			}
		}
		Vec3Add(points[pointIndex], newMeans[bestIndex], newMeans[bestIndex]);
		++newCounts[bestIndex];
	}
	*maxMoveSq = 0;
	unsigned int usedCount = 0;
	for (meanIndex = 0; meanIndex < sampleCount; ++meanIndex)
	{
		if ((float)newCounts[meanIndex] != 0.0f)
		{
			Vec3Scale(newMeans[meanIndex], 1.0f / (float)newCounts[meanIndex], newMean);
			distSq = Vec3DistanceSq(newMean, samples[meanIndex]);
			if (*maxMoveSq < distSq)
				*maxMoveSq = distSq;
			Vec3Copy(newMean, samples[usedCount]);
			++usedCount;
		}
	}
#line 1002 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	assert(usedCount);
	return usedCount;
}
/*
=============
R_GetXModelSamplePoints
=============
*/
unsigned int R_GetXModelSamplePoints( const XModel *model, float samples[][3], unsigned int maxSamples )
{
	XSurface *surfaces;
	unsigned int surfCount = XModelGetSurfaces( model, &surfaces, 0 );
#line 1024 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	assert( surfaces );
	assert( surfCount > 0 );
	float (*points)[3] = (float (*)[3])Hunk_AllocateTempMemoryInternal( surfCount * 32768 * 3 * sizeof( float ) );

#line 1029
	int count = 0;
	for ( unsigned int surfIndex = 0; surfIndex < surfCount; ++surfIndex )
	{
		XSurface *surface = &surfaces[surfIndex];
		unsigned int vertexCount = XSurfaceGetNumVerts( surface );
		XSurfaceGetVerts( surface, points[count], NULL, NULL );
		count += vertexCount;
	}
	for ( unsigned int seed = 0; seed < maxSamples; ++seed )
	{
		int pointIndex = (2 * seed + 1) * count / (2 * maxSamples);
		Vec3Copy( points[pointIndex], samples[seed] );
	}
	for ( unsigned int iteration = 0; iteration < 100; ++iteration )
	{
		float maximumMove;
		maxSamples = IteratePointKMeans( points, count, samples, maxSamples, &maximumMove );
		if ( maximumMove < 0.25f )
			break;
	}
	Hunk_FreeTempMemory( points );
	return maxSamples;
}

/* Dead-code reconstruction (not original source): XModelGetFlags. Returns the model flags byte from an XModel.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
unsigned char XModelGetFlags(const XModel *model)
{
	return model->flags;
}

struct ModelPiece
{
	XModel *model;
	float origin[3];
};
struct ModelPieces
{
	const char *name;
	int count;
	ModelPiece *pieces;
};

/*
=============
XModelLoadPiecesFile
=============
*/
/* Dead-code reconstruction (not original source): XModelLoadPiecesFile. Parses an xmodelpieces binary
   asset file and allocates piece offset entries for XModelPiecesPrecache. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
ModelPieces *XModelLoadPiecesFile(const char *name, void *(*alloc)(int))
{
	char filename[MAX_QPATH];
	char pieceName[MAX_QPATH];
	if (Com_sprintf(filename, sizeof(filename), "xmodelpieces/%s", name) < 0)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: filename '%s' too long\n", filename);
		return 0;
	}
	unsigned char *buf;
	const int length = FS_ReadFile(filename, (void **)(&buf));
	if (length < 0)
	{
#line 1106 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		iassert(!buf);
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodelpieces '%s' not found\n", name);
		return 0;
	}
	if (!length)
	{
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodelpieces '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return 0;
	}
#line 1118 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	iassert(buf);
	const unsigned char *readCursor = buf;
	const int version = ConsumeShort(&readCursor);
	if (version != 1)
	{
		FS_FreeFile(buf);
		Com_PrintError(CON_CHANNEL_ANIM, "ERROR: xmodelpieces '%s' out of date (version %d, expecting %d).\n", name, version, 1);
		return 0;
	}
	ModelPieces *xmodelPieces = (ModelPieces *)alloc(sizeof(ModelPieces));
#line 1130 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	iassert(xmodelPieces);
	xmodelPieces->count = ConsumeShort(&readCursor);
	xmodelPieces->pieces = (ModelPiece *)alloc(sizeof(ModelPiece) * xmodelPieces->count);
	for (int i = 0; i < xmodelPieces->count; ++i)
	{
		ModelPiece *piece = &xmodelPieces->pieces[i];
		const int nameLength = strlen((const char *)readCursor) + 1;
		if (nameLength > (int)sizeof(pieceName))
		{
			Com_PrintError(CON_CHANNEL_ANIM, "ERROR: piecename '%s' too long\n", readCursor);
			FS_FreeFile(buf);
			return 0;
		}
		strcpy(pieceName, (const char *)readCursor);
		readCursor += nameLength;
		piece->model = 0;
		piece->origin[0] = ConsumeFloat(&readCursor);
		piece->origin[1] = ConsumeFloat(&readCursor);
		piece->origin[2] = ConsumeFloat(&readCursor);
	}
	FS_FreeFile(buf);
	return xmodelPieces;
}
/* Dead-code reconstruction (not original source): XModelPiecesPrecache. Looks up or loads and
   registers XModelPieces data in the hunk file cache. The shipped binary contains an unreferenced
   copy of this function; its original name is not known. */
ModelPieces *XModelPiecesPrecache(const char *name, void *(*alloc)(int))
{
#line 1177 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
	assert(name);
	assert(name[0]);
	ModelPieces *pieces = (ModelPieces *)Hunk_FindDataForFile(8, name);
	if (pieces)
		return pieces;
	pieces = XModelLoadPiecesFile(name, alloc);
	if (pieces)
	{
		pieces->name = Hunk_SetDataForFile(8, name, pieces, alloc);
		return pieces;
	}
	return NULL;
}
/* Dead-code reconstruction (not original source): XModelCalcBaseBounds. Computes oriented world-space
   bounding box of an XModel's collision surfaces. The shipped binary contains an unreferenced copy
   of this function; its original name is not known. */
int XModelCalcBaseBounds(const XModel *model, const float axis[3][3], float mins[3], float maxs[3])
{
	if (!model->numCollSurfs)
	{
#line 1218 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_obj.cpp"
		assert(!model->contents);
		return 0;
	}
	mins[0] = FLT_MAX;
	mins[1] = FLT_MAX;
	mins[2] = FLT_MAX;
	maxs[0] = -FLT_MAX;
	maxs[1] = -FLT_MAX;
	maxs[2] = -FLT_MAX;
	for (int i = 0; i < model->numCollSurfs; ++i)
	{
		const XModelCollSurf_s *surf = &model->collSurfs[i];
		for (int corner = 0; corner < 8; ++corner)
		{
			float localPt[3], worldPt[3];
			localPt[0] = (corner & 1) ? surf->mins[0] : surf->maxs[0];
			localPt[1] = (corner & 2) ? surf->mins[1] : surf->maxs[1];
			localPt[2] = (corner & 4) ? surf->mins[2] : surf->maxs[2];
			MatrixTransformVector(localPt, axis, worldPt);
			for (int j = 0; j < 3; ++j)
			{
				if (mins[j] > worldPt[j])
					mins[j] = worldPt[j];
				if (maxs[j] < worldPt[j])
					maxs[j] = worldPt[j];
			}
		}
	}
	return 1;
}
/*
=============
XModelLoad
=============
*/
XModel *XModelLoad(const char *name, void *(*alloc)(int), void *(*allocColl)(int))
{
	return XModelLoadFile(name, alloc, allocColl);
}

int marker_xmodel_load_obj;
