/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
#ifndef XSURFACE_H
#define XSURFACE_H
#include "../universal/com_pack.h"

#include <stddef.h>
#include <string.h>

struct GfxPackedVertex;
class IDirect3DVertexBuffer9;
class IDirect3DIndexBuffer9;
// Range of rigidly skinned vertices owned by one bone; the collision tree is not used by skinning.
struct XRigidVertList
{
	unsigned short boneOffset;
	unsigned short vertCount;
	unsigned short triOffset;
	unsigned short triCount;
	struct XSurfaceCollisionTree *collisionTree;
};

struct XSurfaceVertexInfo
{
	short vertCount[4];
	unsigned short *vertsBlend;
};

struct XSurface
{
	unsigned char tileMode;
	bool deformed;
	unsigned short vertCount;
	unsigned short triCount;
	unsigned short *triIndices;
	XSurfaceVertexInfo vertInfo;
	GfxPackedVertex *verts0;
	IDirect3DVertexBuffer9 *vb0;
	unsigned int vertListCount;
	XRigidVertList *vertList;
	IDirect3DIndexBuffer9 *indexBuffer;
	int partBits[4];
};

int XSurfaceGetNumVerts(const XSurface *surface);
int XSurfaceGetNumTris(const XSurface *surface);
void XSurfaceGetTris(const XSurface *surface, unsigned short *dstIndices, unsigned short baseVertex);

struct XVertexColorChannels
{
	unsigned char blue;
	unsigned char green;
	unsigned char red;
	unsigned char alpha;
};

union XVertexColor
{
	unsigned int packed;
	unsigned char array[4];
	XVertexColorChannels channels;
};

struct GfxPackedVertex
{
    float xyz[3];
    float binormalSign;
    XVertexColor color;
    PackedTexCoords texCoord;
    PackedUnitVec normal;
    PackedUnitVec tangent;
};

struct XVertexInfo_s
{
	float normal[3];
	XVertexColor color;
	float binormal[3];
	float texCoordX;
	float tangent[3];
	float texCoordY;
	float offset[3];
	unsigned char numWeights;
	short boneOffset;
};

struct XBlendLoadInfo
{
	unsigned short boneOffset;
	unsigned short boneWeight;
};

struct XVertexBuffer
{
	XVertexInfo_s v;
	XBlendLoadInfo w[1];
};

inline short SurfaceReadShort(const unsigned char **position)
{
	union SerializedValue
	{
		short value;
		unsigned char bytes[sizeof(short)];
	} read;
	memcpy(read.bytes, *position, sizeof(short));
	*position += sizeof(short);
	return read.value;
}

inline float SurfaceReadFloat(const unsigned char **position)
{
	union
	{
		unsigned int integer;
		float real;
	} value;
	value.integer = *(const unsigned int *)*position;
	*position += 4;
	return value.real;
}

inline void SurfaceReadVector(const unsigned char **position, float *value)
{
	value[0] = SurfaceReadFloat(position);
	value[1] = SurfaceReadFloat(position);
	value[2] = SurfaceReadFloat(position);
}


struct XModel;

void XSurfaceGetVerts(const XSurface *surface, float *xyz, float *texCoords, float *normals);
void XSurfaceTransfer(const XVertexBuffer *surfVerts, GfxPackedVertex *verts0, GfxPackedVertex *verts1, int vertCount);
void XModelReadSurface(XModel *, const unsigned char **, void *(*)(int), XSurface *, int);

#endif
