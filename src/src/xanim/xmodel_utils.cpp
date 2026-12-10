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

struct TestLod
{
	bool enabled;
	float dist;
};

static TestLod g_testLods[MAX_LODS];

#line 26
/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/


/*
=============
XModelGetName
=============
*/
const char *XModelGetName(const XModel *model)
{
#line 39 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_utils.cpp"
    iassert(model);
    return model->name;
}

/*
=============
XModelGetSurfaces
=============
*/
int XModelGetSurfaces(const XModel *model, XSurface **surfaces, int lod)
{
#line 53 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_utils.cpp"
    iassert(model);
    iassert(surfaces);
    iassert(lod >= 0);
    const XModelLodInfo *lodInfo = &model->lodInfo[lod];
#line 58 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_utils.cpp"
    bcassert(lodInfo->surfIndex, model->numsurfs);
    iassert(lodInfo->surfIndex + lodInfo->numsurfs <= model->numsurfs);
    *surfaces = (XSurface *)((byte *)model->surfs + lodInfo->surfIndex * (int)sizeof(XSurface));
    return lodInfo->numsurfs;
}

/*
=============
XModelNumBones
=============
*/
XSurface *XModelGetSurface(const XModel *model, int lod, int surfIndex)
{
#line 75 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_utils.cpp"
	iassert(lod >= 0);
	unsigned int modelSurfIndex = model->lodInfo[lod].surfIndex + surfIndex;
#line 78
	bcassert(modelSurfIndex, model->numsurfs);
	return (XSurface *)((byte *)model->surfs + modelSurfIndex * (int)sizeof(XSurface));
}

const XModelLodInfo *XModelGetLodInfo(const XModel *model, int lod)
{
#line 91
	iassert(model);
	iassert(lod >= 0);
	return &model->lodInfo[lod];
}

#line 99
unsigned int XModelGetSurfCount(const XModel *model, int lod)
{
#line 156 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_utils.cpp"
    iassert(model);
    iassert(lod >= 0);
    return model->lodInfo[lod].numsurfs;
}

XModelLodRampType XModelGetLodRampType(const XModel *model)
{
	return (XModelLodRampType)model->lodRampType;
}

int XModelGetNumLods(const XModel *model)
{
	return model->numLods;
}

float XModelGetLodOutDist(const XModel *model)
{
	int lodMax;
	lodMax = model->numLods - 1;
	return model->lodInfo[lodMax].dist;
}

int XModelNumBones(const XModel *model)
{
	return model->numBones;
}

/*
=============
XModelGetBasePose
=============
*/
const DObjAnimMat *XModelGetBasePose(const XModel *model)
{
	return model->baseMat;
}

int XModelGetLodForDist(const XModel *model, float dist)
{
	const XModelLodInfo *lodInfo;
	int lodCount;
	int lodIndex;
	float lodDist;
	lodCount = model->numLods;
	lodInfo = model->lodInfo;
	for (lodIndex = 0; lodIndex < lodCount; lodIndex++, lodInfo++)
	{
		if ( !g_testLods[lodIndex].enabled )
			lodDist = lodInfo->dist;
		else
			lodDist = g_testLods[lodIndex].dist;
		if (lodDist == 0.0f || dist < lodDist)
			return lodIndex;
	}
	return -1;
}

void XModelSetTestLods(int lodLevel, float dist)
{
#line 294
	iassert((unsigned)lodLevel < MAX_LODS);
	g_testLods[lodLevel].dist = dist;
	g_testLods[lodLevel].enabled = dist >= 0.0f;
}

float XModelGetLodDist(const XModel *model, unsigned int lod)
{
#line 303 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_utils.cpp"
	iassert(model);
	bcassert(lod, model->numLods);
	return model->lodInfo[lod].dist;
}

int XModelGetContents(const XModel *model)
{
#line 316 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_utils.cpp"
	iassert(model);
	return model->contents;
}

int marker_xmodel_utils;
