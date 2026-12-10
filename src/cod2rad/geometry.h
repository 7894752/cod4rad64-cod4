/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - lit triangles and ray traces against the world.
===========================================================================
*/
#ifndef GEOMETRY_H
#define GEOMETRY_H

#define MAX_MAP_TRIANGLES	0x60000

struct MaskedMaterial;

struct LitTriangle
{
    int indices[3];
    unsigned short modelIndex;
    unsigned char primaryLightIndex;
    unsigned char lightmapIndex;
    unsigned char type;
    float normal[3];
    const MaskedMaterial *material;
};


struct Aabb
{
    float midpoint[3];
    float halfSize[3];
};

struct SmallHunk
{
    unsigned int used;
    unsigned int capacity;
    unsigned char *base;
};

struct GridBspNode;
struct GridBspLink
{
    GridBspLink *next;
    GridBspNode *node;
};

struct GridBspNode
{
    GridBspLink *links;
    int visitStamp;
    GridBspNode *parent;
    GridBspNode *children[2];
    int triangleCount;
    const LitTriangle *tris[1];
};

#include "trace.h"
#include "poly2d.h"

void AddInvisibleOpaqueTriangle( const MaskedMaterial *material, const float xyz0[3], const float xyz1[3],
    const float xyz2[3], const float st0[2], const float st1[2], const float st2[2] );
bool IntersectSegmentWithTriangle( const float plane[4], const float edgePlanes[2][4], const float start[3], const float end[3],
								   float *bary0, float *bary1 );

bool IsPointInAnyOpaqueBrush( const float point[3] );
bool NeedToTraceGridPoint( int threadIndex, const float point[3], int corner );

struct ModelCollisionTri;
void SweepPointThroughModelTriangle( const ModelCollisionTri *triangle, bool flipped, TraceWork *work );
int GetTriangleCount();
bool IsPointOutsideMapBounds( const float point[3] );
bool IsPointAboveMap( const float point[3] );
bool IsPointUnderGround( const float point[3] );
void SetLightingSampleColors( int threads );

void ForEachLightmapPixelInPoly( AreaCallback callback, int subdivision, int threads );
void SetTriangleType( LitTriangle *triangle );

#endif
