#include <new>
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
#include "../script/scr_memorytree.h"
#include "../script/scr_stringlist.h"

/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
// XSurface vertex and triangle access.


/*
=============
XSurfaceGetNumVerts
=============
*/
int XSurfaceGetNumVerts(const XSurface *surface)
{
#line 21 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface.cpp"
	iassert(surface);
	return surface->vertCount;
}

/*
=============
XSurfaceGetNumTris
=============
*/
int XSurfaceGetNumTris(const XSurface *surface)
{
#line 28 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface.cpp"
	iassert(surface);
	return surface->triCount;
}

/*
=============
XSurfaceGetTris
=============
*/
void XSurfaceGetTris( const XSurface *surface, unsigned short *dstIndices, unsigned short baseVertex )
{
	const unsigned int *src;
	unsigned int *dst;
	unsigned int packedBase;
	int pairCount;

#line 37 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface.cpp"
	assert( (reinterpret_cast< size_t >( surface->triIndices ) & 3) == 0 );
	assert( (reinterpret_cast< size_t >( dstIndices ) & 3) == 0 );
	assert( (surface->triCount & 1) == 0 );

	if ( baseVertex )
	{
		src = (const unsigned int *)surface->triIndices;
		packedBase = baseVertex | (baseVertex << 16);
		dst = (unsigned int *)dstIndices;
		pairCount = surface->triCount >> 1;
		do
		{
			*dst++ = *src++ + packedBase;
			*dst++ = *src++ + packedBase;
			*dst++ = *src++ + packedBase;
		}
		while ( --pairCount );
	}
	else
	{
		memcpy( dstIndices, surface->triIndices, sizeof( dstIndices[0] ) * 3 * surface->triCount );
	}
}

/*
=============
XSurfaceGetVerts
=============
*/
void XSurfaceGetVerts(const XSurface *surface, float *xyz, float *texCoords, float *normals)
{
	const GfxPackedVertex *verts0 = surface->verts0;
#line 79 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_xsurface.cpp"
	iassert(verts0);
	for (int count = surface->vertCount; count; --count, ++verts0, xyz += 3)
	{
		if (normals)
		{
			Vec3UnpackUnitVec(verts0->normal, normals);
			normals += 3;
		}
		if (texCoords)
		{
			Vec2UnpackTexCoords(verts0->texCoord, texCoords);
			texCoords += 2;
		}
		Vec3Copy(verts0->xyz, xyz);
	}
}

/*
=============
XSurfaceTransferPosition
=============
*/
inline void XSurfaceTransferPosition(GfxPackedVertex *out, const XVertexInfo_s *v)
{
	Vec3Copy(v->offset, out->xyz);
}

/*
=============
XSurfaceTransferColor
=============
*/
inline void XSurfaceTransferColor(GfxPackedVertex *out, const XVertexInfo_s *v)
{
	out->color.packed = v->color.packed;
}

/*
=============
XSurfaceTransfer
=============
*/
void XSurfaceTransfer(
	const XVertexBuffer *surfVerts,
	GfxPackedVertex *verts0,
	GfxPackedVertex *verts1,
	int vertCount)
{
	float texCoordAv[2];
	float texCoord[2];
	const XVertexInfo_s *v;
	int vertIndex;

	v = &surfVerts->v;
#line 116
	iassert(vertCount);
	{
		int rangeVertIndex;
		bool texCoordUnitRange[2];

		texCoordAv[0] = 0.0f;
		texCoordAv[1] = 0.0f;
		texCoordUnitRange[0] = true;
		texCoordUnitRange[1] = true;
		for (rangeVertIndex = 0; rangeVertIndex < vertCount; ++rangeVertIndex)
		{
			texCoordAv[0] += v->texCoordX;
			texCoordAv[1] += v->texCoordY;
			if (v->texCoordX < 0.0f || v->texCoordX > 1.0f)
			{
				texCoordUnitRange[0] = false;
			}
			if (v->texCoordY < 0.0f || v->texCoordY > 1.0f)
			{
				texCoordUnitRange[1] = false;
			}
		}

		const float texCoordScale = 1.0f / (float)vertCount;
		texCoordAv[0] *= texCoordScale;
		texCoordAv[1] *= texCoordScale;
		if (texCoordUnitRange[0])
		{
			texCoordAv[0] = 0.0f;
		}
		else
		{
			texCoordAv[0] = floorf(texCoordAv[0] + 0.5f);
		}
		if (texCoordUnitRange[1])
		{
			texCoordAv[1] = 0.0f;
		}
		else
		{
			texCoordAv[1] = floorf(texCoordAv[1] + 0.5f);
		}
	}

	for (vertIndex = 0; vertIndex < vertCount; ++vertIndex)
	{
		float binormal[3];

		XSurfaceTransferPosition(&verts0[vertIndex], v);
		Vec3Cross(v->normal, v->tangent, binormal);
		verts0[vertIndex].binormalSign = I_fsel(Vec3Dot(v->binormal, binormal), 1.0f, -1.0f);
		verts1[vertIndex].normal = Vec3PackUnitVec(v->normal);
		XSurfaceTransferColor(&verts1[vertIndex], v);
		texCoord[0] = v->texCoordX - texCoordAv[0];
		texCoord[1] = v->texCoordY - texCoordAv[1];
		verts1[vertIndex].texCoord = Vec2PackTexCoords(texCoord);
		verts1[vertIndex].tangent = Vec3PackUnitVec(v->tangent);
		v = (const XVertexInfo_s *)((const char *)v + sizeof(XVertexInfo_s) + v->numWeights * sizeof(XBlendLoadInfo));
	}
}

int marker_r_xsurface;
