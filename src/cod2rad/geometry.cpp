/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - lit triangles, the triangle bsp and ray traces.
===========================================================================
*/
#include "cmdline.h"
#include <limits.h>
#include <float.h>
#include <ctype.h>
#include <stddef.h>
#include <new>
#include "../common/q_round.h"
#include "../common/q_shared.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_math_trig.h"
#include "../src/universal/assertive.h"
#include "../src/universal/linearmapping.h"

#include "../common/bspfile.h"

#include "maskedmaterial.h"
#include "../common/polylib.h"
#include "geometry.h"
#include "modelcollision.h"
#include "../src/universal/surfaceflags.h"
#include "lighting.h"
#include "threads.h"
#include "poly2d.h"

#define IS_POW2( x )		(((x) & ((x) - 1)) == 0)
#define MAX_LIGHTING_BSP_NODES	((32 * 1024) * 8)
#define MAX_LIGHTING_BSP_LEAFS	(MAX_LIGHTING_BSP_NODES + 1)
#define MAX_TRIANGLES_WITHOUT_BSP_SPLIT	16
#define MAX_TRIANGLES_FOR_NONAXIAL_SPLIT_SEARCH	128
#define MATERIAL_TOOLFLAG_MODE_MASK 0x70
#define MATERIAL_TOOLFLAG_OPAQUE_SHADOW_MODE 0x10

struct LightingBspNode
{
	float plane[4];
	int children[2];
};

struct LightingBspLeaf
{
	int triangleCount;
	int firstTriangleRef;
};

struct VectorFromCoordinates
{
	float origin[3];
	float x[3];
	float y[3];
};

struct TextureColorAccumulator
{
    float area;
    float color[3];
    const MaskedMaterial *material;
};

struct SampleColorThreadData
{
    const LitTriangle *triangle;
    float texMapping[2][3];
};


struct TransferThreadData
{
	int threadIndex;
	int triangleIndex;
	int lightmapIndex;
	VectorFromCoordinates point;
	VectorFromCoordinates tangent;
	VectorFromCoordinates binormal;
	VectorFromCoordinates normal;
};

struct GeometryGlobals
{
    int triangleCount;
    LitTriangle triangles[MAX_MAP_TRIANGLES];
    unsigned int vertexCount;
    float worldSpaceXyz[MAX_MAP_DRAW_VERTS][3];
    float mins[3];
    float maxs[3];
    orientation_t modelOrientation[MAX_MAP_MODELS];
    int triRefCount;
    int triRefCapacity;
    LitTriangle **triangleRefs;
    int bspNodeCount;
    LightingBspNode *bspNodes;
    int bspLeafCount;
    LightingBspLeaf *bspLeaves;
    int sampleSubdivision;
    AreaCallback sampleCallback;
    int *firstBrushSide;
    SmallHunk hunk[MAX_QUANTUM_THREADS];
    float supersampleAlphaOffset[31][2];
    float *triangleMins;
    float *triangleMaxs;
    float *trianglePlanes;
};

GeometryGlobals geoGlob;

bool IsWorldSpacePointInLightGrid( const float point[3] );
void RegisterLightmap( int lmapIndex );
void BuildModelCollision( const float mins[3], const float maxs[3] );
void CollVec_ComputeTrianglePlanes( const float *p0, const float *p1, const float *p2, const float *normal, float *plane1,
									float *plane2 );

/*
=============
SmallHunk_Alloc
=============
*/
/* Dead-code reconstruction (not original source): SmallHunk_Alloc. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1403
static void *SmallHunk_Alloc(SmallHunk *hunk, unsigned int bytes)
{
	if (hunk->used + bytes > hunk->capacity)
		ErrorMsg("Small hunk ran out of memory");
	byte *allocation = hunk->base + hunk->used;
	hunk->used += bytes;
	return allocation;
}

/*
=============
AabbCorner
=============
*/
/* Dead-code reconstruction (not original source): AabbCorner. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1391
static void AabbCorner(const float midpoint[3], const float halfSize[3], int index, float out[3])
{
	out[0] = midpoint[0] + ((index & 1) ? -halfSize[0] : halfSize[0]);
	out[1] = midpoint[1] + ((index & 2) ? -halfSize[1] : halfSize[1]);
	out[2] = midpoint[2] + ((index & 4) ? -halfSize[2] : halfSize[2]);
}

/*
=============
DeriveTriangleNormal
=============
*/
static bool DeriveTriangleNormal( LitTriangle *triangle )
{
    const float *xyz[3];
    float edge0[3];
    float edge1[3];

    xyz[0] = geoGlob.worldSpaceXyz[triangle->indices[0]];
    xyz[1] = geoGlob.worldSpaceXyz[triangle->indices[1]];
    xyz[2] = geoGlob.worldSpaceXyz[triangle->indices[2]];
    Vec3Sub( xyz[1], xyz[0], edge1 );
    Vec3Sub( xyz[2], xyz[0], edge0 );
    Vec3Cross( edge0, edge1, triangle->normal );
    return Vec3Normalize( triangle->normal ) != 0.0f;
}

#line 131
/*
=============
GetTriangleVert
=============
*/
static void GetTriangleVert( unsigned int vertIndex, const orientation_t *or )
{
#line 209 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
    iassert( geoGlob.worldSpaceXyz );
    bcassert( vertIndex, diskVertCount[TRIS_TYPE_LAYERED] );
    iassert( or );
    OrientationPosToWorldPos( or, diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].xyz, geoGlob.worldSpaceXyz[vertIndex] );
    AddPointToBounds( geoGlob.worldSpaceXyz[vertIndex], geoGlob.mins, geoGlob.maxs );
}


/*
=============
TriangleHasDegenerateLightmapCoords
=============
*/
static bool TriangleHasDegenerateLightmapCoords( const LitTriangle *triangle )
{
	if ( Vec2Compare( diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[0]].lightmap, diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[1]].lightmap ) )
		return true;
	if ( Vec2Compare( diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[1]].lightmap, diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[2]].lightmap ) )
		return true;
	if ( Vec2Compare( diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[2]].lightmap, diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[0]].lightmap ) )
		return true;
	return false;
}

/*
=============
AddSingleTriangle
=============
*/
static void AddSingleTriangle( const DiskTriangleSoup *surf, int modelIndex, const orientation_t *orientation, const MaskedMaterial *material,
							   int destTriangleIndex, int triangleIndex )
{
	LitTriangle *triangle;
	const unsigned short *indices;
	int corner;

	(void)destTriangleIndex;
#line 237 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	iassert( geoGlob.worldSpaceXyz );
	assertWithInt( (surf->primaryLightIndex >= 0 && surf->primaryLightIndex < primaryLightCount) || surf->primaryLightIndex == 0, surf->primaryLightIndex );
	triangle = &geoGlob.triangles[geoGlob.triangleCount];
	triangle->material = material;
	triangle->modelIndex = modelIndex;
	triangle->primaryLightIndex = surf->primaryLightIndex;
	triangle->lightmapIndex = surf->lightmapIndex;
	if ( triangle->lightmapIndex != LIGHTMAP_NONE )
		RegisterLightmap( triangle->lightmapIndex );
	indices = &drawIndexes[TRIS_TYPE_LAYERED][surf->firstIndex];
	for ( corner = 0; corner < 3; corner++ )
	{
		triangle->indices[corner] = surf->firstVertex + indices[3 * triangleIndex + corner];
		GetTriangleVert( triangle->indices[corner], orientation );
	}
	if ( DeriveTriangleNormal( triangle ) )
		geoGlob.triangleCount++;
}

#line 242
/*
=============
AddInvisibleOpaqueTriangle
=============
*/

/* Dead-code reconstruction (not original source): MaterialHasShadowGeometry. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
#line 248
static bool MaterialHasShadowGeometry( const MaskedMaterial *mskMtl )
{
    if ( !(mskMtl->material->surfaceFlags & SURF_SKY) )
    {
        if ( mskMtl->material->surfaceFlags & SURF_NOCASTSHADOW )
            return false;
        if ( (mskMtl->material->toolFlags & MATERIAL_TOOLFLAG_MODE_MASK) != MATERIAL_TOOLFLAG_OPAQUE_SHADOW_MODE && !mskMtl->alphaMask )
            return false;
    }
    return true;
}

#line 194
/*
=============
AddTriangles
=============
*/
void AddTriangles( const DiskTriangleSoup *surf, int modelIndex, const orientation_t *orientation )
{
#line 284 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
    assertWithInt( modelIndex >= 0 && modelIndex < ARRAY_COUNT( geoGlob.modelOrientation ), modelIndex );
    geoGlob.modelOrientation[modelIndex] = *orientation;
    const char *mtlName = dshaders[surf->materialIndex].material;
    if ( mtlName[0] == '*' )
    {
        int materialIndex = 0;
        for ( int index = 1; isdigit( mtlName[index] ); ++index )
            materialIndex = materialIndex * 10 + mtlName[index] - '0';
        mtlName = dshaders[materialIndex].material;
#line 294
        iassert( mtlName[0] != '*' );
    }
    const MaskedMaterial *material = RegisterMaskedMaterial( mtlName, 4 );
    int triangleCount = surf->indexCount / 3;
    for ( int triangleIndex = 0; triangleIndex < triangleCount; ++triangleIndex )
        AddSingleTriangle( surf, modelIndex, orientation, material, geoGlob.triangleCount, triangleIndex );
}


/*
=============
AddInvisibleOpaqueVert
=============
*/
static int AddInvisibleOpaqueVert( const float xyz[3], const float st[2] )
{
	unsigned int firstVert;
	unsigned int vertIndex;

	if ( geoGlob.vertexCount - 2000 > diskVertCount[TRIS_TYPE_LAYERED] )
		firstVert = geoGlob.vertexCount - 2000;
	else
		firstVert = diskVertCount[TRIS_TYPE_LAYERED];
	for ( vertIndex = geoGlob.vertexCount - 1; vertIndex >= firstVert; vertIndex-- )
	{
		if ( Vec3Compare( xyz, geoGlob.worldSpaceXyz[vertIndex] ) && Vec2Compare( st, diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].st ) )
			return vertIndex;
	}
	if ( geoGlob.vertexCount == MAX_MAP_DRAW_VERTS )
		ErrorMsg( "MAX_MAP_DRAW_VERTS (%i) exceeded.  The BSP has %i verts for visible geometry, leaving only %i verts for invisible shadow casters.", geoGlob.vertexCount, diskVertCount[TRIS_TYPE_LAYERED], geoGlob.vertexCount - diskVertCount[TRIS_TYPE_LAYERED] );
	if ( geoGlob.triangleCount == MAX_MAP_TRIANGLES )
		ErrorMsg( "MAX_MAP_TRIANGLES (%i) exceeded.  The BSP has %i triangles for visible geometry, leaving only %i triangles for invisible shadow casters.", MAX_MAP_TRIANGLES, geoGlob.triangleCount, MAX_MAP_TRIANGLES - geoGlob.triangleCount );
	vertIndex = geoGlob.vertexCount++;
	Vec3Copy( xyz, geoGlob.worldSpaceXyz[vertIndex] );
	Vec3Copy( xyz, diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].xyz );
	diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].st[0] = st[0];
	diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].st[1] = st[1];
	diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].lightmap[0] = 0.0f;
	diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].lightmap[1] = 0.0f;
	Vec3Set( diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].normal, 0.0f, 0.0f, 1.0f );
	Vec3Set( diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].tangent, 1.0f, 0.0f, 0.0f );
	Vec3Set( diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].binormal, 0.0f, 1.0f, 0.0f );
	*(unsigned int *)diskGfxVertices[TRIS_TYPE_LAYERED][vertIndex].color = 0xFFFFFFFF;
	return vertIndex;
}


void AddInvisibleOpaqueTriangle( const MaskedMaterial *mskMtl, const float xyz0[3], const float xyz1[3], const float xyz2[3],
								 const float st0[2], const float st1[2], const float st2[2] )
{
	LitTriangle *triangle;

#line 341 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	iassert( mskMtl );
	if ( !MaterialHasShadowGeometry( mskMtl ) )
		return;
	triangle = &geoGlob.triangles[geoGlob.triangleCount];
	triangle->indices[0] = AddInvisibleOpaqueVert( xyz0, st0 );
	triangle->indices[1] = AddInvisibleOpaqueVert( xyz1, st1 );
	triangle->indices[2] = AddInvisibleOpaqueVert( xyz2, st2 );
	triangle->material = mskMtl;
	triangle->modelIndex = 0;
	triangle->primaryLightIndex = 0;
	triangle->lightmapIndex = LIGHTMAP_NONE;
	if ( DeriveTriangleNormal( triangle ) )
		geoGlob.triangleCount++;
}

#line 266
/*
=============
MaterialAlphaIsOpaque
=============
*/
static bool MaterialAlphaIsOpaque( const MaskedMaterial *mskMtl, const float st[2] )
{
	int s;
	int t;
	int texel;

#line 367 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	assertWithInt( IS_POW2( mskMtl->maskWidth ), mskMtl->maskWidth );
	assertWithInt( IS_POW2( mskMtl->maskHeight ), mskMtl->maskHeight );
	s = FastRound( mskMtl->maskWidth * st[0] ) & ( mskMtl->maskWidth - 1 );
	t = FastRound( mskMtl->maskHeight * st[1] ) & ( mskMtl->maskHeight - 1 );
	texel = s + mskMtl->maskWidth * t;
	if ( mskMtl->alphaMask[texel >> 3] & ( 1 << ( texel & 7 ) ) )
		return true;
	return false;
}

/*
=============
GetTriangleTexCoords
=============
*/
static void GetTriangleTexCoords( const LitTriangle *triangle, float bary0, float bary1, float st[2] )
{
	float bary2;

	bary2 = 1.0f - bary0 - bary1;
	Vec2Scale( diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[0]].st, bary2, st );
	Vec2Mad( st, bary0, diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[1]].st, st );
	Vec2Mad( st, bary1, diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[2]].st, st );
#line 304
}


inline void Vec2MadMad(const float origin[2], float k0, const float dir0[2], float k1, const float dir1[2], float out[2])
{
	out[0] = k0 * dir0[0] + origin[0] + k1 * dir1[0];
	out[1] = k0 * dir0[1] + origin[1] + k1 * dir1[1];
}

/* Dead-code reconstruction (not original source): InitializeAlphaSampleOffsets. This geometry setup
   helper computes the alpha sampling offsets. The shipped binary contains an unreferenced copy of
   this function; its original name is not known. */
#line 346
static void InitializeAlphaSampleOffsets()
{
#line 380 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	rangeassert( options.supersampleAlphaCount, 1, ARRAY_COUNT( geoGlob.supersampleAlphaOffset ) );
	UniformPointsInCircle(options.supersampleAlphaCount, geoGlob.supersampleAlphaOffset, sizeof(geoGlob.supersampleAlphaOffset[0]));
}

static unsigned int SampleAlpha(const MaskedMaterial *material, const float st0[2], const float st1[2], const float st2[2], float inverseDet, const float edge1[3], const float edge0[3], float bary0, float bary1, const TraceInput *input, unsigned int sampleMask)
{
	float delta0[2], delta1[2];
	Vec2Sub(st1, st0, delta0);
	Vec2Sub(st2, st0, delta1);
	float center[2];
	Vec2MadMad(st0, bary0, delta0, bary1, delta1, center);
	if (!input->supersampleAlpha)
	{
		if (MaterialAlphaIsOpaque(material, center))
			return sampleMask;
		return 0;
	}
	float scale = -(Vec3Dot(input->sampleCross0, edge0) * inverseDet);
	Vec2Scale(delta0, scale, delta0);
	scale = Vec3Dot(input->sampleCross1, edge1) * inverseDet;
	Vec2Scale(delta1, scale, delta1);
	unsigned int opaqueMask = 0;
	for (int sample = 0, bit = 1; sample < options.supersampleAlphaCount; ++sample, bit <<= 1)
	{
		if (sampleMask & bit)
		{
			float st[2];
			Vec2MadMad(center, geoGlob.supersampleAlphaOffset[sample][0], delta0, geoGlob.supersampleAlphaOffset[sample][1], delta1, st);
			if (MaterialAlphaIsOpaque(material, st))
				opaqueMask |= bit;
		}
	}
	return opaqueMask;
}


static void AddTraceHit(TraceHitGeoType type, TraceHitGeo geometry, const MaskedMaterial *material, float fraction, float baryNumer0, float baryNumer1, float sampleScale, float determinant, const float edge1[3], const float edge0[3], const float st0[2], const float st1[2], const float st2[2], TraceWork *work)
{
	unsigned int index = work->out.uniqueHitCount;
	while (index > 0 && work->out.hits[index - 1].fraction > fraction)
	{
		work->out.hits[index] = work->out.hits[index - 1];
		--index;
	}
	TraceHit *hit = &work->out.hits[index];
	hit->geoType = type;
	hit->geometry = geometry;
	float bary0 = -baryNumer0 / determinant;
	hit->barycentric[0] = bary0;
	float bary1 = baryNumer1 / determinant;
	hit->barycentric[1] = bary1;
	hit->fraction = fraction;
	unsigned int available = ((1u << options.supersampleAlphaCount) - 1u);
	for (unsigned int i = 0; i < index; ++i)
		available &= ~work->out.hits[i].sampleMask;
	if (!available)
		return;
	if (!material->alphaMask)
	{
		hit->sampleMask = available;
		work->out.fraction = fraction;
		work->out.uniqueHitCount = index + 1;
		return;
	}
	unsigned int mask = SampleAlpha(material, st0, st1, st2, sampleScale / determinant, edge1, edge0, bary0, bary1, &work->input, available);
	unsigned int remainingMask = ~mask;
	available &= remainingMask;
	unsigned int write = index + (mask != 0);
	hit->sampleMask = mask;
	for (index = write; index <= work->out.uniqueHitCount; ++index)
	{
		work->out.hits[index].sampleMask &= remainingMask;
		if (work->out.hits[index].sampleMask)
		{
			work->out.hits[write++] = work->out.hits[index];
			available &= ~work->out.hits[index].sampleMask;
			if (!available)
				break;
		}
	}
	work->out.uniqueHitCount = write;
}

static void TracePointThroughTriangle(LitTriangle *triangle, TraceWork *work)
{
	float denominator = Vec3Dot(work->input.delta, triangle->normal);
	float sign = 1;
	if (denominator >= 0)
	{
		denominator = -denominator;
		sign = -1;
	}
	float offset[3];
	const int vertex0 = triangle->indices[0];
	const float *vertex = geoGlob.worldSpaceXyz[vertex0];
	Vec3Sub(vertex, work->input.start, offset);
	float distance = Vec3Dot(offset, triangle->normal) * sign;
	if (distance > 0 || denominator * work->out.fraction >= distance)
		return;
	float cross[3], edge0[3], edge1[3];
	Vec3Cross(work->input.delta, offset, cross);
	const int vertex1 = triangle->indices[1];
	Vec3Sub(vertex, geoGlob.worldSpaceXyz[vertex1], edge0);
	float u = Vec3Dot(edge0, cross) * sign;
	if (u > 0)
		return;
	const int vertex2 = triangle->indices[2];
	Vec3Sub(vertex, geoGlob.worldSpaceXyz[vertex2], edge1);
	float v = Vec3Dot(edge1, cross) * sign;
	if (v < 0)
		return;
	float normal[3];
	Vec3Cross(edge1, edge0, normal);
	float determinant = Vec3Dot(work->input.delta, normal) * sign;
	if (u - v < determinant)
		return;
	const float *st[3] = {
	    diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[0]].st,
	    diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[1]].st,
	    diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[2]].st};
	TraceHitGeo geometry;
	geometry.world = triangle;
	AddTraceHit(TRACE_HIT_WORLD_GEO, geometry, triangle->material, distance / denominator, v, u, sign, determinant,
	            edge0, edge1, st[0], st[1], st[2], work);
}

void SweepPointThroughModelTriangle(const ModelCollisionTri *triangle, bool flipped, TraceWork *work)
{
	float normal[3], offset[3], cross[3];
	Vec3Cross(triangle->edge1, triangle->edge0, normal);
	float determinant = Vec3Dot(work->input.delta, normal);
	float sign = 1.0f;
	if (determinant >= 0)
	{
		determinant = -determinant;
		sign = -1.0f;
	}
	Vec3Sub(triangle->origin, work->input.start, offset);
	float distance = Vec3Dot(normal, offset) * sign;
	if (distance > 0 || determinant >= distance)
		return;
	Vec3Cross(work->input.delta, offset, cross);
	float u = Vec3Dot(cross, triangle->edge0) * sign;
	if (u > 0 || determinant > u)
		return;
	float v = Vec3Dot(cross, triangle->edge1) * sign;
	if (v < 0 || u - v < determinant)
		return;
	float fraction = distance / determinant;
	TraceHitGeo geometry;
	geometry.modelFlipped = flipped;
	AddTraceHit(TRACE_HIT_MODEL_GEO, geometry, triangle->material, fraction, v, u, sign, determinant,
	            triangle->edge0, triangle->edge1, triangle->uv[0], triangle->uv[1], triangle->uv[2], work);
}

static void TraceLeafTriangles(TraceWork *work, LitTriangle **triangles, int count)
{
	for (int i = 0; i < count; i++)
		TracePointThroughTriangle(triangles[i], work);
}

static void TraceWalk_r(int nodeIndex, double startFraction, double endFraction, TraceWork *work)
{
	while (nodeIndex >= 0)
	{
		const LightingBspNode *node = &geoGlob.bspNodes[nodeIndex];
		double start = Vec3Dot(node->plane, work->input.start) - node->plane[3];
		double end = Vec3Dot(node->plane, work->input.end) - node->plane[3];
		double delta = start - end;
		if (delta == 0.0)
		{
			nodeIndex = node->children[start > 0.0 ? 0 : 1];
			continue;
		}
		double fraction = start / delta;
		if (fraction < startFraction)
		{
			nodeIndex = node->children[end > 0.0 ? 0 : 1];
			continue;
		}
		int side = (start >= 0.0) ? 0 : 1;
		if (fraction > endFraction)
		{
			nodeIndex = node->children[side];
			continue;
		}
		TraceWalk_r(node->children[side], startFraction, fraction, work);
		if (work->out.fraction <= fraction)
			return;
		startFraction = fraction;
		nodeIndex = node->children[1 - side];
	}
	if (nodeIndex != -1)
	{
		const LightingBspLeaf *bspLeaf = &geoGlob.bspLeaves[-nodeIndex - 2];
		TraceLeafTriangles(work, geoGlob.triangleRefs + bspLeaf->firstTriangleRef, bspLeaf->triangleCount);
	}
}

#line 583
void TraceWorld(TraceWork *trace)
{
	TraceWalk_r(0, 0.0, 1.0, trace);
}

void TraceSetup(const float start[3], const float end[3], const float tangent[3], const float binormal[3], TraceWork *work)
{
	TraceInput &input = work->input;
	Vec3Copy(start, input.start);
	Vec3Copy(end, input.end);
	Vec3Sub(end, start, input.delta);
	CM_CalcTraceExtents(&input);
	input.supersampleAlpha = options.supersampleAlphaCount > 1 && tangent && binormal;
	if (input.supersampleAlpha)
	{
		float angle = rand() * (6.2831855f / 32768.0f);
		float s, c;
		FastSinCos(angle, &s, &c);
		vec3_t rotatedTangent, rotatedBinormal;
		Vec3ScaleMad(c, tangent, -s, binormal, rotatedTangent);
		Vec3ScaleMad(s, tangent, c, binormal, rotatedBinormal);
		Vec3Cross(input.delta, rotatedTangent, input.sampleCross0);
		Vec3Cross(input.delta, rotatedBinormal, input.sampleCross1);
	}
	work->out.uniqueHitCount = 0;
	work->out.fraction = 1.0f;
}

float GetHitWeightFromSampleMask(unsigned int sampleMask)
{
	if (sampleMask == ((1u << options.supersampleAlphaCount) - 1u))
		return 1.0f;
#line 778 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	iassert(sampleMask);
	unsigned int count = 0;
	do
	{
		++count;
		sampleMask &= 0x7fffffffu >> CountLeadingZeros(sampleMask);
	} while (sampleMask);
	return (float)count / options.supersampleAlphaCount;
}

float GetTraceVisibility(const TraceOutput *output)
{
	unsigned int mask = ((1u << options.supersampleAlphaCount) - 1u);
	for (unsigned int i = 0; i < output->uniqueHitCount; i++)
		mask &= ~output->hits[i].sampleMask;
	if (!mask)
		return 0.0f;
	return GetHitWeightFromSampleMask(mask);
}

/* Dead-code reconstruction (not original source): TracePointThroughWorld. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 855
void TracePointThroughWorld(const float start[3], const float end[3], TraceWork *work)
{
	TraceSetup(start, end, 0, 0, work);
	TraceWalk_r(0, 0.0, 1.0, work);
}

bool IsPointAboveMap( const float point[3] )
{
    TraceWork trace;
    float end[3];
    end[0] = point[0];
    end[1] = point[1];
    end[2] = point[2] + 262144.0f;
    TracePointThroughWorld( point, end, &trace );
    if ( !trace.out.uniqueHitCount )
        return true;
    const TraceHit *lastHit = &trace.out.hits[trace.out.uniqueHitCount - 1];
#line 825 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
    vassert( lastHit->geoType == TRACE_HIT_WORLD_GEO, "%i, %i", lastHit->geoType, TRACE_HIT_WORLD_GEO );
    if (lastHit->geometry.world->material->material->surfaceFlags & SURF_SKY)
        return true;
    return false;
}

static bool IsPointBelowMap(const float point[3])
{
	TraceWork trace;
	float end[3];
	end[0] = point[0];
	end[1] = point[1];
	end[2] = point[2] - 262144.0f;
	TracePointThroughWorld(point, end, &trace);
	if (!trace.out.uniqueHitCount)
		return true;
	const TraceHit *lastHit = &trace.out.hits[trace.out.uniqueHitCount - 1];
#line 846 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	vassert(lastHit->geoType == TRACE_HIT_WORLD_GEO, "%i, %i", lastHit->geoType, TRACE_HIT_WORLD_GEO);
	const MaterialInfoRaw *material = lastHit->geometry.world->material->material;
	if (material->surfaceFlags & SURF_SKY)
		return true;
	if (material->contents == CONTENTS_SOLID && (material->surfaceFlags & SURF_NODRAW))
		return true;
	return false;
}

bool IsPointUnderGround(const float point[3])
{
	return IsPointBelowMap(point) && !IsPointAboveMap(point);
}

bool IsPointOutsideMapBounds(const float point[3])
{
	return PointInBounds(point, geoGlob.mins, geoGlob.maxs) == 0;
}

/*
=============
IsPointInBrush
=============
*/
static bool IsPointInBrush(const float point[3], unsigned int brushIndex)
{
	const dbrushside_t *side = dbrushsides + geoGlob.firstBrushSide[brushIndex];
	if (point[0] < side[0].u.planeDist + 0.1f || point[0] > side[1].u.planeDist - 0.1f ||
	    point[1] < side[2].u.planeDist + 0.1f || point[1] > side[3].u.planeDist - 0.1f ||
	    point[2] < side[4].u.planeDist + 0.1f || point[2] > side[5].u.planeDist - 0.1f)
		return false;
	for (int i = 6; i < dbrushes[brushIndex].numSides; i++)
	{
		const dplane_t *plane = &dplanes[side[i].u.planeNum];
		float dot = Vec3Dot(plane->normal, point);
		if (dot - plane->dist > -0.1f)
			return false;
	}
	return true;
}

/*
=============
IsPointInAnyOpaqueBrush
=============
*/
bool IsPointInAnyOpaqueBrush(const float point[3])
{
	int nodeIndex = 0;
	do
	{
		const dplane_t *plane = &dplanes[dnodes[nodeIndex].planeNum];
		int side;
		if (Vec3Dot(point, plane->normal) >= plane->dist)
			side = 0;
		else
			side = 1;
		nodeIndex = dnodes[nodeIndex].children[side];
	} while (nodeIndex >= 0);
	unsigned int leafIndex = -1 - nodeIndex;
	int firstBrush = dleafs[leafIndex].firstLeafBrush;
	const int *brushIndices = dleafbrushes + firstBrush;
	unsigned int brushCount = dleafs[leafIndex].leafBrushCount;
	for (unsigned int i = 0; i < brushCount; ++i)
	{
		int brush = brushIndices[i];
		if (!(dshaders[(short)dbrushes[brush].shaderNum].contentFlags & CONTENTS_TRANSLUCENT) &&
		    IsPointInBrush(point, brush))
			return true;
	}
	return false;
}

/*
=============
AabbOnPlaneSide
=============
*/
static int AabbOnPlaneSide(const Aabb *box, const float normal[3], float dist)
{
	float radius = I_fabs(normal[0]) * box->halfSize[0] + I_fabs(normal[1]) * box->halfSize[1] + I_fabs(normal[2]) * box->halfSize[2];
#line 936
	assertWithFloat( radius > 0.0f, radius );
#line 1420
	float d = Vec3Dot(box->midpoint, normal) - dist;
	if (d >= radius)
		return 0;
	if (d <= -radius)
		return 1;
	return 3;
}

void SetTriangleType(LitTriangle *triangle)
{
	if (triangle->normal[2] < 0.5f)
	{
		triangle->type = 2;
		return;
	}
	float center[3] = {0, 0, 0};
	for (int corner = 0; corner < 3; ++corner)
	{
		const float *vertex = geoGlob.worldSpaceXyz[triangle->indices[corner]];
		Vec3Add(center, vertex, center);
	}
	Vec3Scale(center, 1.0f / 3.0f, center);
	for (int axis = 0; axis < 3; ++axis)
		center[axis] -= triangle->normal[axis] * 0.1f;
	if (IsPointBelowMap(center))
		triangle->type = 1;
	else
		triangle->type = 2;
}

void InitGeometry( void )
{
	geoGlob.triangleCount = 0;
	geoGlob.vertexCount = diskVertCount[TRIS_TYPE_LAYERED];
    geoGlob.firstBrushSide = new (std::nothrow) int[numbrushes];
    if ( !geoGlob.firstBrushSide )
        ErrorMsg( "Couldn't allocate %i bytes for first brush sides\n", numbrushes * sizeof( int ) );
    geoGlob.firstBrushSide[0] = 0;
    int brushIndex;
    for ( brushIndex = 1; brushIndex < numbrushes; ++brushIndex )
        geoGlob.firstBrushSide[brushIndex] = dbrushes[brushIndex - 1].numSides + geoGlob.firstBrushSide[brushIndex - 1];
#line 985 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
    vsanityCheck( geoGlob.firstBrushSide[brushIndex - 1] + dbrushes[brushIndex - 1].numSides == static_cast< int >( numbrushsides ), "%i, %i",
        geoGlob.firstBrushSide[brushIndex - 1] + dbrushes[brushIndex - 1].numSides, static_cast< int >( numbrushsides ) );
    for ( int threadIndex = 0; threadIndex < options.threads; ++threadIndex )
    {
#line 990 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
        sanityCheck( geoGlob.hunk[threadIndex].used == 0 );
        geoGlob.hunk[threadIndex].capacity = 0x80000;
        geoGlob.hunk[threadIndex].base = new (std::nothrow) unsigned char[geoGlob.hunk[threadIndex].capacity];
        if ( !geoGlob.hunk[threadIndex].base )
            ErrorMsg( "Couldn't allocate %i bytes for small hunk memory", geoGlob.hunk[threadIndex].capacity );
    }
    ClearBounds( geoGlob.mins, geoGlob.maxs );
}
#line 823


/*
=============
ClassifyTriangle
=============
*/
static int ClassifyTriangle(const LitTriangle *tri, const float plane[4], float epsilon)
{
	bool front = false, back = false;
	for (int i = 0; i < 3; i++)
	{
		const float *v = geoGlob.worldSpaceXyz[tri->indices[i]];
		float dot = Vec3Dot(v, plane);
		float distance = dot - plane[3];
		if (distance > epsilon)
			front = true;
		else if (distance < -epsilon)
			back = true;
	}
	if (front)
	{
		if (back)
			return 3;
		return 0;
	}
	if (back)
		return 1;
	return 2;
}

/*
=============
GetPartitionCost
=============
*/
/* Dead-code reconstruction (not original source): GetPartitionCost. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 852
static int GetPartitionCost(const int sides[4])
{
	return abs(sides[0] - sides[1]) + 2 * (sides[3] + sides[2]);
}

/*
=============
GetTriangleSplitCost
=============
*/
/* Dead-code reconstruction (not original source): GetTriangleSplitCost. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 862
static int GetTriangleSplitCost(const LitTriangle **triangles, int count, const float plane[4], float epsilon, bool allowUnbalanced)
{
	int sides[4];
	memset(sides, 0, sizeof(sides));
	for (int i = 0; i < count; i++)
		++sides[ClassifyTriangle(triangles[i], plane, epsilon)];
	if (allowUnbalanced || (sides[SIDE_FRONT] && sides[SIDE_BACK]))
		return GetPartitionCost(sides);
	return INT_MAX;
}

/*
=============
CompareAxialLimits
=============
*/
static int CompareAxialLimits( const void *a, const void *b )
{
	float delta;

	delta = *(const float *)a - *(const float *)b;
	if ( delta < 0.0f )
		return -1;
	return delta > 0.0f;
}

/*
=============
GetTriBoundsOnAxis
=============
*/
static void GetTriBoundsOnAxis( const LitTriangle *triangle, int axis, float bounds[2] )
{
	int corner;
	float value;

	bounds[0] = geoGlob.worldSpaceXyz[triangle->indices[0]][axis];
	bounds[1] = bounds[0];
	for ( corner = 1; corner < 3; corner++ )
	{
		value = geoGlob.worldSpaceXyz[triangle->indices[corner]][axis];
		if ( bounds[0] > value )
			bounds[0] = value;
		else if ( bounds[1] < value )
			bounds[1] = value;
	}
}

#line 701
/*
=============
ChooseAxialSplitPlane
=============
*/
static int ChooseAxialSplitPlane( const LitTriangle *triangles[], int triCount, float plane[4] )
{
	int bestCost;
	int bestAxis;
	float bestDistance;
	int axis;
	int sideCount[4];
	int countMinMax;
	int countCoplanar;
	int triangleIndex;
	float limits[2];
	float distance;
	float previous;
	float next;
	int nextMin;
	int nextMax;
	int nextPlane;
	int entering;
	int oldOn;
	int balance;
	int cost;

	bestCost = INT_MAX;
	bestAxis = -1;
	bestDistance = 0.0f;
	for ( axis = 0; axis < 3; axis++ )
	{
		countCoplanar = 0;
		countMinMax = 0;
		for ( triangleIndex = 0; triangleIndex < triCount; triangleIndex++ )
		{
			GetTriBoundsOnAxis( triangles[triangleIndex], axis, limits );
			if ( limits[0] == limits[1] )
			{
				geoGlob.trianglePlanes[countCoplanar++] = limits[0];
			}
			else
			{
				geoGlob.triangleMins[countMinMax] = limits[0];
				geoGlob.triangleMaxs[countMinMax++] = limits[1];
			}
		}
#line 1142
		assert( countMinMax <= triCount );
		assert( countCoplanar <= triCount );
		assert( countMinMax + countCoplanar == triCount );
		qsort( geoGlob.triangleMins, countMinMax, sizeof( float ), CompareAxialLimits );
		qsort( geoGlob.triangleMaxs, countMinMax, sizeof( float ), CompareAxialLimits );
		qsort( geoGlob.trianglePlanes, countCoplanar, sizeof( float ), CompareAxialLimits );

#line 765
		sideCount[SIDE_FRONT] = 0;
		sideCount[SIDE_BACK] = triCount;
		sideCount[SIDE_ON] = 0;
		sideCount[SIDE_CROSS] = 0;

		nextMin = 0;
		nextMax = 0;
		nextPlane = 0;
		entering = 0;
		oldOn = 0;

		distance = -131073.0f;
		if ( geoGlob.triangleMins[0] < geoGlob.trianglePlanes[0] )
			next = geoGlob.triangleMins[0];
		else
			next = geoGlob.trianglePlanes[0];

		while ( next < FLT_MAX )
		{
			previous = distance;
			sideCount[SIDE_CROSS] += entering;
			sideCount[SIDE_BACK] -= entering;

			distance = next;
			next = FLT_MAX;
			entering = 0;

			while ( nextMin < countMinMax && geoGlob.triangleMins[nextMin] == distance )
			{
				entering++;
				nextMin++;
			}
			if ( nextMin < countMinMax && geoGlob.triangleMins[nextMin] < next )
				next = geoGlob.triangleMins[nextMin];

			while ( nextMax < countMinMax && geoGlob.triangleMaxs[nextMax] == distance )
			{
				sideCount[SIDE_FRONT]++;
				sideCount[SIDE_CROSS]--;
				nextMax++;
			}
			if ( nextMax < countMinMax && geoGlob.triangleMaxs[nextMax] < next )
				next = geoGlob.triangleMaxs[nextMax];

			sideCount[SIDE_FRONT] += oldOn;
			sideCount[SIDE_ON] -= oldOn;
			oldOn = 0;
			while ( nextPlane < countCoplanar && geoGlob.trianglePlanes[nextPlane] == distance )
			{
				oldOn++;
				nextPlane++;
			}
			sideCount[SIDE_ON] += oldOn;
			sideCount[SIDE_BACK] -= oldOn;
			if ( nextPlane < countCoplanar && geoGlob.trianglePlanes[nextPlane] < next )
				next = geoGlob.trianglePlanes[nextPlane];

#line 1216
			assert( sideCount[SIDE_FRONT] + sideCount[SIDE_BACK] + sideCount[SIDE_CROSS] + sideCount[SIDE_ON] == triCount );
			assert( sideCount[SIDE_FRONT] >= 0 );
			assert( sideCount[SIDE_BACK] >= 0 );
			assert( sideCount[SIDE_CROSS] >= 0 );
			assert( sideCount[SIDE_ON] >= 0 );
			if ( next - distance < 0.002f || distance - previous < 0.002f )
				continue;
			if ( sideCount[SIDE_FRONT] && sideCount[SIDE_BACK] )
			{
				balance = abs( sideCount[SIDE_FRONT] - sideCount[SIDE_BACK] );
				if ( balance <= triCount / 2 )
				{
					cost = GetPartitionCost( sideCount );
					if ( cost < bestCost )
					{
						bestCost = cost;
						bestAxis = axis;
						bestDistance = distance;
					}
				}
			}
		}
	}
	if ( bestAxis >= 0 )
	{
		Vec3Clear( plane );
		plane[bestAxis] = 1.0f;
		plane[3] = bestDistance;
	}
	return bestCost;
}

/* Dead-code reconstruction (not original source): GetLitTrianglePlane. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 306
static void GetLitTrianglePlane( const LitTriangle *triangle, float plane[4] )
{
    Vec3Copy( triangle->normal, plane );
    const float *vertex = geoGlob.worldSpaceXyz[triangle->indices[0]];
    plane[3] = Vec3Dot( vertex, triangle->normal );
}

/*
=============
ChooseBspSplitPlane
=============
*/
static bool ChooseBspSplitPlane(const LitTriangle *triangles[], int count, float plane[4])
{
	if (count <= 16)
		return false;
	int bestCost = ChooseAxialSplitPlane(triangles, count, plane);
	if (count <= 128)
	{
		for (int triangle = 0; triangle < count; ++triangle)
		{
			float candidate[4];
			GetLitTrianglePlane(triangles[triangle], candidate);
			int cost = GetTriangleSplitCost(triangles, count, candidate, 0.001f, 0);
			if (bestCost > cost)
			{
				bestCost = cost;
				Vec4Copy(candidate, plane);
			}
		}
	}
	return bestCost < INT_MAX;
}

#line 1281
/*
=============
MakeBspLeaf
=============
*/
static int MakeBspLeaf( const LitTriangle *triRefs[], int triCount )
{
	int leafIndex;
	LightingBspLeaf *leaf;

	assert( triRefs );
	assert( triCount );
	if ( geoGlob.triRefCount + triCount > geoGlob.triRefCapacity )
		ErrorMsg( "Ran out of triangle refs.\nThis can happen in a big map with simple geometry and default blocksize.\nTry using -blocksize 0 in cod2map." );

	assertWithInt( geoGlob.bspLeafCount < MAX_LIGHTING_BSP_LEAFS, geoGlob.bspLeafCount );
	leafIndex = geoGlob.bspLeafCount++;
	leaf = &geoGlob.bspLeaves[leafIndex];
	leaf->triangleCount = triCount;
	leaf->firstTriangleRef = geoGlob.triRefCount;
	geoGlob.triRefCount += triCount;
	memcpy( &geoGlob.triangleRefs[leaf->firstTriangleRef], triRefs, sizeof( *triRefs ) * triCount );
	return -2 - leafIndex;
}

#line 900
/*
=============
SortTriListOnPlaneSide
=============
*/
static int SortTriListOnPlaneSide(const float plane[4], float epsilon, int side, const LitTriangle *triangles[], int count)
{
	int i = 0;
	while (i < count)
	{
		if (ClassifyTriangle(triangles[i], plane, epsilon) == side)
			++i;
		else
		{
			const LitTriangle *last = triangles[--count];
			triangles[count] = triangles[i];
			triangles[i] = last;
		}
	}
	return count;
}

/*
=============
ExtendBsp_r
=============
*/
static int ExtendBsp_r(int index, const LitTriangle *triangles[], int count)
{
	if (!count)
		return -1;
	LightingBspNode *node;
	if (index < 0)
	{
		index = geoGlob.bspNodeCount;
		node = &geoGlob.bspNodes[index];
		if (geoGlob.bspNodeCount == 262144 || !ChooseBspSplitPlane(triangles, count, node->plane))
			return MakeBspLeaf(triangles, count);
		node->children[0] = -1;
		node->children[1] = -1;
		++geoGlob.bspNodeCount;
	}
	else
		node = &geoGlob.bspNodes[index];
	for (int childIndex = 0; childIndex < 2; ++childIndex)
	{
		int first = SortTriListOnPlaneSide(node->plane, 0.001f, 1 - childIndex, triangles, count);
		node->children[childIndex] = ExtendBsp_r(node->children[childIndex], triangles + first, count - first);
	}
	return index;
}

/*
=============
CompleteBsp
=============
*/
static void CompleteBsp( void )
{
	const LitTriangle **triangles;
	int count;
	int triangleIndex;
	const LitTriangle *triangle;
	const MaskedMaterial *si;

	triangles = new (std::nothrow) const LitTriangle *[geoGlob.triangleCount];
	if ( !triangles )
		ErrorMsg( "Couldn't allocate %i bytes for triangle refs\n", sizeof( *triangles ) * geoGlob.triangleCount );
	count = 0;
	for ( triangleIndex = 0; triangleIndex < geoGlob.triangleCount; triangleIndex++ )
	{
		triangle = &geoGlob.triangles[triangleIndex];
		if ( triangle->modelIndex )
			continue;
		si = triangle->material;
		if ( (si->material->surfaceFlags & SURF_SKY) || ( !(si->material->surfaceFlags & SURF_NOCASTSHADOW) && ( (si->material->toolFlags & MATERIAL_TOOLFLAG_MODE_MASK) == MATERIAL_TOOLFLAG_OPAQUE_SHADOW_MODE || si->alphaMask ) ) )
			triangles[count++] = triangle;
	}
	geoGlob.triangleMins = new (std::nothrow) float[count];
	geoGlob.triangleMaxs = new (std::nothrow) float[count];
	geoGlob.trianglePlanes = new (std::nothrow) float[count];
	if ( !geoGlob.triangleMins || !geoGlob.triangleMaxs || !geoGlob.trianglePlanes )
		ErrorMsg( "Couldn't allocate %i bytes for triangle bounds\n", 3 * sizeof( float ) * count );
	ExtendBsp_r( 0, triangles, count );
	delete[] geoGlob.trianglePlanes;
	delete[] geoGlob.triangleMaxs;
	delete[] geoGlob.triangleMins;
	delete[] triangles;
}

#line 1003
/*
=============
CopyBspNode
=============
*/
static void CopyBspNode( const dnode_t *dnode, LightingBspNode *bspNode )
{
#line 1412 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	assert( dnode );
	assert( bspNode );
	Vec3Copy( dplanes[dnode->planeNum].normal, bspNode->plane );
	bspNode->plane[3] = dplanes[dnode->planeNum].dist;
	bspNode->children[0] = dnode->children[0];
	bspNode->children[1] = dnode->children[1];
}

#line 1015
/*
=============
InitialBsp
=============
*/
static void InitialBsp( void )
{
	int nodeIndex;

#line 1426 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	assert( geoGlob.bspNodes );
	geoGlob.bspNodeCount = numnodes;
	for ( nodeIndex = 0; nodeIndex < geoGlob.bspNodeCount; nodeIndex++ )
		CopyBspNode( &dnodes[nodeIndex], &geoGlob.bspNodes[nodeIndex] );
}

#line 1029
/*
=============
ForEachAreaInTriangle
=============
*/
static void ForEachAreaInTriangle( LitTriangle *triangle, int subdivisionCount, AreaCallback callback, void *userData )
{
	float xyz[4][MAX_VERTS_PER_POLY + 4][3];
	float points[4][MAX_VERTS_PER_POLY + 4][2];
	float mins[2];
	float maxs[2];
	int corner;
	int sBase;
	int tBase;
	int sCount;
	int tCount;
	float step;

	ClearBounds2D( mins, maxs );
	for ( corner = 0; corner < 3; corner++ )
	{
		Vec2Scale( diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[corner]].lightmap, 512.0f, points[0][corner] );
		AddPointToBounds2D( points[0][corner], mins, maxs );
		Vec3Copy( geoGlob.worldSpaceXyz[triangle->indices[corner]], xyz[0][corner] );
	}
#line 1456 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	assertMsg( mins[0] >= 0 && maxs[0] <= LMAP_WIDTH_MIN && mins[0] <= maxs[0], va( "%g %g", mins[0], maxs[0] ) );
	assertMsg( mins[1] >= 0 && maxs[1] <= LMAP_HEIGHT_MIN && mins[1] <= maxs[1], va( "%g %g", mins[1], maxs[1] ) );
	subdivisionCount *= 2;

	sBase = (int)(float)floor( mins[0] * subdivisionCount );
	tBase = (int)(float)floor( mins[1] * subdivisionCount );
	sCount = (int)(float)ceil( maxs[0] * subdivisionCount ) - sBase;
	tCount = (int)(float)ceil( maxs[1] * subdivisionCount ) - tBase;

	assertWithInt( sBase >= 0 && sBase < LMAP_WIDTH_MAX * subdivisionCount, sBase );
	assertWithInt( tBase >= 0 && tBase < LMAP_HEIGHT_MAX * subdivisionCount, tBase );
	assertMsg( sBase + sCount >= 0 && sBase + sCount <= LMAP_WIDTH_MAX * subdivisionCount, va( "%i %i", sBase, sCount ) );
	assertMsg( tBase + sCount >= 0 && tBase + sCount <= LMAP_HEIGHT_MAX * subdivisionCount, va( "%i %i", tBase, tCount ) );

	step = 1.0f / subdivisionCount;
	ForEach2dArea( points, 3, sCount, tCount, sBase * step, tBase * step, step, step, callback, userData );
}

#line 1476
/*
=============
GetClampedAreaX2
=============
*/
static float GetClampedAreaX2( float areaX2, float maxAreaX2 )
{
    return I_fmax( 0, I_fmin( areaX2, maxAreaX2 ) );
}

/*
=============
AddAreaToLightingSample
=============
*/
static void AddAreaToLightingSample( float area, const float centroid[2], const float coords[][2], int count, void *user, int areaIndex )
{
	const LitTriangle *triangle;
	LightingSubSample subSample;

	triangle = (const LitTriangle *)user;
	GetLightingSubSample( triangle->lightmapIndex, centroid[0] * 2.0f, centroid[1] * 2.0f, &subSample );
	AcquireThreadLock( subSample.sample );
	subSample.sample->areaX2 += area;
	subSample.sample->subarea[subSample.y][subSample.x] += area;
	ReleaseThreadLock( subSample.sample );
}

static void LookupTextureColor( float areaX2, const float centroid[2], const float points[][2], int count, void *userData, int areaIndex )
{
    TextureColorAccumulator *accumulator = (TextureColorAccumulator *)userData;
    const MaskedMaterial *mskMtl = accumulator->material;
    int s = ((int)centroid[0] & (mskMtl->maskWidth - 1)) / 4;
    int t = ((int)centroid[1] & (mskMtl->maskHeight - 1)) / 4;
    int pixel = s + t * (mskMtl->maskWidth / 4);
#line 1512 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
    iassert( mskMtl->colorMask );
    accumulator->color[0] += areaX2 * Degamma( ((const byte (*)[3])mskMtl->colorMask)[pixel][0] * (1.0f / 255.0f) );
    accumulator->color[1] += areaX2 * Degamma( ((const byte (*)[3])mskMtl->colorMask)[pixel][1] * (1.0f / 255.0f) );
    accumulator->color[2] += areaX2 * Degamma( ((const byte (*)[3])mskMtl->colorMask)[pixel][2] * (1.0f / 255.0f) );
    accumulator->area += areaX2;
}

static void GetAverageTextureColor(const SampleColorThreadData *data, const float polygon[][2], int pointCount, float color[3])
{
	float textureBuffers[4][MAX_VERTS_PER_POLY + 4][2];
	float minimum[2], maximum[2];
	ClearBounds2D(minimum, maximum);
	for (int i = 0; i < pointCount; ++i)
	{
		textureBuffers[0][i][0] = Vec2Dot(polygon[i], data->texMapping[0]) + data->texMapping[0][2];
		textureBuffers[0][i][1] = Vec2Dot(polygon[i], data->texMapping[1]) + data->texMapping[1][2];
		AddPointToBounds2D(textureBuffers[0][i], minimum, maximum);
	}
	float minX = floorf(minimum[0]);
	float stepX = I_fmax(1.0f, ::ceilf((maximum[0] - minX) * 0.25f));
	int width = (int)::ceilf((maximum[0] - minX) / stepX);
	float minY = floorf(minimum[1]);
	float stepY = I_fmax(1.0f, ::ceilf((maximum[1] - minY) * 0.25f));
	int height = (int)::ceilf((maximum[1] - minY) / stepY);
	TextureColorAccumulator accumulator;
	accumulator.area = 0;
	Vec3Clear(accumulator.color);
	accumulator.material = data->triangle->material;
	ForEach2dArea(textureBuffers, pointCount, width, height, minX, minY, stepX, stepY, LookupTextureColor, &accumulator);
	if (accumulator.area > 0)
		Vec3Scale(accumulator.color, 1.0f / accumulator.area, color);
	else
		Vec3Set(color, 1.0f, 1.0f, 1.0f);
}

static void AddColorToLightingSample( float areaX2, const float centroid[2], const float points[][2], int count, void *userData, int areaIndex )
{
    const SampleColorThreadData *data = (const SampleColorThreadData *)userData;
    LightingSample *sample = GetLightingSample( data->triangle->lightmapIndex, (int)floorf( centroid[0] ), (int)floorf( centroid[1] ) );
#line 1576 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
    iassert( sample->vars );
    assertWithFloat( sample->areaX2 > 0.0f, sample->areaX2 );
    float fraction = GetClampedAreaX2( areaX2, sample->areaX2 ) / sample->areaX2;
    float color[3];
    GetAverageTextureColor( data, points, count, color );
    AcquireThreadLock( sample );
    Vec3Mad( sample->vars->color, fraction, color, sample->vars->color );
    ReleaseThreadLock( sample );
}

/*
=============
MakeBasisOrthonormal
=============
*/
static void MakeBasisOrthonormal( float basis[3][3] )
{
	Vec3Normalize( basis[0] );
	Vec3Mad( basis[1], -Vec3Dot( basis[1], basis[0] ), basis[0], basis[1] );
	Vec3Normalize( basis[1] );
	float dot = Vec3Dot( basis[2], basis[0] );
	Vec3Mad( basis[2], -dot, basis[0], basis[2] );
	dot = Vec3Dot( basis[2], basis[1] );
	Vec3Mad( basis[2], -dot, basis[1], basis[2] );
	Vec3Normalize( basis[2] );
}

/*
=============
GetVectorFromCoords
=============
*/
static void GetVectorFromCoords( const VectorFromCoordinates *mapping, const float coords[2], float output[3] )
{
	Vec3MadMad( mapping->origin, coords[0], mapping->x, coords[1], mapping->y, output );
}

#line 1119
/*
=============
FindLightingTransfersFromSample
=============
*/
static void SuppressLightingSubSample(LightingSubSample *subsample, float area, float subarea)
{
	AcquireThreadLock(subsample->sample);
	subsample->sample->areaX2 -= area;
	subsample->sample->subarea[subsample->y][subsample->x] -= subarea;
	ReleaseThreadLock(subsample->sample);
}

static void FindLightingTransfersFromSample( float areaX2, const float centroid[2], const float coords[][2], int count, void *userData, int sampleIndex )
{
    TransferThreadData *data;
    LightingSubSample subSample;
    float subArea, sampleArea;
    float point[3], basis[3][3], sampleX[3], sampleY[3];
#line 1636 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
    assertWithFloat( areaX2 > 0, areaX2 );
    iassert( userData );
    data = (TransferThreadData *)userData;
    iassert( !IS_NAN(centroid[0]) );
    iassert( !IS_NAN(centroid[1]) );
    GetLightingSubSample( data->lightmapIndex, centroid[0] * 2, centroid[1] * 2, &subSample );
    LightingSample *sample = subSample.sample;
    subArea = GetClampedAreaX2( areaX2, sample->subarea[subSample.y][subSample.x] );
    if ( subArea == 0.0f )
        return;
    sampleArea = GetClampedAreaX2( areaX2, sample->areaX2 );
    GetVectorFromCoords( &data->point, centroid, point );
    GetVectorFromCoords( &data->tangent, centroid, basis[0] );
    GetVectorFromCoords( &data->binormal, centroid, basis[1] );
    GetVectorFromCoords( &data->normal, centroid, basis[2] );
#line 1655
    assertVec3NotNaN( basis[0] );
    assertVec3NotNaN( basis[1] );
    assertVec3NotNaN( basis[2] );
    MakeBasisOrthonormal( basis );
#line 1661
    assertVec3NotNaN( basis[0] );
    assertVec3NotNaN( basis[1] );
    assertVec3NotNaN( basis[2] );
    float radius = sqrt( subArea * 0.125f ) * 0.75f;
    Vec3Scale( data->point.x, radius, sampleX );
    Vec3Scale( data->point.y, radius, sampleY );
    int primaryLightIndex = geoGlob.triangles[data->triangleIndex].primaryLightIndex;
    if ( options.relight )
    {
        if ( WasSuppressedLightingSubSample( data->triangleIndex, sampleIndex ) )
            SuppressLightingSubSample( &subSample, sampleArea, subArea );
        else
            FindLightingTransfers( data->threadIndex, primaryLightIndex, point, sampleX, sampleY, basis, sampleArea, subArea, &subSample );
    }
    else if ( !FindLightingTransfers( data->threadIndex, primaryLightIndex, point, sampleX, sampleY, basis, sampleArea, subArea, &subSample ) )
    {
        SuppressLightingSubSample( &subSample, sampleArea, subArea );
        RememberSuppressedLightingSubSample( data->threadIndex, data->triangleIndex, sampleIndex );
    }
}

/*
=============
AddLightingAreaForTri
=============
*/
static void AddLightingAreaForTri( int triangleIndex, int thread )
{
	LitTriangle *triangle;

	triangle = &geoGlob.triangles[triangleIndex];
	if ( triangle->lightmapIndex != LIGHTMAP_NONE )
		ForEachAreaInTriangle( triangle, 1, AddAreaToLightingSample, triangle );
}

static void SetColorForTri(int triangleIndex, int threadIndex)
{
	LitTriangle *triangle = &geoGlob.triangles[triangleIndex];
	if (triangle->lightmapIndex == LIGHTMAP_NONE || !triangle->material->colorMask)
		return;
	float planeNormal[3] = {0, 0, 1};
	float texture[3][2], lightmap[3][3];
	LinearMappingSolver solver;
	SampleColorThreadData data;
	float coefficients[4];
	for (int corner = 0; corner < 3; ++corner)
	{
		const DiskGfxVertex *vertex = &diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[corner]];
		lightmap[corner][0] = vertex->lightmap[0] * 512.0f;
		lightmap[corner][1] = vertex->lightmap[1] * 512.0f;
		lightmap[corner][2] = 0;
		texture[corner][0] = vertex->st[0] * triangle->material->maskWidth;
		texture[corner][1] = vertex->st[1] * triangle->material->maskHeight;
	}
	if (!SetupLinearMapping(planeNormal, lightmap[0], lightmap[1], lightmap[2], &solver))
		return;
	data.triangle = triangle;
	for (int axis = 0; axis < 2; ++axis)
	{
		SolveLinearMapping(&solver, texture[0][axis], texture[1][axis], texture[2][axis], coefficients);
		data.texMapping[axis][0] = coefficients[0];
		data.texMapping[axis][1] = coefficients[1];
		data.texMapping[axis][2] = coefficients[3];
	}
	ForEachAreaInTriangle(triangle, 1, AddColorToLightingSample, &data);
}

/*
=============
GetTextureToWorldMappings
=============
*/
static bool GetTextureToWorldMappings( LitTriangle *triangle, TransferThreadData *data )
{
	float planeNormal[3];
	float lightmap[3][3];
	float tangent[3][3];
	float binormal[3][3];
	float normal[3][3];
	const float *world[3];
	int corner;
	LinearMappingSolver solver;
	int axis;
	float coefficients[4];

	planeNormal[0] = 0.0f;
	planeNormal[1] = 0.0f;
	planeNormal[2] = 1.0f;
	for ( corner = 0; corner < 3; corner++ )
	{
		const DiskGfxVertex *vertex = &diskGfxVertices[TRIS_TYPE_LAYERED][triangle->indices[corner]];
		lightmap[corner][0] = vertex->lightmap[0] * LMAP_WIDTH_MIN;
		lightmap[corner][1] = vertex->lightmap[1] * LMAP_HEIGHT_MIN;
		lightmap[corner][2] = 0.0f;
		world[corner] = geoGlob.worldSpaceXyz[triangle->indices[corner]];
		OrientationDirToWorldDir( &geoGlob.modelOrientation[triangle->modelIndex], vertex->tangent, tangent[corner] );
		OrientationDirToWorldDir( &geoGlob.modelOrientation[triangle->modelIndex], vertex->binormal, binormal[corner] );
		OrientationDirToWorldDir( &geoGlob.modelOrientation[triangle->modelIndex], vertex->normal, normal[corner] );
	}
	if ( !SetupLinearMapping( planeNormal, lightmap[0], lightmap[1], lightmap[2], &solver ) )
		return false;
	for ( axis = 0; axis < 3; axis++ )
	{
		SolveLinearMapping( &solver, world[0][axis], world[1][axis], world[2][axis], coefficients );
		data->point.origin[axis] = coefficients[3];
		data->point.x[axis] = coefficients[0];
		data->point.y[axis] = coefficients[1];
		SolveLinearMapping( &solver, tangent[0][axis], tangent[1][axis], tangent[2][axis], coefficients );
		data->tangent.origin[axis] = coefficients[3];
		data->tangent.x[axis] = coefficients[0];
		data->tangent.y[axis] = coefficients[1];
		SolveLinearMapping( &solver, binormal[0][axis], binormal[1][axis], binormal[2][axis], coefficients );
		data->binormal.origin[axis] = coefficients[3];
		data->binormal.x[axis] = coefficients[0];
		data->binormal.y[axis] = coefficients[1];
		SolveLinearMapping( &solver, normal[0][axis], normal[1][axis], normal[2][axis], coefficients );
		data->normal.origin[axis] = coefficients[3];
		data->normal.x[axis] = coefficients[0];
		data->normal.y[axis] = coefficients[1];
	}
	return true;
}

/*
=============
ForEachLightTransfer
=============
*/
static void ForEachLightTransfer( int triangleIndex, int threadIndex, int subdivision, AreaCallback callback )
{
	LitTriangle *triangle;
	TransferThreadData data;

	triangle = &geoGlob.triangles[triangleIndex];
	if ( triangle->lightmapIndex == LIGHTMAP_NONE )
		return;
	if ( TriangleHasDegenerateLightmapCoords( triangle ) )
		return;
	if ( !GetTextureToWorldMappings( triangle, &data ) )
		return;
	data.threadIndex = threadIndex;
	data.triangleIndex = triangleIndex;
	data.lightmapIndex = triangle->lightmapIndex;
	ForEachAreaInTriangle( triangle, subdivision, callback, &data );
}

/*
=============
GetTransfersForTri
=============
*/
static void GetTransfersForTri( int triangleIndex, int threadIndex )
{
	ForEachLightTransfer( triangleIndex, threadIndex, options.superSample, FindLightingTransfersFromSample );
}

/*
=============
SetLightingSampleAreas
=============
*/
void SetLightingSampleAreas( int threads )
{
	ForEachQuantum( geoGlob.triangleCount, AddLightingAreaForTri, threads );
}

void SetLightingSampleColors(int threads)
{
	ForEachQuantum(geoGlob.triangleCount, SetColorForTri, threads);
}


/*
=============
BuildLightTransfers
=============
*/
void BuildLightTransfers( int threads )
{
	ForEachQuantum( geoGlob.triangleCount, GetTransfersForTri, threads );
}

/*
=============
ForEachLightmapPixel
=============
*/
static void ForEachLightmapPixel( int triangleIndex, int thread )
{
	LitTriangle *triangle;

	triangle = &geoGlob.triangles[triangleIndex];
	if ( triangle->lightmapIndex != LIGHTMAP_NONE )
		ForEachAreaInTriangle( triangle, geoGlob.sampleSubdivision, geoGlob.sampleCallback, &triangle->lightmapIndex );
}

/*
=============
ForEachLightmapPixelInPoly
=============
*/
void ForEachLightmapPixelInPoly( AreaCallback callback, int subdivision, int threads )
{
	geoGlob.sampleCallback = callback;
	geoGlob.sampleSubdivision = subdivision;
	ForEachQuantum( geoGlob.triangleCount, ForEachLightmapPixel, threads );
}

/*
=============
DoesTriangleOverlapAxis
=============
*/
static bool DoesTriangleOverlapAxis(float p0, float p1, float p2, float radius)
{
	if (p0 > radius)
		return p1 < radius || p2 < radius;
	radius = -radius;
	if (p0 < radius)
		return p1 > radius || p2 > radius;
	return true;
}

/*
=============
DoesTriangleIntersectBox
=============
*/
static bool DoesTriangleIntersectBox(const LitTriangle *triangle, const Aabb *bounds)
{
	float vertices[3][3], edges[3][3];
	for (int axis = 0; axis < 3; ++axis)
	{
		vertices[0][axis] = geoGlob.worldSpaceXyz[triangle->indices[0]][axis] - bounds->midpoint[axis];
		vertices[1][axis] = geoGlob.worldSpaceXyz[triangle->indices[1]][axis] - bounds->midpoint[axis];
		vertices[2][axis] = geoGlob.worldSpaceXyz[triangle->indices[2]][axis] - bounds->midpoint[axis];
		if (!DoesTriangleOverlapAxis(vertices[0][axis], vertices[1][axis], vertices[2][axis], bounds->halfSize[axis]))
			return false;
	}
	Vec3Sub(vertices[1], vertices[0], edges[0]);
	float radius = fabs(triangle->normal[0]) * bounds->halfSize[0] +
	               fabs(triangle->normal[1]) * bounds->halfSize[1] +
	               fabs(triangle->normal[2]) * bounds->halfSize[2];
	if (fabs(Vec3Dot(vertices[0], triangle->normal)) > radius)
		return false;
	Vec3Sub(vertices[2], vertices[1], edges[1]);
	Vec3Sub(vertices[0], vertices[2], edges[2]);
	{
		float p0 = vertices[0][2] * vertices[1][1] - vertices[0][1] * vertices[1][2];
		float p1 = edges[0][1] * vertices[2][2] - edges[0][2] * vertices[2][1];
		float extent = fabs(edges[0][2]) * bounds->halfSize[1] + fabs(edges[0][1]) * bounds->halfSize[2];
		if (I_fmin(p0, p1) > extent || I_fmax(p0, p1) < -extent)
			return false;
	}
	{
		float p1 = vertices[2][1] * vertices[1][2] - vertices[2][2] * vertices[1][1];
		float p2 = edges[1][1] * vertices[0][2] - edges[1][2] * vertices[0][1];
		float extent = fabs(edges[1][2]) * bounds->halfSize[1] + fabs(edges[1][1]) * bounds->halfSize[2];
		if (I_fmin(p1, p2) > extent || I_fmax(p1, p2) < -extent)
			return false;
	}
	{
		float p2 = vertices[0][1] * vertices[2][2] - vertices[0][2] * vertices[2][1];
		float p0 = edges[2][1] * vertices[1][2] - edges[2][2] * vertices[1][1];
		float extent = fabs(edges[2][2]) * bounds->halfSize[1] + fabs(edges[2][1]) * bounds->halfSize[2];
		if (I_fmin(p2, p0) > extent || I_fmax(p2, p0) < -extent)
			return false;
	}
	{
		float p0 = vertices[1][2] * vertices[0][0] - vertices[1][0] * vertices[0][2];
		float p1 = edges[0][2] * vertices[2][0] - edges[0][0] * vertices[2][2];
		float extent = fabs(edges[0][0]) * bounds->halfSize[2] + fabs(edges[0][2]) * bounds->halfSize[0];
		if (I_fmin(p0, p1) > extent || I_fmax(p0, p1) < -extent)
			return false;
	}
	{
		float p1 = vertices[2][2] * vertices[1][0] - vertices[2][0] * vertices[1][2];
		float p2 = edges[1][2] * vertices[0][0] - edges[1][0] * vertices[0][2];
		float extent = fabs(edges[1][0]) * bounds->halfSize[2] + fabs(edges[1][2]) * bounds->halfSize[0];
		if (I_fmin(p1, p2) > extent || I_fmax(p1, p2) < -extent)
			return false;
	}
	{
		float p2 = vertices[0][2] * vertices[2][0] - vertices[0][0] * vertices[2][2];
		float p0 = edges[2][2] * vertices[1][0] - edges[2][0] * vertices[1][2];
		float extent = fabs(edges[2][0]) * bounds->halfSize[2] + fabs(edges[2][2]) * bounds->halfSize[0];
		if (I_fmin(p2, p0) > extent || I_fmax(p2, p0) < -extent)
			return false;
	}
	{
		float p0 = vertices[1][0] * vertices[0][1] - vertices[1][1] * vertices[0][0];
		float p1 = edges[0][0] * vertices[2][1] - edges[0][1] * vertices[2][0];
		float extent = fabs(edges[0][1]) * bounds->halfSize[0] + fabs(edges[0][0]) * bounds->halfSize[1];
		if (I_fmin(p0, p1) > extent || I_fmax(p0, p1) < -extent)
			return false;
	}
	{
		float p1 = vertices[2][0] * vertices[1][1] - vertices[2][1] * vertices[1][0];
		float p2 = edges[1][0] * vertices[0][1] - edges[1][1] * vertices[0][0];
		float extent = fabs(edges[1][1]) * bounds->halfSize[0] + fabs(edges[1][0]) * bounds->halfSize[1];
		if (I_fmin(p1, p2) > extent || I_fmax(p1, p2) < -extent)
			return false;
	}
	{
		float p2 = vertices[0][0] * vertices[2][1] - vertices[0][1] * vertices[2][0];
		float p0 = edges[2][0] * vertices[1][1] - edges[2][1] * vertices[1][0];
		float extent = fabs(edges[2][1]) * bounds->halfSize[0] + fabs(edges[2][0]) * bounds->halfSize[1];
		if (I_fmin(p2, p0) > extent || I_fmax(p2, p0) < -extent)
			return false;
	}
	return true;
}
#line 1536

/*
=============
AddUniqueTriangle
=============
*/
/* Dead-code reconstruction (not original source): AddUniqueTriangle. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1542
static int AddUniqueTriangle(const LitTriangle *triangle, const LitTriangle **triangles, int count)
{
	for (int i = 0; i < count; ++i)
		if (triangles[i] == triangle)
			return count;
	triangles[count] = triangle;
	return count + 1;
}


/*
=============
FindLeafTrianglesInBox
=============
*/
static int FindLeafTrianglesInBox(LitTriangle *triangles[], int count, const Aabb *box, const LitTriangle *out[], int outCount, int maxCount)
{
	for (int i = 0; i < count; i++)
	{
		if (outCount >= maxCount)
			break;
		if (!DoesTriangleIntersectBox(triangles[i], box))
			continue;
		outCount = AddUniqueTriangle(triangles[i], out, outCount);
	}
	return outCount;
}

/*
=============
FindTrianglesInBox_r
=============
*/
static int FindTrianglesInBox_r(int index, const Aabb *box, const LitTriangle *out[], int count, int maxCount)
{
	while (index >= 0)
	{
		const LightingBspNode *node = &geoGlob.bspNodes[index];
		const float *plane = node->plane;
		int side = AabbOnPlaneSide(box, plane, plane[3]);
		if (side == 0)
			index = node->children[0];
		else
		{
			if (side == 3)
				count = FindTrianglesInBox_r(node->children[0], box, out, count, maxCount);
			index = node->children[1];
		}
	}
	if (index != -1)
	{
		const LightingBspLeaf *leaf = &geoGlob.bspLeaves[-2 - index];
		return FindLeafTrianglesInBox(geoGlob.triangleRefs + leaf->firstTriangleRef, leaf->triangleCount, box, out, count, maxCount);
	}
	return count;
}

/*
=============
FindTrianglesInBox
=============
*/
/* Dead-code reconstruction (not original source): FindTrianglesInBox. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1674
static int FindTrianglesInBox(const Aabb *box, const LitTriangle **out, int maxCount)
{
	return FindTrianglesInBox_r(0, box, out, 0, maxCount);
}

/*
=============
GridBsp_NewNode
=============
*/
static GridBspNode *GridBsp_NewNode(GridBspNode *parent, const LitTriangle *triangles[], int count, SmallHunk *hunk)
{
	GridBspNode *node = (GridBspNode *)SmallHunk_Alloc(hunk, offsetof(GridBspNode, tris) + count * sizeof(LitTriangle *));
	if (!node)
		ErrorMsg("Out of memory");
	memset(node, 0, offsetof(GridBspNode, tris));
	node->parent = parent;
	node->triangleCount = count;
	if (count)
		memcpy(node->tris, triangles, count * sizeof(LitTriangle *));
	return node;
}

/*
=============
GridBsp_BuildTree_r
=============
*/
static GridBspNode *GridBsp_BuildTree_r(GridBspNode *parent, const LitTriangle *triangles[], int count, SmallHunk *hunk)
{
	if (!count)
		return GridBsp_NewNode(parent, triangles, 0, hunk);
	int bestTriIndex = -1, bestCost = INT_MAX;
	float bestPlane[4];
	for (int i = 0; i < count; ++i)
	{
		float plane[4];
		Vec3Copy(triangles[i]->normal, plane);
		const float *vertex = geoGlob.worldSpaceXyz[triangles[i]->indices[0]];
		plane[3] = Vec3Dot(vertex, plane);
		int cost = GetTriangleSplitCost(triangles, count, plane, 0.1f, 1);
		if (bestCost > cost)
		{
			bestCost = cost;
			bestTriIndex = i;
			Vec4Copy(plane, bestPlane);
		}
	}
#line 2112
	assert(bestTriIndex >= 0);
#line 1654
	const LitTriangle *splitTriangle = triangles[bestTriIndex];
	triangles[bestTriIndex] = triangles[0];
	triangles[0] = splitTriangle;
	int coplanar = 1 + SortTriListOnPlaneSide(bestPlane, 0.1f, SIDE_ON, triangles + 1, count - 1);
	GridBspNode *node = GridBsp_NewNode(parent, triangles, coplanar, hunk);
	triangles += coplanar;
	count -= coplanar;
	for (int side = 0; side < 2; ++side)
	{
		int start = SortTriListOnPlaneSide(bestPlane, 0.1f, side, triangles, count);
		const LitTriangle **childTriangles = triangles + start;
		int childCount = count - start;
		GridBspNode *child = GridBsp_BuildTree_r(node, childTriangles, childCount, hunk);
		node->children[side] = child;
	}
	return node;
}


/*
=============
GridBsp_HasLink
=============
*/
/* Dead-code reconstruction (not original source): GridBsp_HasLink. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1556
static bool GridBsp_HasLink(GridBspNode *node0, GridBspNode *node1)
{
	for (GridBspLink *link = node0->links; link; link = link->next)
		if (link->node == node1)
			return true;
	return false;
}

/*
=============
GridBsp_AddLink
=============
*/
/* Dead-code reconstruction (not original source): GridBsp_AddLink. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1684
static void GridBsp_AddLink(GridBspNode *node0, GridBspNode *node1, SmallHunk *hunk)
{
	GridBspLink *link = (GridBspLink *)SmallHunk_Alloc(hunk, sizeof(GridBspLink));
	link->node = node1;
	link->next = node0->links;
	node0->links = link;
}

/*
=============
GridBsp_FilterPortalWindingToLeafLinks_r
=============
*/
static void GridBsp_FilterPortalWindingToLeafLinks_r(GridBspNode *node0, GridBspNode *node1, winding_t *w, SmallHunk *hunk)
{
	float plane[4];
	winding_t *front, *back;
#line 2185 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	iassert(node0);
	iassert(node1);
	iassert(w);
	for (;;)
	{
		while (node0->triangleCount)
		{
			GetLitTrianglePlane(node0->tris[0], plane);
			ClipWindingEpsilon(w, plane, plane[3], 0.1f, &front, &back, qfalse);
			FreeWinding(w);
			if (front)
			{
				if (back)
					GridBsp_FilterPortalWindingToLeafLinks_r(node0->children[0], node1, back, hunk);
				w = front;
				node0 = node0->children[1];
			}
			else
			{
				w = back;
				node0 = node0->children[0];
			}
#line 2209 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
			iassert(node0);
			iassert(w);
		}
		if (!node1->triangleCount)
			break;
		GridBspNode *swap = node0;
		node0 = node1;
		node1 = swap;
	}
	FreeWinding(w);
	if (GridBsp_HasLink(node0, node1))
		return;
	GridBsp_AddLink(node0, node1, hunk);
	GridBsp_AddLink(node1, node0, hunk);
}

/*
=============
GetLitTriangleSidePlane
=============
*/
static void GetLitTriangleSidePlane(const LitTriangle *tri, int ptIndexPrev, int ptIndex, float sidePlane[4])
{
	vec3_t edge;
	Vec3Sub(geoGlob.worldSpaceXyz[tri->indices[ptIndex]],
	        geoGlob.worldSpaceXyz[tri->indices[ptIndexPrev]], edge);
	Vec3Cross(tri->normal, edge, sidePlane);
	Vec3Normalize(sidePlane);
	sidePlane[3] = Vec3Dot(geoGlob.worldSpaceXyz[tri->indices[ptIndexPrev]], sidePlane);
}

/*
=============
GridBsp_FindLinksForWinding_r
=============
*/
static void GridBsp_FindLinksForWinding_r(GridBspNode *node, int triangleIndex, winding_t *winding, SmallHunk *hunk)
{
	float sidePlane[4];
	winding_t *front, *back;

	if (triangleIndex == node->triangleCount)
	{
		GridBsp_FilterPortalWindingToLeafLinks_r(node->children[0], node->children[1], winding, hunk);
		return;
	}
	const LitTriangle *tri = node->tris[triangleIndex];
	int ptIndexPrev = 2;
	for (int ptIndex = 0; ptIndex < 3 && winding; ++ptIndex)
	{
		GetLitTriangleSidePlane(tri, ptIndexPrev, ptIndex, sidePlane);
#line 2264
		vassert( Vec3Dot( geoGlob.worldSpaceXyz[tri->indices[3 - ptIndexPrev - ptIndex]], sidePlane ) - sidePlane[3] <= EQUAL_EPSILON, "%g, %g", (float)(Vec3Dot( geoGlob.worldSpaceXyz[tri->indices[3 - ptIndexPrev - ptIndex]], sidePlane ) - sidePlane[3]), EQUAL_EPSILON );
		ClipWindingEpsilon(winding, sidePlane, sidePlane[3], 0.1f, &front, &back, qfalse);
		FreeWinding(winding);
		if (front)
			GridBsp_FindLinksForWinding_r(node, triangleIndex + 1, front, hunk);
		ptIndexPrev = ptIndex;
		winding = back;
	}
	if (winding)
		FreeWinding(winding);
}
#line 1779

/*
=============
GridBsp_MakeNodeWinding
=============
*/
static winding_t *GridBsp_MakeNodeWinding(const GridBspNode *node, const Aabb *aabb)
{
	float plane[4];
	GetLitTrianglePlane(node->tris[0], plane);
	winding_t *winding = BaseWindingForPlane(plane, plane[3]);
#line 2288 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	iassert(DoesTriangleIntersectBox( node->tris[0], aabb ));
	plane[0] = 0;
	plane[1] = 0;
	plane[2] = 0;
	for (int axis = 0; axis < 3; ++axis)
	{
		for (int side = 0; side < 2; ++side)
		{
			plane[axis] = side ? -1.0f : 1.0f;
			plane[3] = aabb->midpoint[axis] * plane[axis] - aabb->halfSize[axis];
			ChopWindingInPlace(&winding, plane, plane[3], 0.1f);
			if (!winding)
				return 0;
		}
		plane[axis] = 0;
	}
	while (node->parent)
	{
		const GridBspNode *parent = node->parent;
		GetLitTrianglePlane(parent->tris[0], plane);
		if (node == parent->children[0])
		{
			plane[0] = -plane[0];
			plane[1] = -plane[1];
			plane[2] = -plane[2];
			plane[3] = -plane[3];
		}
		ChopWindingInPlace(&winding, plane, plane[3], 0.1f);
		if (!winding)
			return 0;
		node = parent;
	}
	return winding;
}

/*
=============
GridBsp_FindLinks_r
=============
*/
static void GridBsp_FindLinks_r(GridBspNode *node, const Aabb *bounds, SmallHunk *hunk)
{
#line 2324 "C:\\trees\\cod3\\cod3src\\cod2rad\\geometry.cpp"
	iassert(node);
	if (node->triangleCount)
	{
		winding_t *winding = GridBsp_MakeNodeWinding(node, bounds);
		if (winding)
			GridBsp_FindLinksForWinding_r(node, 0, winding, hunk);
		GridBsp_FindLinks_r(node->children[0], bounds, hunk);
		GridBsp_FindLinks_r(node->children[1], bounds, hunk);
	}
}

/*
=============
GridBsp_HasPath
=============
*/
static bool GridBsp_HasPath(GridBspNode *from, GridBspNode *to, int stamp)
{
	if (from == to)
		return true;
	from->visitStamp = stamp;
	for (GridBspLink *link = from->links; link; link = link->next)
		if (link->node->visitStamp != stamp && GridBsp_HasPath(link->node, to, stamp))
			return true;
	return false;
}

/*
=============
GridBsp_LeafForPoint
=============
*/
static GridBspNode *GridBsp_LeafForPoint(GridBspNode *node, const float point[3])
{
	while (node->triangleCount)
	{
		float plane[4];
		GetLitTrianglePlane(node->tris[0], plane);
		int side;
		if (Vec3Dot(point, plane) <= plane[3])
			side = 0;
		else
			side = 1;
		node = node->children[side];
	}
	return node;
}

/*
=============
NeedToTraceGridPoint
=============
*/
bool NeedToTraceGridPoint(int threadIndex, const float point[3], int corner)
{
	Aabb bounds;
	Vec3Set(bounds.halfSize, 16.0f, 16.0f, 32.0f);
	AabbCorner(point, bounds.halfSize, corner, bounds.midpoint);
	SmallHunk *hunk = &geoGlob.hunk[threadIndex];
	hunk->used = 0;
	const LitTriangle **triangles = (const LitTriangle **)hunk->base;
	int count = FindTrianglesInBox(&bounds, triangles, hunk->capacity / sizeof(*triangles));
	if (!count)
		return false;
	SmallHunk_Alloc(hunk, count * sizeof(*triangles));
	GridBspNode *root = GridBsp_BuildTree_r(0, triangles, count, hunk);
	GridBsp_FindLinks_r(root, &bounds, hunk);
	bounds.halfSize[0] -= 0.125f;
	bounds.halfSize[1] -= 0.125f;
	bounds.halfSize[2] -= 0.125f;
	const int oppositeCorner = corner ^ 7;
	float startPoint[3];
	float testPoint[3];
	AabbCorner(bounds.midpoint, bounds.halfSize, oppositeCorner, startPoint);
	GridBspNode *start = GridBsp_LeafForPoint(root, startPoint);
	for (int test = 0; test < 8; ++test)
	{
		if (test == oppositeCorner)
			continue;
		AabbCorner(bounds.midpoint, bounds.halfSize, test, testPoint);
		if (IsWorldSpacePointInLightGrid(testPoint) && !IsPointInAnyOpaqueBrush(testPoint))
		{
			GridBspNode *end = GridBsp_LeafForPoint(root, testPoint);
			if (!GridBsp_HasPath(start, end, test + 1))
				return true;
		}
	}
	return false;
}


#line 1295
/*
=============
BuildCollision
=============
*/
void BuildCollision( void )
{
	unsigned int startTime;

	PrintMsg( "building collision data...\n" );
	startTime = timeGetTime();
	geoGlob.triRefCapacity = 2 * (16 * geoGlob.triangleCount + numnodes);
	geoGlob.triangleRefs = new (std::nothrow) LitTriangle *[geoGlob.triRefCapacity];
	if ( !geoGlob.triangleRefs )
		ErrorMsg( "Couldn't allocate %i bytes for triangle refs\n", sizeof( LitTriangle * ) * geoGlob.triRefCapacity );
#line 2460
	sanityCheckWithInt( MAX_LIGHTING_BSP_NODES >= numnodes, numnodes );
#line 1311
	geoGlob.bspNodes = (LightingBspNode *)malloc( sizeof( LightingBspNode ) * MAX_LIGHTING_BSP_NODES );
	if ( !geoGlob.bspNodes )
		ErrorMsg( "Couldn't allocate %i bytes for internal bsp nodes\n", sizeof( LightingBspNode ) * MAX_LIGHTING_BSP_NODES );
	geoGlob.bspLeaves = (LightingBspLeaf *)malloc( sizeof( LightingBspLeaf ) * MAX_LIGHTING_BSP_LEAFS );
	if ( !geoGlob.bspLeaves )
		ErrorMsg( "Couldn't allocate %i bytes for internal bsp leafs\n", sizeof( LightingBspLeaf ) * MAX_LIGHTING_BSP_LEAFS );
	InitialBsp();
	CompleteBsp();
	PrintMsg( "building collision took %.1f seconds\n", (int)( timeGetTime() - startTime ) * 0.001f );
	geoGlob.bspNodes = (LightingBspNode *)realloc( geoGlob.bspNodes, sizeof( LightingBspNode ) * geoGlob.bspNodeCount );
	geoGlob.bspLeaves = (LightingBspLeaf *)realloc( geoGlob.bspLeaves, sizeof( LightingBspLeaf ) * geoGlob.bspLeafCount );
	const float mins[3] = { (float)dnodes[0].mins[0], (float)dnodes[0].mins[1], (float)dnodes[0].mins[2] };
	const float maxs[3] = { (float)dnodes[0].maxs[0], (float)dnodes[0].maxs[1], (float)dnodes[0].maxs[2] };

	BuildModelCollision( mins, maxs );
	InitializeAlphaSampleOffsets();
}

int GetTriangleCount()
{
	return geoGlob.triangleCount;
}
