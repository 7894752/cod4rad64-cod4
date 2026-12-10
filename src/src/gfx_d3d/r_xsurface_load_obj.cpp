#line 1 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
#include <string.h>
#include <math.h>
#include <float.h>
#include "../../common/q_shared.h"
#include "../../common/cmdlib.h"
#include "../universal/assertive.h"
#include "../universal/com_math.h"
#include "../universal/com_vector.h"
#include "../universal/com_memory.h"
#include "../xanim/dobj.h"
#include "../xanim/xmodel.h"
#include "r_xsurface.h"
#include "../universal/consumedata.h"
#include "../script/scr_memorytree.h"
#include "../script/scr_stringlist.h"

/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/

#line 25
/*
=============
ReadBlend
=============
*/
static void ReadBlend(XSurface *surface, int partBits[], XBlendLoadInfo *blend, const byte **position)
{
	int bone = ConsumeShort(position);
	partBits[bone >> 5] |= 0x80000000u >> (bone & 31);
	int boneOffset = bone * sizeof(XVertexInfo_s);
	blend->boneOffset = (unsigned short)boneOffset;
#line 68 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
	assert(boneOffset == blend->boneOffset);
	blend->boneWeight = (unsigned short)ConsumeShort(position);
}

#line 74
struct XVertexBlend0
{
	unsigned short boneOffset;
};

struct XVertexBlend1
{
	unsigned short boneOffset;
	XBlendLoadInfo blend[1];
};

struct XVertexBlend2
{
	unsigned short boneOffset;
	XBlendLoadInfo blend[2];
};

struct XVertexBlend3
{
	unsigned short boneOffset;
	XBlendLoadInfo blend[3];
};

/*
=============
XModelReadSurface
=============
*/
void XModelReadSurface(XModel *model, const byte **position, void *(*alloc)(int), XSurface *surface)
{
	XRigidVertList rigidVertListArray[129];
	int i, j, vertIndex;
	int weightCount[4];
	int vertListCount, totalRigidVerts;
	memset(weightCount, 0, sizeof(weightCount));
	surface->tileMode = **position;
	*position += 3;
	surface->vertCount = ConsumeShort(position);
	surface->triCount = ConsumeShort(position);
#line 456 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
	assertWithInt( surface->triCount > 0, surface->triCount );
	vertListCount = 0;
	totalRigidVerts = 0;
	for (;;)
	{
#line 463 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( vertListCount < ARRAY_COUNT( rigidVertListArray ) );
		XRigidVertList *rigidList = &rigidVertListArray[vertListCount];
		rigidList->vertCount = ConsumeShort(position);
		if (!rigidList->vertCount)
			break;
		unsigned short localBoneIndex = ConsumeShort(position);
		rigidList->boneOffset = (unsigned short)(localBoneIndex * sizeof(XVertexInfo_s));
		totalRigidVerts += rigidList->vertCount;
		++vertListCount;
	}
	bool deformed = (totalRigidVerts != surface->vertCount);
	if (deformed)
		vertListCount = 0;
	surface->deformed = deformed;
	int blendCount;
	if (vertListCount != 1)
		blendCount = ConsumeShort(position);
	else
	{
		int bone = rigidVertListArray[0].boneOffset / sizeof(XVertexInfo_s);
		blendCount = 0;
		surface->partBits[bone >> 5] |= 0x80000000u >> (bone & 31);
	}
	int size = surface->vertCount * sizeof(XVertexInfo_s) + blendCount * sizeof(XBlendLoadInfo);
	XVertexBuffer *vertices = (XVertexBuffer *)Hunk_AllocateTempMemoryInternal(size);
	union
	{
		XVertexInfo_s *v;
		XBlendLoadInfo *w;
		XVertexBuffer *buf;
	} vertex;
	vertex.buf = vertices;
	for (j = 0; j < surface->vertCount; ++j)
	{
		XVertexInfo_s *verts = vertex.v;
		verts->normal[0] = ConsumeFloat(position);
		verts->normal[1] = ConsumeFloat(position);
		verts->normal[2] = ConsumeFloat(position);
		verts->color.packed = (*position)[0] | ((*position)[1] << 8) | ((*position)[2] << 16) | ((*position)[3] << 24);
		*position += 4;
		verts->texCoordX = ConsumeFloat(position);
		verts->texCoordY = ConsumeFloat(position);
		verts->binormal[0] = ConsumeFloat(position);
		verts->binormal[1] = ConsumeFloat(position);
		verts->binormal[2] = ConsumeFloat(position);
		verts->tangent[0] = ConsumeFloat(position);
		verts->tangent[1] = ConsumeFloat(position);
		verts->tangent[2] = ConsumeFloat(position);
		float check[3];
		check[0] = Vec3Dot(verts->normal, verts->tangent);
		check[1] = Vec3Dot(verts->tangent, verts->binormal);
		check[2] = Vec3Dot(verts->binormal, verts->normal);
#line 534 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( VecNCompareCustomEpsilon( check, vec3_origin, EQUAL_EPSILON * 2, 3 ) );
		if (vertListCount != 1)
		{
			byte numWeights = **position;
			++*position;
			verts->numWeights = numWeights;
#line 544 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
			assertWithInt( numWeights < 4, numWeights );
			++weightCount[numWeights];
			int bone = ConsumeShort(position);
			surface->partBits[bone >> 5] |= 0x80000000u >> (bone & 31);
			int blendBoneOffset = bone * sizeof(XVertexInfo_s);
			verts->boneOffset = (short)blendBoneOffset;
#line 551 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
			iassert( blendBoneOffset == verts->boneOffset );
			verts->offset[0] = ConsumeFloat(position);
			verts->offset[1] = ConsumeFloat(position);
			verts->offset[2] = ConsumeFloat(position);
			++vertex.v;
			if (numWeights)
			{
#line 561 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
				iassert( deformed );
				for (i = 0; i < numWeights; ++i)
					ReadBlend(surface, surface->partBits, vertex.w++, position);
			}
		}
		else
		{
#line 572 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
			iassert( !deformed );
			verts->numWeights = 0;
			verts->boneOffset = rigidVertListArray[0].boneOffset;
			verts->offset[0] = ConsumeFloat(position);
			verts->offset[1] = ConsumeFloat(position);
			verts->offset[2] = ConsumeFloat(position);
			++vertex.v;
		}
	}
	int allocCount = (surface->triCount + 1) & ~1;
	size = (surface->triCount + 1) * 3 * sizeof(unsigned short);
	surface->triIndices = (unsigned short *)alloc(size);
#line 600 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
	iassert( surface->triIndices );
	for (vertIndex = 0; vertIndex < surface->triCount * 3; ++vertIndex)
	{
		surface->triIndices[vertIndex] = ConsumeShort(position);
#line 605 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( surface->triIndices[vertIndex] < surface->vertCount );
	}
	int triIndex = 0, vertLimit = 0;
	for (j = 0; j < vertListCount; ++j)
	{
		int startTriIndex = triIndex;
		rigidVertListArray[j].triOffset = (unsigned short)startTriIndex;
#line 614 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( rigidVertListArray[j].triOffset == startTriIndex );
		vertLimit += rigidVertListArray[j].vertCount;
		while (triIndex < surface->triCount && surface->triIndices[triIndex * 3] < vertLimit)
			++triIndex;
		rigidVertListArray[j].triCount = (unsigned short)(triIndex - startTriIndex);
#line 619 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( rigidVertListArray[j].triCount == triIndex - startTriIndex );
	}
	if (allocCount != surface->triCount)
	{
#line 624 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		sanityCheck( allocCount == surface->triCount + 1 );
		surface->triIndices[vertIndex] = surface->triIndices[vertIndex - 1];
		surface->triIndices[vertIndex + 1] = surface->triIndices[vertIndex - 1];
		surface->triIndices[vertIndex + 2] = surface->triIndices[vertIndex - 1];
		++surface->triCount;
	}
	surface->vertList = vertListCount ? (XRigidVertList *)alloc(vertListCount * sizeof(XRigidVertList)) : 0;
	surface->vertListCount = vertListCount;
	memcpy(surface->vertList, rigidVertListArray, vertListCount * sizeof(XRigidVertList));
	size = surface->vertCount * sizeof(GfxPackedVertex);
	surface->verts0 = (GfxPackedVertex *)alloc(size);
	model->memUsage += size;
	XSurfaceTransfer(vertices, surface->verts0, surface->verts0, surface->vertCount);
	if (deformed)
	{
#line 660 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( XModelNumBones( model ) > 1 );
		XVertexBlend0 *verts0 = 0;
		XVertexBlend1 *verts1 = 0;
		XVertexBlend2 *verts2 = 0;
		XVertexBlend3 *verts3 = 0;
		if (weightCount[0])
			verts0 = (XVertexBlend0 *)alloc(weightCount[0] * sizeof(XVertexBlend0));
		if (weightCount[1])
			verts1 = (XVertexBlend1 *)alloc(weightCount[1] * sizeof(XVertexBlend1));
		if (weightCount[2])
			verts2 = (XVertexBlend2 *)alloc(weightCount[2] * sizeof(XVertexBlend2));
		if (weightCount[3])
			verts3 = (XVertexBlend3 *)alloc(weightCount[3] * sizeof(XVertexBlend3));
		for (i = 0; i < 4; ++i)
		{
			surface->vertInfo.vertCount[i] = (short)weightCount[i];
#line 694 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
			iassert( surface->vertInfo.vertCount[i] == weightCount[i] );
		}
		XVertexBlend0 *vert0Out = verts0;
		XVertexBlend1 *vert1Out = verts1;
		XVertexBlend2 *vert2Out = verts2;
		XVertexBlend3 *vert3Out = verts3;
		vertex.buf = vertices;
		for (j = 0; j < surface->vertCount; ++j)
		{
			XVertexInfo_s *verts = vertex.v;
			unsigned short *boneOffsetOut;
			XBlendLoadInfo *blendOut;
			switch (verts->numWeights)
			{
			case 0:
#line 708 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
				iassert( vert0Out );
				boneOffsetOut = &vert0Out->boneOffset;
				blendOut = 0;
				++vert0Out;
				break;
			case 1:
#line 715 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
				iassert( vert1Out );
				boneOffsetOut = &vert1Out->boneOffset;
				blendOut = vert1Out->blend;
				++vert1Out;
				break;
			case 2:
#line 722 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
				iassert( vert2Out );
				boneOffsetOut = &vert2Out->boneOffset;
				blendOut = vert2Out->blend;
				++vert2Out;
				break;
			default:
#line 729 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
				assertWithInt( verts->numWeights == 3, verts->numWeights );
#line 730 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
				iassert( vert3Out );
				boneOffsetOut = &vert3Out->boneOffset;
				blendOut = vert3Out->blend;
				++vert3Out;
				break;
			}
			*boneOffsetOut = verts->boneOffset;
			byte numWeights = verts->numWeights;
			++vertex.v;
			if (numWeights)
			{
#line 744 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
				iassert( blendOut );
				for (i = 0; i < numWeights; ++i)
				{
					blendOut->boneOffset = vertex.w->boneOffset;
					blendOut->boneWeight = vertex.w->boneWeight;
					++blendOut;
					++vertex.w;
				}
			}
		}
#line 756 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( vert0Out == verts0 + surface->vertInfo.vertCount[0] );
#line 757 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( vert1Out == verts1 + surface->vertInfo.vertCount[1] );
#line 758 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		iassert( vert2Out == verts2 + surface->vertInfo.vertCount[2] );
#line 759 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		assert( vert3Out == verts3 + surface->vertInfo.vertCount[3] );
		size = (surface->vertInfo.vertCount[0]
		     + surface->vertInfo.vertCount[1] * 3
		     + surface->vertInfo.vertCount[2] * 5
		     + surface->vertInfo.vertCount[3] * 7) * 2;
		unsigned short *vertsBlendOut = size ? (unsigned short *)alloc(size) : 0;
		model->memUsage += size;
		surface->vertInfo.vertsBlend = vertsBlendOut;
		if (surface->vertInfo.vertCount[0])
		{
			vert0Out = verts0;
			for (j = 0; j < surface->vertInfo.vertCount[0]; ++j, ++vert0Out)
				*vertsBlendOut++ = vert0Out->boneOffset;
		}
		if (surface->vertInfo.vertCount[1])
		{
			vert1Out = verts1;
			for (j = 0; j < surface->vertInfo.vertCount[1]; ++j, ++vert1Out)
			{
				*vertsBlendOut++ = vert1Out->boneOffset;
				*vertsBlendOut++ = vert1Out->blend[0].boneOffset;
				*vertsBlendOut++ = vert1Out->blend[0].boneWeight;
			}
		}
		if (surface->vertInfo.vertCount[2])
		{
			vert2Out = verts2;
			for (j = 0; j < surface->vertInfo.vertCount[2]; ++j, ++vert2Out)
			{
				*vertsBlendOut++ = vert2Out->boneOffset;
				*vertsBlendOut++ = vert2Out->blend[0].boneOffset;
				*vertsBlendOut++ = vert2Out->blend[0].boneWeight;
				*vertsBlendOut++ = vert2Out->blend[1].boneOffset;
				*vertsBlendOut++ = vert2Out->blend[1].boneWeight;
			}
		}
		if (surface->vertInfo.vertCount[3])
		{
			vert3Out = verts3;
			for (j = 0; j < surface->vertInfo.vertCount[3]; ++j, ++vert3Out)
			{
				*vertsBlendOut++ = vert3Out->boneOffset;
				*vertsBlendOut++ = vert3Out->blend[0].boneOffset;
				*vertsBlendOut++ = vert3Out->blend[0].boneWeight;
				*vertsBlendOut++ = vert3Out->blend[1].boneOffset;
				*vertsBlendOut++ = vert3Out->blend[1].boneWeight;
				*vertsBlendOut++ = vert3Out->blend[2].boneOffset;
				*vertsBlendOut++ = vert3Out->blend[2].boneWeight;
			}
		}
#line 846 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
		assert( (byte *)vertsBlendOut - (byte *)(surface->vertInfo.vertsBlend) == size );
	}
#line 849 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface_load_obj.cpp"
	iassert( surface->deformed == (surface->vertListCount == 0) );
	for (i = 0; i != (int)surface->vertListCount; ++i)
		surface->vertList[i].collisionTree = 0;
	Hunk_FreeTempMemory(vertices);
}

/* Dead-code reconstruction (not original source): XSurfaceCheckVertexColor. Classifies packed vertex
   colors as all-white (0), non-zero opaque grayscale (1), or colored/alpha (2). The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
int XSurfaceCheckVertexColor(const GfxPackedVertex *verts, int vertCount)
{
	XVertexColor white;
	white.array[2] = 0xFF;
	white.array[1] = 0xFF;
	white.array[0] = 0xFF;
	white.array[3] = 0xFF;
	int result = 0;
	for (int i = 0; i < vertCount; ++i)
	{
		if (verts[i].color.packed != white.packed)
		{
			byte r = verts[i].color.array[2];
			if (!r || r != verts[i].color.array[1] || verts[i].color.array[1] != verts[i].color.array[0] || verts[i].color.array[3] != 0xFF)
				return 2;
			result = 1;
		}
	}
	return result;
}
