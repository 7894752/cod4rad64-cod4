/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
#include <new>
#include "cmdline.h"
#include "../src/universal/com_math.h"
#include "bleeding.h"
#include "../src/universal/assertive.h"
typedef unsigned char byte;

struct LightmapBleedBuffers
{
	byte *secondary;
	byte *primary;
};

static LightmapBleedBuffers lmapBleed;


#include "geometry.h"
#include "poly2d.h"

/*
=============
Lmap_UpdateBleeding
=============
*/
static void Lmap_UpdateBleeding( unsigned char *bleeding, int lightmap, int lmapWidth, int lmapHeight, float sCoord, float tCoord )
{
    static const unsigned char lmapQuadrantBits[2][2] = {{0xC1, 0x07}, {0x70, 0x1C}};
    int s = (int)sCoord;
    int t = (int)tCoord;
#line 44 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightmap_bleed.cpp"
    bcassert( s, lmapWidth );
    bcassert( t, lmapHeight );
    int sideS = sCoord - s >= 0.5;
    int sideT = tCoord - t >= 0.5;
    byte mask = lmapQuadrantBits[sideT][sideS];
    int index = (lightmap * lmapHeight + t) * lmapWidth + s;
    bleeding[index] |= mask;
}


/*
=============
Lmap_FindBleedingCallback
=============
*/
static void Lmap_FindBleedingCallback(float area, const float centroid[2], const float points[][2], int count, void *user, int thread)
{
	int lightmap = *(const byte *)user;
	Lmap_UpdateBleeding(lmapBleed.primary, lightmap, LMAP_WIDTH_MAX, LMAP_HEIGHT_MAX, centroid[0] * 2.0f, centroid[1] * 2.0f);
	Lmap_UpdateBleeding(lmapBleed.secondary, lightmap, LMAP_WIDTH_MIN, LMAP_HEIGHT_MIN, centroid[0], centroid[1]);
}

/*
=============
Lmap_InitBilinearBleeding
=============
*/
void Lmap_InitBilinearBleeding(int count)
{
	int bytes = count * (LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN + LMAP_WIDTH_MAX * LMAP_HEIGHT_MAX);
	lmapBleed.secondary = new (std::nothrow) byte[bytes];
	if (!lmapBleed.secondary)
		ErrorMsg("Out of memory trying to allocate lightmap bleed info (%i bytes)\n", bytes);
	memset(lmapBleed.secondary, 0, bytes);
	lmapBleed.primary = lmapBleed.secondary + count * LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN;
}

/*
=============
Lmap_FindBilinearBleeding
=============
*/
void Lmap_FindBilinearBleeding(int threads)
{
	ForEachLightmapPixelInPoly(Lmap_FindBleedingCallback, 2, threads);
}

/*
=============
Lmap_GetBleedWeight
=============
*/
/* Dead-code reconstruction (not original source): Lmap_GetBleedWeight. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 96
static float Lmap_GetBleedWeight(const byte *bleeding, int lmapWidth, int lmapHeight, int lightmap, int s, int t, int neighborS, int neighborT)
{
	static const float lmapNeighborWeights[3][3] = {{1.0f / 64, 6.0f / 64, 1.0f / 64}, {6.0f / 64, 36.0f / 64, 6.0f / 64}, {1.0f / 64, 6.0f / 64, 1.0f / 64}};
	static const byte lmapNeighborBits[3][3] = {{0x80, 0x01, 0x02}, {0x40, 0, 0x04}, {0x20, 0x10, 0x08}};
	byte mask = bleeding[(lightmap * lmapHeight + neighborT) * lmapWidth + neighborS];
	int x = s - neighborS + 1;
	int y = t - neighborT + 1;
	return (mask & lmapNeighborBits[y][x]) ? lmapNeighborWeights[y][x] : 0.0f;
}

/*
=============
Lmap_GetBleedWeight_Primary
=============
*/
float Lmap_GetBleedWeight_Primary(int lightmap, int s, int t, int neighborS, int neighborT)
{
	return Lmap_GetBleedWeight(lmapBleed.primary, LMAP_WIDTH_MAX, LMAP_HEIGHT_MAX, lightmap, s, t, neighborS, neighborT);
}

/*
=============
Lmap_GetBleedWeight_Secondary
=============
*/
float Lmap_GetBleedWeight_Secondary(int lightmap, int s, int t, int neighborS, int neighborT)
{
	return Lmap_GetBleedWeight(lmapBleed.secondary, LMAP_WIDTH_MIN, LMAP_HEIGHT_MIN, lightmap, s, t, neighborS, neighborT);
}

/*
=============
Lmap_GetBleedWeight_SimpleLightmap
=============
*/
