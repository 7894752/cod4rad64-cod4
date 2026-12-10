/*
===========================================================================
cod2rad (Call of Duty 4 tools, 2007) - light grid sampling and color quantization.
===========================================================================
*/
#include "cmdline.h"
#include "../src/universal/com_math.h"
#include "../common/q_shared.h"
#include "../src/universal/assertive.h"
#include "../common/bspfile.h"
#include "maskedmaterial.h"
#include "../src/universal/surfaceflags.h"
#include "geometry.h"
#include "lighting.h"
#include "pointlights.h"
#include "threads.h"
#include "lightgrid.h"
#include <algorithm>
#include <new>
#include <float.h>
#include <limits.h>

typedef unsigned int uint;
const unsigned int MAX_MAP_LIGHTGRID_POINTS = 1048576;
enum
{
	GFX_LIGHTGRID_SAMPLE_COUNT = 56,
	PRIMARY_LIGHT_NONE = 0,
	PRIMARY_LIGHT_SUN = 1
};

struct GridSamplePoint
{
	unsigned short pos[3];
	bool valid;
	unsigned short colorsIndex;
	unsigned char primaryLight;
	unsigned char needsTrace;
};

struct StaticModelGridPoint
{
	float xyz[3];
	StaticModelGridPoint *next;
};

struct DiskGridPoint
{
	unsigned short xyz[3];
};

struct VisCacheGridRecord
{
	int xyz[3];
	unsigned int other[3];
};

struct GridColorsCluster
{
	unsigned int first;
	unsigned int count;
	unsigned int splitChannel;
	float splitValue;
	float maxDeviation;
};

struct LightGridGlob
{
	/* Proven by x86 (+0x3fc + 4 = +0x400) vs x64 (+0x3fc + 4 align + 4 = +0x404)
	   offset of pointCount after firstRegionHull[255]. */
	unsigned int reserved;
	unsigned int pointCount;
	unsigned int maxPoints;
	GridSamplePoint *points;
	GfxLightGridColors *colors;
	unsigned int clusterCount;
	GridColorsCluster *clusters;
	unsigned int *colorMapping;
	int staticModelPointCount;
	StaticModelGridPoint *staticModelPoints;
	float colorScale[3];
	float sampleScale;
	float (*sampleDirections)[3];
};

struct LightGridRowHeader
{
	unsigned short firstColumn;
	unsigned short columnCount;
	unsigned short minZ;
	unsigned short zCount;
	unsigned int firstEntry;
};

static float gridBasis[GFX_LIGHTGRID_SAMPLE_COUNT][3] = {};
static unsigned int firstRegionHull[255] = {};
static LightGridGlob lightGridGlob = {};
static unsigned int firstRegionAxis[255] = {};

/*
=============
CosOfSumOfArcCos
=============
*/
inline float CosOfSumOfArcCos(float cos0, float cos1)
{
	float sa = 1.0f - cos0 * cos0;
	float sb = 1.0f - cos1 * cos1;
	return cos0 * cos1 - sqrt(sa * sb);
}

/*
=============
GetGridFileLength
=============
*/
/* Dead-code reconstruction (not original source): GetGridFileLength. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 116
static long GetGridFileLength(FILE *stream)
{
	fseek(stream, 0, SEEK_END);
	long size = ftell(stream);
	fseek(stream, 0, SEEK_SET);
	return size;
}

/*
=============
SetupLightRegions
=============
*/
static void SetupLightRegions()
{
	firstRegionHull[0] = 0;
	// The first two hull ranges both start at zero.
	firstRegionHull[1] = 0;
	for (int i = 1; i < primaryLightCount; ++i)
	{
		firstRegionHull[i] = firstRegionHull[i - 1] + lightRegions[i - 1];
		firstRegionAxis[i] = firstRegionAxis[i - 1];
		for (unsigned int hull = firstRegionHull[i - 1]; hull != firstRegionHull[i]; ++hull)
			firstRegionAxis[i] += lightRegionHulls[hull].axisCount;
	}
}

/*
=============
PrepareCopyGridPointsFromFile
=============
*/
static bool PrepareCopyGridPointsFromFile(const char *action, const char *extension, char filename[1024], FILE **stream, unsigned int *count)
{
	Com_StripExtension(options.mapFilename, filename);
	strcat(filename, extension);
	*stream = fopen(filename, "rb");
	if (!*stream)
	{
		PrintMsg("Light grid sample point file '%s' not found.\n", filename);
		return false;
	}
	long size = GetGridFileLength(*stream);
	if (!size || size % sizeof(DiskGridPoint))
	{
		PrintMsg("Ignoring grid logfile '%s': size %i is not a multiple of %i.\n", filename, size, sizeof(GridSamplePoint));
		fclose(*stream);
		return false;
	}
	*count = size / sizeof(DiskGridPoint);
	PrintMsg("%s %i grid points from grid logfile '%s'.\n", action, *count, filename);
	return true;
}

/*
=============
CopyGridPointsFromFile
=============
*/
static void CopyGridPointsFromFile(
	const char *filename, FILE *stream, unsigned int count)
{
	DiskGridPoint *points = new (std::nothrow) DiskGridPoint[count];
	if (!points)
	{
		fclose(stream);
		ErrorMsg("couldn't allocate %.2f MB for the light grid", (float)count * (sizeof(DiskGridPoint) / 1048576.0f));
	}
	if (fread(points, sizeof(DiskGridPoint), count, stream) != count)
	{
		fclose(stream);
		ErrorMsg("Error while reading %s", filename);
	}
	fclose(stream);
	for (unsigned int i = 0; i < count; ++i)
	{
		GridSamplePoint &sample = lightGridGlob.points[lightGridGlob.pointCount++];
		sample.pos[0] = points[i].xyz[0];
		sample.pos[1] = points[i].xyz[1];
		sample.pos[2] = points[i].xyz[2];
		sample.valid = 1;
		sample.colorsIndex = 0;
		sample.primaryLight = 0;
		sample.needsTrace = 0;
	}
	delete[] points;
}

/*
=============
AllocLightGridPoints
=============
*/
static void AllocLightGridPoints(unsigned int count)
{
#line 201 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( lightGridGlob.points == NULL );
	assert( lightGridGlob.pointCount == 0 );
	char filename[1024];
	FILE *stream;
	unsigned int autoCount;
	bool haveAuto = PrepareCopyGridPointsFromFile("Using", ".grid_auto", filename, &stream, &autoCount);
	if (!haveAuto)
		autoCount = 0;
	lightGridGlob.maxPoints = (count + autoCount + 8 * (lightGridGlob.staticModelPointCount + 128 * primaryLightCount)) * 5 / 4;
	lightGridGlob.points = new (std::nothrow) GridSamplePoint[lightGridGlob.maxPoints];
	if (!lightGridGlob.points)
		ErrorMsg("couldn't allocate %.2f MB for the light grid", (float)lightGridGlob.maxPoints * (sizeof(GridSamplePoint) / 1048576.0f));
	if (haveAuto)
		CopyGridPointsFromFile(filename, stream, autoCount);
}

/*
=============
AddStaticModelLightGridSample
=============
*/
void AddStaticModelLightGridSample(const float origin[3])
{
	StaticModelGridPoint *point = new (std::nothrow) StaticModelGridPoint;
	if (!point)
		ErrorMsg("Out of memory on %i bytes for a static model origin\n", sizeof(*point));
	Vec3Copy(origin, point->xyz);
	point->next = lightGridGlob.staticModelPoints;
	++lightGridGlob.staticModelPointCount;
	lightGridGlob.staticModelPoints = point;
}

/*
=============
LoadGridFile
=============
*/
static void LoadGridFile()
{
	char filename[1024];
	FILE *stream;
	unsigned int count;
	if (PrepareCopyGridPointsFromFile("Using", ".grid", filename, &stream, &count))
	{
		AllocLightGridPoints(count);
		CopyGridPointsFromFile(filename, stream, count);
	}
}

/*
=============
LoadVisCacheLog
=============
*/
static void LoadVisCacheLog()
{
#line 256 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assertWithInt( lightGridGlob.pointCount == 0, lightGridGlob.pointCount );
	assert( lightGridGlob.points == NULL );
	char filename[1024];
	Com_StripExtension(options.mapFilename, filename);
	strcat(filename, ".vclog");
	FILE *stream = fopen(filename, "rb");
	if (!stream)
	{
		PrintMsg("Vis cache logfile '%s' not found; using static model origins only.\n", filename);
		return;
	}
	long size = GetGridFileLength(stream);
	if (!size || size % sizeof(VisCacheGridRecord))
	{
		PrintMsg("Ignoring vis cache logfile '%s': size %i is not a multiple of %i.\n", filename, size, sizeof(VisCacheGridRecord));
		fclose(stream);
		return;
	}
	int count = size / sizeof(VisCacheGridRecord);
#line 277 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( !lightGridGlob.points );
	AllocLightGridPoints(count);
	PrintMsg("Using %i grid points from vis cache logfile '%s'.\n", count, filename);
	for (int i = 0; i < count; ++i)
	{
		VisCacheGridRecord diskPoint;
		if (fread(&diskPoint, sizeof(diskPoint), 1, stream) != 1)
		{
			fclose(stream);
			ErrorMsg("Error while reading %s", filename);
		}
		GridSamplePoint &point = lightGridGlob.points[lightGridGlob.pointCount++];
		point.pos[0] = diskPoint.xyz[0];
		point.pos[1] = diskPoint.xyz[1];
		point.pos[2] = diskPoint.xyz[2];
		point.valid = true;
		point.colorsIndex = 0;
		point.primaryLight = 0;
		point.needsTrace = 0;
	}
	fclose(stream);
}

/*
=============
AddStaticModelGridPoints
=============
*/
static void AddStaticModelGridPoints()
{
	while (lightGridGlob.staticModelPoints)
	{
		StaticModelGridPoint *point = lightGridGlob.staticModelPoints;
		lightGridGlob.staticModelPoints = point->next;
		int x = (int)floorf((point->xyz[0] - MIN_WORLD_COORD) * (1.0f / 32.0f));
		int y = (int)floorf((point->xyz[1] - MIN_WORLD_COORD) * (1.0f / 32.0f));
		int z = (int)floorf((point->xyz[2] - MIN_WORLD_COORD) * (1.0f / 64.0f));
		for (int corner = 0; corner < 8; ++corner)
		{
			GridSamplePoint *sample = &lightGridGlob.points[lightGridGlob.pointCount++];
#line 324 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
			assert( lightGridGlob.pointCount <= lightGridGlob.maxPoints );
			sample->pos[0] = x + (corner & 1);
			sample->pos[1] = y + ((corner >> 1) & 1);
			sample->pos[2] = z + ((corner >> 2) & 1);
			sample->valid = true;
			sample->colorsIndex = 0;
			sample->primaryLight = 0;
			sample->needsTrace = 0;
		}
		delete point;
	}
}

/*
=============
GridSamplePointToWorld
=============
*/
/* Dead-code reconstruction (not original source): GridSamplePointToWorld. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 334
static void GridSamplePointToWorld(const GridSamplePoint *point, float *out)
{
	out[0] = (point->pos[0] - 4096) * 32;
	out[1] = (point->pos[1] - 4096) * 32;
	out[2] = (point->pos[2] - 2048) * 64;
}

/*
=============
GridSamplePointSortsBefore
=============
*/
static bool GridSamplePointSortsBefore(const GridSamplePoint &a, const GridSamplePoint &b)
{
	const int rowAxis = lightGridHeader.rowAxis;
	if (a.pos[rowAxis] < b.pos[rowAxis])
		return true;
	if (a.pos[rowAxis] > b.pos[rowAxis])
		return false;

	const int colAxis = lightGridHeader.colAxis;
	if (a.pos[colAxis] < b.pos[colAxis])
		return true;
	if (a.pos[colAxis] > b.pos[colAxis])
		return false;

	if (a.pos[2] < b.pos[2])
		return true;
	if (a.pos[2] > b.pos[2])
		return false;
	return false;
}

/*
=============
FindGridSamplePointInLightGrid
=============
*/
static GridSamplePoint *FindGridSamplePointInLightGrid(const GridSamplePoint *point)
{
#line 380 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( lightGridGlob.pointCount );
	unsigned int first = 0, last = lightGridGlob.pointCount - 1;
	if (GridSamplePointSortsBefore(lightGridGlob.points[last], *point))
		return 0;
	while (first != last)
	{
		unsigned int middle = (first + last) / 2;
		if (GridSamplePointSortsBefore(lightGridGlob.points[middle], *point))
			first = middle + 1;
		else
			last = middle;
	}
	return GridSamplePointSortsBefore(*point, lightGridGlob.points[first]) ? NULL : &lightGridGlob.points[first];
}

/*
=============
IsWorldSpacePointInLightGrid
=============
*/
bool IsWorldSpacePointInLightGrid(const float point[3])
{
	GridSamplePoint grid;
	grid.pos[0] = (unsigned short)floorf((point[0] - MIN_WORLD_COORD) * (1.0f / 32.0f) + 0.5f);
	grid.pos[1] = (unsigned short)floorf((point[1] - MIN_WORLD_COORD) * (1.0f / 32.0f) + 0.5f);
	grid.pos[2] = (unsigned short)floorf((point[2] - MIN_WORLD_COORD) * (1.0f / 64.0f) + 0.5f);
	return FindGridSamplePointInLightGrid(&grid) != 0;
}

/*
=============
FindAdjacentGridPoint
=============
*/
inline GridSamplePoint *FindAdjacentGridPoint(const GridSamplePoint *point, int x, int y, int z)
{
	GridSamplePoint neighbor;
	neighbor.pos[0] = point->pos[0] + x;
	neighbor.pos[1] = point->pos[1] + y;
	neighbor.pos[2] = point->pos[2] + z;
	return FindGridSamplePointInLightGrid(&neighbor);
}

/*
=============
IsGridPointInOpaqueBrushes
=============
*/
static bool IsGridPointInOpaqueBrushes(const GridSamplePoint *point, const float origin[3])
{
	if (IsPointInAnyOpaqueBrush(origin))
		return true;
	bool occupied[2][3];
	float sample[3];
	memset(occupied, 0, sizeof(occupied));
	int x, y, z;
	for (z = -1; z <= 1; ++z)
		for (y = -1; y <= 1; ++y)
			for (x = -1; x <= 1; ++x)
			{
				if (!x && !y && !z)
					continue;
				if (!FindAdjacentGridPoint(point, x, y, z))
					continue;
				if (x < 0)
					occupied[0][0] = true;
				else if (x > 0)
					occupied[1][0] = true;
				if (y < 0)
					occupied[0][1] = true;
				else if (y > 0)
					occupied[1][1] = true;
				if (z < 0)
					occupied[0][2] = true;
				else if (z > 0)
					occupied[1][2] = true;
			}
	bool tested = false;
	for (z = 0; z < 2; ++z)
	{
		if (!occupied[z][2])
			continue;
		for (y = 0; y < 2; ++y)
		{
			if (!occupied[y][1])
				continue;
			for (x = 0; x < 2; ++x)
			{
				if (!occupied[x][0])
					continue;
				tested = true;
				sample[0] = origin[0] + (x ? 0.125f : -0.125f);
				sample[1] = origin[1] + (y ? 0.125f : -0.125f);
				sample[2] = origin[2] + (z ? 0.125f : -0.125f);
				if (!IsPointInAnyOpaqueBrush(sample))
					return false;
			}
		}
	}
	return tested;
}

/*
=============
IsPointInSolid
=============
*/
static bool IsPointInSolid(const float point[3])
{
	static const float solidTestDirections[6][3] = {
	    {0, 0, -262144.0f}, {0, 0, 262144.0f}, {-262144.0f, 0, 0}, {262144.0f, 0, 0}, {0, -262144.0f, 0}, {0, 262144.0f, 0}};
	TraceWork work;
	for (unsigned int i = 0; i < 6; ++i)
	{
		float start[3];
		Vec3Add(point, solidTestDirections[i], start);
		TraceSetup(point, start, 0, 0, &work);
		TraceWorld(&work);
		const unsigned int hitCount = work.out.uniqueHitCount;
		if (hitCount)
		{
			const TraceHit *lastHit = &work.out.hits[hitCount - 1];
#line 521 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
			vassert( lastHit->geoType == TRACE_HIT_WORLD_GEO, "%i, %i", lastHit->geoType, TRACE_HIT_WORLD_GEO );
			const LitTriangle *triangle = lastHit->geometry.world;
			const MaskedMaterial *maskedMaterial = triangle->material;
			unsigned int flags = maskedMaterial->material->surfaceFlags;
			if (!(flags & SURF_NODRAW) && Vec3Dot(triangle->normal, solidTestDirections[i]) < 0)
				return false;
			if (flags & SURF_SKY)
				return false;
		}
	}
	return true;
}

/*
=============
IsBadGridPoint
=============
*/
static bool IsBadGridPoint(const GridSamplePoint *point)
{
	float origin[3];
	GridSamplePointToWorld(point, origin);
	if (IsPointOutsideMapBounds(origin))
		return true;
	if (IsGridPointInOpaqueBrushes(point, origin))
		return true;
	if (IsPointUnderGround(origin))
		return true;
	if (IsPointInSolid(origin))
		return true;
	return false;
}

/*
=============
SameGridPosition
=============
*/
/* Dead-code reconstruction (not original source): SameGridPosition. This light-grid helper compares
   the packed sample coordinates. The shipped binary contains an unreferenced copy of this function;
   its original name is not known. */
#line 372
static unsigned char SameGridPosition(const GridSamplePoint &a, const GridSamplePoint &b)
{
	if (a.pos[0] != b.pos[0])
		return 0;
	if (a.pos[1] != b.pos[1])
		return 0;
	if (a.pos[2] != b.pos[2])
		return 0;
	return 1;
}

/*
=============
RemoveDuplicateGridPoints
=============
*/
static void RemoveDuplicateGridPoints(unsigned int first)
{
	unsigned int write = 0;
	unsigned int read = first;
	do
	{
		lightGridGlob.points[write++] = lightGridGlob.points[read];
		do
		{
			++read;
		} while (read != lightGridGlob.pointCount &&
		         SameGridPosition(lightGridGlob.points[read], lightGridGlob.points[read - 1]));
	} while (read != lightGridGlob.pointCount);
	lightGridGlob.pointCount = write;
}

/*
=============
RemoveBadOrDuplicateGridPoints
=============
*/
static void RemoveBadOrDuplicateGridPoints()
{
#line 620 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assertWithInt( lightGridGlob.pointCount >= 0, lightGridGlob.pointCount );
	int firstGood = -1;
	unsigned int first = 0;
	while (first < lightGridGlob.pointCount)
	{
		unsigned int next = first + 1;
		while (next < lightGridGlob.pointCount && SameGridPosition(lightGridGlob.points[first], lightGridGlob.points[next]))
			++next;
		if (IsBadGridPoint(&lightGridGlob.points[first]))
		{
			if (firstGood != -1)
				for (unsigned int i = first; i < next; ++i)
					lightGridGlob.points[i] = lightGridGlob.points[first - 1];
		}
		else if (firstGood == -1)
			firstGood = next - 1;
		first = next;
	}
	if (firstGood == -1)
		lightGridGlob.pointCount = 0;
	else
		RemoveDuplicateGridPoints(firstGood);
}

/*
=============
RemoveExcludedGridPoints
=============
*/
static void RemoveExcludedGridPoints()
{
	char filename[1024];
	FILE *stream;
	unsigned int count;
	DiskGridPoint diskPoint;
	if (!PrepareCopyGridPointsFromFile("Excluding", ".grid_not", filename, &stream, &count))
		return;
	bool removed = false;
	while (count)
	{
		if (fread(&diskPoint, sizeof(diskPoint), 1, stream) != 1)
		{
			PrintMsg("unexpected end-of-file in '%s'\n", filename);
			break;
		}
		--count;
		GridSamplePoint key;
		key.pos[0] = diskPoint.xyz[0];
		key.pos[1] = diskPoint.xyz[1];
		key.pos[2] = diskPoint.xyz[2];
		GridSamplePoint *suppressPoint = FindGridSamplePointInLightGrid(&key);
		if (!suppressPoint)
			continue;
#line 662 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
		assert( suppressPoint >= &lightGridGlob.points[0] && suppressPoint < &lightGridGlob.points[lightGridGlob.pointCount] );
		GridSamplePoint *replacement;
		if (suppressPoint == lightGridGlob.points)
		{
			replacement = suppressPoint;
			while (replacement + 1 != lightGridGlob.points + lightGridGlob.pointCount)
			{
				++replacement;
				if (replacement->pos[0] != key.pos[0] || replacement->pos[1] != key.pos[1] || replacement->pos[2] != key.pos[2])
					break;
			}
		}
		else
		{
			replacement = suppressPoint - 1;
		}
		*suppressPoint = *replacement;
		removed = true;
		++suppressPoint;
		while (suppressPoint != lightGridGlob.points + lightGridGlob.pointCount)
		{
#line 686 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
			assert( suppressPoint >= &lightGridGlob.points[0] && suppressPoint < &lightGridGlob.points[lightGridGlob.pointCount] );
			if ( !SameGridPosition(*suppressPoint, key) )
				break;
			*suppressPoint = *replacement;
			++suppressPoint;
		}
	}
	fclose(stream);
	if (removed)
		RemoveDuplicateGridPoints(0);
}

/*
=============
InsertIntermediateGridPoints
=============
*/
static void InsertIntermediateGridPoints()
{
	unsigned int additional = 0;
	for ( unsigned int beginPoint = 0; beginPoint != lightGridGlob.pointCount; )
	{
		unsigned int next = beginPoint + 1;
		while ( next != lightGridGlob.pointCount && lightGridGlob.points[next].pos[0] == lightGridGlob.points[beginPoint].pos[0]
				&& lightGridGlob.points[next].pos[1] == lightGridGlob.points[beginPoint].pos[1] )
			++next;
		additional += lightGridGlob.points[next - 1].pos[2] - lightGridGlob.points[beginPoint].pos[2] + 1 - (next - beginPoint);
		beginPoint = next;
	}
	if ( !additional )
		return;
	if ( lightGridGlob.pointCount + additional > lightGridGlob.maxPoints )
		ErrorMsg( "Needed to insert too many points.  Using 'lightgrid_sky' brushes in the sky where vehicles fly may fix this." );
	unsigned int pointIndex = lightGridGlob.pointCount + additional;
	unsigned int endPoint = lightGridGlob.pointCount;
	while ( endPoint )
	{
		unsigned int beginPoint = endPoint - 1;
		while ( beginPoint && lightGridGlob.points[beginPoint - 1].pos[0] == lightGridGlob.points[endPoint - 1].pos[0]
				&& lightGridGlob.points[beginPoint - 1].pos[1] == lightGridGlob.points[endPoint - 1].pos[1] )
			--beginPoint;
		unsigned short end = lightGridGlob.points[beginPoint].pos[2] - 1;
		for ( unsigned short z = lightGridGlob.points[endPoint - 1].pos[2]; z != end; --z )
		{
			GridSamplePoint &point = lightGridGlob.points[--pointIndex];
			point.pos[0] = lightGridGlob.points[beginPoint].pos[0];
			point.pos[1] = lightGridGlob.points[beginPoint].pos[1];
			point.pos[2] = z;
			point.colorsIndex = 0;
			point.primaryLight = 0;
			point.needsTrace = 0;
			point.valid = lightGridGlob.points[endPoint - 1].pos[2] == z;
			if ( point.valid )
				--endPoint;
		}
#line 759 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
		vassert( endPoint == beginPoint, "%i, %i", endPoint, beginPoint );
	}
#line 761 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( pointIndex == 0 );
	lightGridGlob.pointCount += additional;
}

/*
=============
LoadGridPoints
=============
*/
static void LoadGridPoints()
{
#line 768 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	sanityCheck( lightGridGlob.pointCount == 0 );
	LoadGridFile();
	if (!lightGridGlob.pointCount)
	{
		LoadVisCacheLog();
		if (!lightGridGlob.pointCount)
			AllocLightGridPoints(0);
	}
	AddStaticModelGridPoints();
}

/*
=============
CheckGridTraces
=============
*/
static void CheckGridTraces(int threadIndex, const float point[3], unsigned char *needsTrace)
{
#line 787 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( needsTrace );
	*needsTrace = 0;
	for (int corner = 0; corner < 8; ++corner)
	{
		if (NeedToTraceGridPoint(threadIndex, point, corner))
		{
			int mask = 0;
			if (corner & 1)
				mask |= (lightGridHeader.rowAxis == 0) ? 4 : 2;
			if (corner & 2)
				mask |= (lightGridHeader.rowAxis == 0) ? 2 : 4;
			if (corner & 4)
				mask |= 1;
			*needsTrace |= 1 << mask;
		}
	}
}

/*
=============
GatherIncidentEnergyInSpaceForLightFromDir
=============
*/
static void GatherIncidentEnergyInSpaceForLightFromDir(const float energy[3], const float lightFromDir[3], float incidentEnergy[GFX_LIGHTGRID_SAMPLE_COUNT][3])
{
	for (int i = 0; i < GFX_LIGHTGRID_SAMPLE_COUNT; ++i)
	{
		float scale = Vec3Dot(gridBasis[i], lightFromDir);
		if (scale > 0)
			Vec3Mad(incidentEnergy[i], scale, energy, incidentEnergy[i]);
	}
}

/*
=============
GatherIncidentEnergyInSpaceForCoincidentLight
=============
*/
static void GatherIncidentEnergyInSpaceForCoincidentLight(const float color[3], float lighting[GFX_LIGHTGRID_SAMPLE_COUNT][3])
{
	for (int i = 0; i < GFX_LIGHTGRID_SAMPLE_COUNT; ++i)
		Vec3Add(lighting[i], color, lighting[i]);
}

/*
=============
DoesLightRegionHullContainPoint
=============
*/
static bool DoesLightRegionHullContainPoint(const DiskLightRegionHull *hull, const DiskLightRegionAxis *axes, const float point[3])
{
	if (I_fabs(point[0] - hull->midpoint[0]) >= hull->halfSize[0])
		return false;
	if (I_fabs(point[1] - hull->midpoint[1]) >= hull->halfSize[1])
		return false;
	if (I_fabs(point[2] - hull->midpoint[2]) >= hull->halfSize[2])
		return false;
	if (I_fabs(point[0] + point[1] - hull->midpoint[3]) >= hull->halfSize[3])
		return false;
	if (I_fabs(point[0] - point[1] - hull->midpoint[4]) >= hull->halfSize[4])
		return false;
	if (I_fabs(point[0] + point[2] - hull->midpoint[5]) >= hull->halfSize[5])
		return false;
	if (I_fabs(point[0] - point[2] - hull->midpoint[6]) >= hull->halfSize[6])
		return false;
	if (I_fabs(point[1] + point[2] - hull->midpoint[7]) >= hull->halfSize[7])
		return false;
	if (I_fabs(point[1] - point[2] - hull->midpoint[8]) >= hull->halfSize[8])
		return false;
	unsigned int axisCount = hull->axisCount;
	for (unsigned int i = 0; i < axisCount; ++i)
		if (I_fabs(Vec3Dot(axes[i].dir, point) - axes[i].midpoint) >= axes[i].halfSize)
			return false;
	return true;
}

/*
=============
DoesPrimaryLightRegionContainGridPoint
=============
*/
static bool DoesPrimaryLightRegionContainGridPoint(int index, const float point[3])
{
	const DiskPrimaryLight *light = &primaryLights[index];
#line 881 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assertWithInt( light->type == GFX_LIGHT_TYPE_OMNI || light->type == GFX_LIGHT_TYPE_SPOT, light->type );
	float delta[3];
	Vec3Sub(point, light->origin, delta);
	float distanceSq = DotProduct(delta, delta);
	float radiusSq = light->radius * light->radius;
	if (distanceSq >= radiusSq)
		return false;
	if (light->type == 2 && light->rotationLimit > -light->cosHalfFovOuter)
	{
		float cosHalfFov = CosOfSumOfArcCos(light->cosHalfFovOuter, light->rotationLimit);
		if (cosHalfFov >= 0)
		{
			if (DistanceFromConeToPoint(light->origin, light->dir, cosHalfFov, point) > 0)
				return false;
		}
		else
		{
			float projection = DotProduct(delta, light->dir);
			if (projection < cosHalfFov * light->radius)
				return false;
		}
	}
	if (!lightRegions[index])
		return true;
	int firstHull = firstRegionHull[index];
	unsigned int firstAxis = firstRegionAxis[index];
	for (unsigned int i = 0; i < lightRegions[index]; ++i)
	{
		if (DoesLightRegionHullContainPoint(&lightRegionHulls[firstHull + i], &lightRegionAxes[firstAxis], delta))
			return true;
		firstAxis += lightRegionHulls[firstHull + i].axisCount;
	}
	return false;
}

/*
=============
LightGridPointCanSeeSun
=============
*/
static bool LightGridPointCanSeeSun(const float point[3])
{
	float start[3], end[3];
	TraceWork work;
	Vec3Mad(point, 0.125f, options.sunDirection, end);
	Vec3Mad(point, 262144.0f, options.sunDirection, start);
	TraceSetup(end, start, 0, 0, &work);
	TraceWorld(&work);
	if (!work.out.uniqueHitCount)
		return true;
	const TraceHit *lastHit = &work.out.hits[work.out.uniqueHitCount - 1];
#line 934 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	vassert( lastHit->geoType == TRACE_HIT_WORLD_GEO, "%i, %i", lastHit->geoType, TRACE_HIT_WORLD_GEO );
	const LitTriangle *triangle = lastHit->geometry.world;
	if (triangle->material->material->surfaceFlags & SURF_SKY)
		return true;
	return false;
}

/*
=============
ChooseOccludedSunPrimaryLight
=============
*/
static unsigned char ChooseOccludedSunPrimaryLight(const float point[3])
{
	float mins[3], maxs[3], sample[3];
	mins[0] = point[0] - 16.0f;
	mins[1] = point[1] - 16.0f;
	mins[2] = point[2] - 32.0f;
	maxs[0] = point[0] + 16.0f;
	maxs[1] = point[1] + 16.0f;
	maxs[2] = point[2] + 32.0f;
	for (sample[2] = mins[2]; sample[2] <= maxs[2]; sample[2] += 16.0f)
		for (sample[1] = mins[1]; sample[1] <= maxs[1]; sample[1] += 8.0f)
			for (sample[0] = mins[0]; sample[0] <= maxs[0]; sample[0] += 8.0f)
				if (LightGridPointCanSeeSun(sample))
					return 255;
	return 0;
}

/*
=============
ChoosePrimaryLightForLightGridPoint
=============
*/
static unsigned char ChoosePrimaryLightForLightGridPoint( const float point[3] )
{
	int primaryLightIndex = PRIMARY_LIGHT_NONE;
#line 979 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( options.sunPrimaryLightIndex == PRIMARY_LIGHT_NONE || options.sunPrimaryLightIndex == PRIMARY_LIGHT_SUN );
	for ( int lightIndex = options.sunPrimaryLightIndex + 1; lightIndex < primaryLightCount; ++lightIndex )
	{
		if ( DoesPrimaryLightRegionContainGridPoint( lightIndex, point ) )
		{
			if ( primaryLightIndex != PRIMARY_LIGHT_NONE )
				return PRIMARY_LIGHT_NONE;
			primaryLightIndex = lightIndex;
		}
	}
	if ( primaryLightIndex != PRIMARY_LIGHT_NONE )
		return primaryLightIndex;
	return ChooseOccludedSunPrimaryLight( point );
}

/*
=============
StoreLightingForDir
=============
*/
static void StoreLightingForDir(float lighting[GFX_LIGHTGRID_SAMPLE_COUNT][3], GfxLightGridColors *colors)
{
	for (int i = 0; i < GFX_LIGHTGRID_SAMPLE_COUNT; ++i)
		GammaCorrectColor(lighting[i]);
	AdjustLightingContrast(GFX_LIGHTGRID_SAMPLE_COUNT, -1, lighting);
	for (int direction = 0; direction < GFX_LIGHTGRID_SAMPLE_COUNT; ++direction)
		for (int color = 0; color < 3; ++color)
			colors->rgb[direction][color] = EncodeFloatInByte(lighting[direction][color] * 0.5f);
}

/*
=============
ProcessLightGridPoint
=============
*/
static void ProcessLightGridPoint(int pointIndex, int threadIndex)
{
	float origin[3];
	float direction[3], color[3];
	GridSamplePointToWorld(&lightGridGlob.points[pointIndex], origin);
	float lighting[GFX_LIGHTGRID_SAMPLE_COUNT][3];
	for (int i = 0; i < GFX_LIGHTGRID_SAMPLE_COUNT; ++i)
		Vec3Copy(options.ambientColor, lighting[i]);
	for (int sample = 0; sample < options.doubleTraces; ++sample)
	{
		WeightedSample samples[4];
		int sampleCount;
		const float *sampleDirection = lightGridGlob.sampleDirections[sample];
		TraceHitResult traceResult = FindLightingSamplesAndNormalFromPointInDirWithLength(origin, sampleDirection, 262144.0f, true, samples, &sampleCount, 0, 0);
		if (traceResult < TRACE_SKY)
			continue;
		if (traceResult == TRACE_SKY)
			GatherIncidentEnergyInSpaceForLightFromDir(lightGridGlob.colorScale, lightGridGlob.sampleDirections[sample], lighting);
		else
		{
			for (int i = 0; i < sampleCount; ++i)
			{
				LightingSampleVars *state = samples[i].sample->vars;
				WeightedTraceProduct(state, color);
				float sampleWeight = samples[i].weight;
				float scale = sampleWeight * lightGridGlob.sampleScale;
				Vec3Scale(color, scale, color);
				GatherIncidentEnergyInSpaceForLightFromDir(color, lightGridGlob.sampleDirections[sample], lighting);
			}
		}
	}
	lightGridGlob.points[pointIndex].primaryLight = 0;
	if ( LightGridPointCanSeeSun( origin ) )
	{
		if ( options.sunPrimaryLightIndex )
			lightGridGlob.points[pointIndex].primaryLight = options.sunPrimaryLightIndex;
		else
			GatherIncidentEnergyInSpaceForLightFromDir( options.sunColor, options.sunDirection, lighting );
	}
	if ( !lightGridGlob.points[pointIndex].primaryLight )
		lightGridGlob.points[pointIndex].primaryLight = ChoosePrimaryLightForLightGridPoint( origin );
	int primaryLight = lightGridGlob.points[pointIndex].primaryLight;
	int count = GetPointLightCount();
	for (int light = 0; light < count; ++light)
	{
		LightInfluenceType influence = PointLightEvaluatePoint(primaryLight, light, origin, 0, 0, 0, direction, color, 0);
		if (influence == LIGHT_INFLUENCE_DIRECT)
			GatherIncidentEnergyInSpaceForLightFromDir(color, direction, lighting);
		else if (influence == LIGHT_INFLUENCE_COINCIDENT)
			GatherIncidentEnergyInSpaceForCoincidentLight(color, lighting);
	}
	StoreLightingForDir(lighting, &lightGridGlob.colors[pointIndex]);
	CheckGridTraces(threadIndex, origin, &lightGridGlob.points[pointIndex].needsTrace);
}

/*
=============
AddSkyGridSamplePoint
=============
*/
static void AddSkyGridSamplePoint()
{
	if (lightGridGlob.pointCount == lightGridGlob.maxPoints)
		ErrorMsg("Couldn't allocate sky lighting light grid sample");
	GridSamplePoint &point = lightGridGlob.points[lightGridGlob.pointCount];
	point.pos[0] = 65535;
	point.pos[1] = 65535;
	point.pos[2] = 65535;
	point.valid = false;
	point.colorsIndex = 0;
	point.needsTrace = 0;
	float lighting[GFX_LIGHTGRID_SAMPLE_COUNT][3];
	for (int i = 0; i < GFX_LIGHTGRID_SAMPLE_COUNT; ++i)
		Vec3Copy(options.ambientColor, lighting[i]);
	for (int sample = 0; sample < options.doubleTraces; ++sample)
		if (lightGridGlob.sampleDirections[sample][2] > 0)
			GatherIncidentEnergyInSpaceForLightFromDir(lightGridGlob.colorScale, lightGridGlob.sampleDirections[sample], lighting);
	if (options.sunPrimaryLightIndex)
		point.primaryLight = options.sunPrimaryLightIndex;
	else
	{
		point.primaryLight = 0;
		GatherIncidentEnergyInSpaceForLightFromDir(options.sunColor, options.sunDirection, lighting);
	}
	StoreLightingForDir(lighting, &lightGridGlob.colors[lightGridGlob.pointCount]);
	++lightGridGlob.pointCount;
}

/*
=============
GenerateGridSamples
=============
*/
static void GenerateGridSamples()
{
	lightGridGlob.sampleDirections = new (std::nothrow) float[options.doubleTraces][3];
	if (!lightGridGlob.sampleDirections)
		ErrorMsg("Couldn't allocate %i bytes for grid trace directions", sizeof(*lightGridGlob.sampleDirections) * options.doubleTraces);
	for (int i = 0; i < options.doubleTraces; ++i)
	{
		float u = rand() / (RAND_MAX + 1.0f);
		float v = rand() / (RAND_MAX + 1.0f);
		PointOnSphereFromUniformDeviates(u, v, lightGridGlob.sampleDirections[i]);
	}
	int basisIndex = 0;
	float direction[3];
	for (int z = 0; z < 4; ++z)
	{
		direction[2] = z * (2.0f / 3.0f) - 1.0f;
		for (int y = 0; y < 4; ++y)
		{
			direction[1] = y * (2.0f / 3.0f) - 1.0f;
			for (int x = 0; x < 4; ++x)
				if (x < 1 || x > 2 || y < 1 || y > 2 || z <= 0 || z >= 3)
				{
					direction[0] = x * (2.0f / 3.0f) - 1.0f;
					Vec3NormalizeTo(direction, gridBasis[basisIndex++]);
				}
		}
	}
#line 1170 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	sanityCheck( basisIndex == GFX_LIGHTGRID_SAMPLE_COUNT );
	UniformPointsOnSphere(options.doubleTraces, lightGridGlob.sampleDirections, sizeof(lightGridGlob.sampleDirections[0]));
}

/*
=============
CalculateClusterMean
=============
*/
static void CalculateClusterMean(
	const GridColorsCluster *cluster, float mean[sizeof(GfxLightGridColors)])
{
#line 1183 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( cluster );
	assert( cluster->count );
	unsigned int sums[sizeof(GfxLightGridColors)];
	memset(sums, 0, sizeof(sums));
	for (unsigned int i = 0; i < cluster->count; ++i)
	{
		const unsigned char *color = &lightGridGlob.colors[lightGridGlob.colorMapping[cluster->first + i]].rgb[0][0];
		for (unsigned int channel = 0; channel < sizeof(GfxLightGridColors); ++channel)
			sums[channel] += color[channel];
	}
	for ( unsigned int channel = 0; channel < sizeof(GfxLightGridColors); ++channel )
		mean[channel] = (float)sums[channel] / (float)cluster->count;
}

/*
=============
CalculateClusterMeanAndVariance
=============
*/
static void CalculateClusterMeanAndVariance(GridColorsCluster *cluster)
{
#line 1209 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( cluster );
	assert( cluster->count );
	float mean[sizeof(GfxLightGridColors)], variance[sizeof(GfxLightGridColors)];
	CalculateClusterMean(cluster, mean);
	memset(variance, 0, sizeof(variance));
	for (unsigned int i = 0; i < cluster->count; ++i)
	{
		const unsigned char *color = &lightGridGlob.colors[lightGridGlob.colorMapping[cluster->first + i]].rgb[0][0];
		for (unsigned int channel = 0; channel < sizeof(GfxLightGridColors); ++channel)
		{
			float delta = float(color[channel]) - mean[channel];
			variance[channel] += delta * delta;
		}
	}
	cluster->maxDeviation = -FLT_MAX;
	unsigned int channel = 0;
	float count = float(cluster->count);
	for (; channel < sizeof(GfxLightGridColors); ++channel)
	{
		float deviation = ::sqrt(variance[channel] / count);
		if (deviation > cluster->maxDeviation)
		{
			cluster->splitChannel = channel;
			cluster->maxDeviation = deviation;
			cluster->splitValue = mean[channel];
		}
	}
}

/*
=============
ChooseClusterToSplit
=============
*/
static GridColorsCluster *ChooseClusterToSplit()
{
	unsigned int best = 0;
	for (unsigned int i = 1; i < lightGridGlob.clusterCount; ++i)
		if (lightGridGlob.clusters[best].maxDeviation < lightGridGlob.clusters[i].maxDeviation)
			best = i;
	return &lightGridGlob.clusters[best];
}

/*
=============
SplitCluster
=============
*/
static void SplitCluster( GridColorsCluster *cluster )
{
#line 1263 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( cluster );
	assertWithInt( cluster->count >= 2, cluster->count );
	unsigned int head, tail;
	if ( cluster->maxDeviation > 0.0f )
	{
		head = cluster->first;
		tail = cluster->first + cluster->count - 1;
		do
		{
			for ( ;; )
			{
				const unsigned char *color = &lightGridGlob.colors[lightGridGlob.colorMapping[head]].rgb[0][0];
				int intensity = color[cluster->splitChannel];
				if ( cluster->splitValue < intensity )
				{
					for ( ;; )
					{
						const unsigned char *color = &lightGridGlob.colors[lightGridGlob.colorMapping[tail]].rgb[0][0];
						int intensity = color[cluster->splitChannel];
						if ( cluster->splitValue > intensity )
						{
#line 1292 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
							assert( head < tail );
							unsigned int savedColorIndex = lightGridGlob.colorMapping[head];
							lightGridGlob.colorMapping[head] = lightGridGlob.colorMapping[tail];
							lightGridGlob.colorMapping[tail] = savedColorIndex;
							++head;
							--tail;
							break;
						}
						--tail;
						if ( head > tail )
							break;
					}
					break;
				}
				++head;
				if ( head > tail )
					break;
			}
		} while ( head <= tail );
	}
	else
	{
		head = cluster->first + (cluster->count + 1) / 2;
		tail = head - 1;
	}
#line 1307 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( head == tail + 1 );
	assert( head != 0 );
	assert( head != cluster->first + cluster->count );
	GridColorsCluster *other = &lightGridGlob.clusters[lightGridGlob.clusterCount++];
	other->first = head;
	other->count = cluster->first + cluster->count - head;
	cluster->count = head - cluster->first;
	CalculateClusterMeanAndVariance( other );
	CalculateClusterMeanAndVariance( cluster );
}

/*
=============
SetLightGridColorsForCluster
=============
*/
static void SetLightGridColorsForCluster(
	const GridColorsCluster *cluster, GfxLightGridColors *colors)
{
	float mean[sizeof(GfxLightGridColors)];
	CalculateClusterMean(cluster, mean);
	unsigned char *rgb = colors->rgb[0];
	for (unsigned int i = 0; i < sizeof(GfxLightGridColors); ++i)
		rgb[i] = (unsigned char)(mean[i] + 0.5f);
}

/*
=============
CompareLightGridColors
=============
*/
static bool CompareLightGridColors(
	const GfxLightGridColors *a, const GfxLightGridColors *b, int *bestError)
{
	int error = 0;
	for (int i = 0; i < GFX_LIGHTGRID_SAMPLE_COUNT; ++i)
		for (int channel = 0; channel < 3; ++channel)
		{
			int delta = a->rgb[i][channel] - b->rgb[i][channel];
			error += delta * delta;
			if (error >= *bestError)
				return false;
		}
	*bestError = error;
	return true;
}

/*
=============
AssignLightGridColors
=============
*/
static unsigned short AssignLightGridColors(
	const GfxLightGridColors *color, unsigned short guess)
{
	int error = INT_MAX;
	CompareLightGridColors(color, &lightGridGlob.colors[guess], &error);
	if (!error)
		return guess;
	unsigned short best = guess;
	unsigned int count = lightGridGlob.clusterCount;
	for (unsigned short i = 0; i < count; ++i)
		if (CompareLightGridColors(color, &lightGridGlob.colors[i], &error))
		{
			best = i;
			if (!error)
				break;
		}
	return best;
}

/*
=============
GuessLightGridColors
=============
*/
static void GuessLightGridColors(int pointIndex, int)
{
	unsigned short &colorsIndex = lightGridGlob.points[pointIndex].colorsIndex;
	colorsIndex = AssignLightGridColors(&lightGridGlob.colors[pointIndex], colorsIndex);
}

/*
=============
SwapClusters
=============
*/
static void SwapClusters(int a, int b)
{
	GfxLightGridColors colors = lightGridColors[a];
	lightGridColors[a] = lightGridColors[b];
	lightGridColors[b] = colors;
	GridColorsCluster cluster = lightGridGlob.clusters[a];
	lightGridGlob.clusters[a] = lightGridGlob.clusters[b];
	lightGridGlob.clusters[b] = cluster;
	for (unsigned int i = 0; i < lightGridGlob.pointCount; ++i)
	{
		if (lightGridGlob.points[i].colorsIndex == a)
			lightGridGlob.points[i].colorsIndex = (unsigned short)b;
		else if (lightGridGlob.points[i].colorsIndex == b)
			lightGridGlob.points[i].colorsIndex = (unsigned short)a;
	}
}

/*
=============
ImproveLightGridValues
=============
*/
static void ImproveLightGridValues(int threadCount)
{
	unsigned int (*sums)[sizeof(GfxLightGridColors)] = new (std::nothrow) unsigned int[lightGridGlob.clusterCount][sizeof(GfxLightGridColors)];
	unsigned int sumsSize = lightGridGlob.clusterCount * sizeof(*sums);
	if (!sums)
		ErrorMsg("Couldn't allocate %i bytes for light grid color sums", sumsSize);
	memset(sums, 0, sumsSize);
	unsigned int *counts = new (std::nothrow) unsigned int[lightGridGlob.clusterCount];
	if (!counts)
		ErrorMsg("Couldn't allocate %i bytes for light grid color counts", options.mask * sizeof(*counts));
	memset(counts, 0, lightGridGlob.clusterCount * sizeof(*counts));
	BeginProgress("Improving quantization...");
	ForEachQuantum(lightGridGlob.pointCount, GuessLightGridColors, threadCount);
	EndProgress();
	for (unsigned int point = 0; point < lightGridGlob.pointCount; ++point)
	{
		++counts[lightGridGlob.points[point].colorsIndex];
		unsigned int *sum = sums[lightGridGlob.points[point].colorsIndex];
		const unsigned char *colorValues = &lightGridGlob.colors[point].rgb[0][0];
		for (unsigned int color = 0; color < sizeof(GfxLightGridColors); ++color)
			sum[color] += colorValues[color];
	}
	unsigned int cluster = 0;
	while (cluster < (unsigned int)lightGridColorCount)
	{
		if (!counts[cluster])
		{
			--lightGridColorCount;
			counts[cluster] = counts[lightGridColorCount];
			memcpy(sums[cluster], sums[lightGridColorCount], sizeof(*sums));
			for (unsigned int point = 0; point < lightGridGlob.pointCount; ++point)
				if (lightGridGlob.points[point].colorsIndex == lightGridColorCount)
					lightGridGlob.points[point].colorsIndex = cluster;
		}
		else
		{
			unsigned int *sum = sums[cluster];
			unsigned char *colorValues = lightGridColors[cluster].rgb[0];
			for (unsigned int color = 0; color < sizeof(GfxLightGridColors); ++color)
				colorValues[color] = (counts[cluster] / 2 + sum[color]) / counts[cluster];
			++cluster;
		}
	}
	delete[] counts;
	delete[] sums;
}

/*
=============
GetClusterDefaultScore
=============
*/
static unsigned int GetClusterDefaultScore(const GridColorsCluster *cluster)
{
	unsigned int score = 0;
	for (unsigned int i = 0; i < cluster->count; ++i)
	{
		unsigned int point = lightGridGlob.colorMapping[cluster->first + i];
		if (point == lightGridGlob.pointCount - 1)
			return 0;
		if (lightGridGlob.points[point].primaryLight == options.sunPrimaryLightIndex)
			++score;
	}
	return score;
}

/*
=============
ClusterLightGridValues
=============
*/
static void ClusterLightGridValues(int threadCount)
{
	lightGridGlob.colorMapping = new (std::nothrow) unsigned int[lightGridGlob.pointCount];
	if (!lightGridGlob.colorMapping)
		ErrorMsg("Couldn't allocate %i bytes for light grid color mapping", lightGridGlob.pointCount * sizeof(*lightGridGlob.colorMapping));
	lightGridGlob.clusters = new (std::nothrow) GridColorsCluster[options.mask];
	if (!lightGridGlob.clusters)
		ErrorMsg("Couldn't allocate %i bytes for light grid colors", options.mask * sizeof(*lightGridGlob.clusters));
	for (unsigned int i = 0; i < lightGridGlob.pointCount; ++i)
		lightGridGlob.colorMapping[i] = i;
	lightGridGlob.clusterCount = 1;
	lightGridGlob.clusters[0].first = 0;
	lightGridGlob.clusters[0].count = lightGridGlob.pointCount;
	CalculateClusterMeanAndVariance(&lightGridGlob.clusters[0]);
	while (lightGridGlob.clusterCount < options.mask)
	{
		GridColorsCluster *cluster = ChooseClusterToSplit();
		if (cluster->maxDeviation <= options.gridMaxColorError && lightGridGlob.clusterCount >= 2)
			break;
		SplitCluster(cluster);
	}
	unsigned int bestCluster = 0, bestScore = 0;
	for (unsigned int i = 0; i < lightGridGlob.clusterCount; ++i)
	{
		GridColorsCluster *cluster = &lightGridGlob.clusters[i];
		for (unsigned int j = cluster->first; j < cluster->first + cluster->count; ++j)
			lightGridGlob.points[lightGridGlob.colorMapping[j]].colorsIndex = i;
		SetLightGridColorsForCluster(cluster, &lightGridColors[i]);
		unsigned int score = GetClusterDefaultScore(cluster);
		if (bestScore < score)
		{
			bestScore = score;
			bestCluster = i;
		}
	}
	SwapClusters(0, bestCluster);
	SwapClusters(1, lightGridGlob.points[lightGridGlob.pointCount - 1].colorsIndex);
	lightGridColorCount = lightGridGlob.clusterCount;
	if (options.improveGridQuantization)
		ImproveLightGridValues(threadCount);
	delete[] lightGridGlob.clusters;
	lightGridGlob.clusters = 0;
	delete[] lightGridGlob.colorMapping;
	lightGridGlob.colorMapping = 0;
	--lightGridGlob.pointCount;
}

/*
=============
EmitEmptyLightGridBlock
=============
*/
static void EmitEmptyLightGridBlock(unsigned int columns)
{
	while (columns > 255)
	{
#line 1572 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
		assert( lightGridRowDataUsed + 2 < MAX_MAP_LIGHTGRID_POINTS * 3 );
		lightGridRowData[lightGridRowDataUsed] = 255;
		lightGridRowData[lightGridRowDataUsed + 1] = 0;
		lightGridRowDataUsed += 2;
		columns -= 255;
	}
#line 1579 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( lightGridRowDataUsed + 2 < MAX_MAP_LIGHTGRID_POINTS * 3 );
	lightGridRowData[lightGridRowDataUsed] = (unsigned char)columns;
	lightGridRowData[lightGridRowDataUsed + 1] = 0;
	lightGridRowDataUsed += 2;
}

/*
=============
EmitDefaultLightGridEntry
=============
*/
/* Dead-code reconstruction (not original source): EmitDefaultLightGridEntry. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
#line 1590
void EmitDefaultLightGridEntry()
{
#line 1588 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( lightGridEntryCount < MAX_MAP_LIGHTGRID_POINTS );
	lightGridEntries[lightGridEntryCount].colorsIndex = 0;
	lightGridEntries[lightGridEntryCount].primaryLightIndex = (unsigned char)options.sunPrimaryLightIndex;
	lightGridEntries[lightGridEntryCount].needsTrace = 0;
	++lightGridEntryCount;
}

/*
=============
EmitLightGridEntry
=============
*/
/* Dead-code reconstruction (not original source): EmitLightGridEntry. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1601
static void EmitLightGridEntry(const GridSamplePoint *point)
{
#line 1598 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( lightGridEntryCount < MAX_MAP_LIGHTGRID_POINTS );
	lightGridEntries[lightGridEntryCount].colorsIndex = point->colorsIndex;
	lightGridEntries[lightGridEntryCount].primaryLightIndex = point->primaryLight;
	lightGridEntries[lightGridEntryCount].needsTrace = point->needsTrace;
	++lightGridEntryCount;
}

/*
=============
EmitLightGridBlock
=============
*/
static void EmitLightGridBlock( unsigned int runCount, const unsigned short bounds[2], const unsigned short rowBounds[2],
								unsigned int beginBlock, unsigned int endBlock )
{
	unsigned int height = bounds[1] - bounds[0] + 1;
	if ( height > 255 )
		ErrorMsg( "light grid vertical variation is too extreme" );
#line 1620 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	vassert( runCount * height >= endBlock - beginBlock, "%i, %i", runCount * height, endBlock - beginBlock );
	unsigned int pointIndex = beginBlock;
	for ( unsigned int colOffset = 0; colOffset < runCount; ++colOffset )
	{
		for ( unsigned int z = 0; z < height; ++z )
		{
			if ( lightGridGlob.points[pointIndex].pos[2] == lightGridGlob.points[beginBlock].pos[2] + z )
			{
#line 1629 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
				assert( lightGridGlob.points[pointIndex].pos[lightGridHeader.colAxis] == lightGridGlob.points[beginBlock].pos[lightGridHeader.colAxis] + colOffset );
				EmitLightGridEntry( &lightGridGlob.points[pointIndex] );
				++pointIndex;
			}
			else
				EmitDefaultLightGridEntry();
		}
	}
#line 1639 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( pointIndex == endBlock );
	unsigned int offset = bounds[0] - rowBounds[0];
	bool wide = rowBounds[1] - rowBounds[0] + 1 > 255;
	do
	{
		int count = ((int)runCount <= 255) ? (int)runCount : 255;
#line 1647 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
		assert( lightGridRowDataUsed + 3 < MAX_MAP_LIGHTGRID_POINTS * 3 );
		lightGridRowData[lightGridRowDataUsed] = count;
		lightGridRowData[lightGridRowDataUsed + 1] = height;
		lightGridRowData[lightGridRowDataUsed + 2] = offset;
		lightGridRowDataUsed += 3;
		if ( wide )
			lightGridRowData[lightGridRowDataUsed++] = offset >> 8;
		runCount -= count;
	} while ( runCount );
}

/*
=============
CompressLightGridRow
=============
*/
static void CompressLightGridRow(unsigned int first, unsigned int end, unsigned short rowBounds[2])
{
	LightGridRowHeader header;
	header.firstEntry = lightGridEntryCount;
	header.firstColumn = lightGridGlob.points[first].pos[lightGridHeader.colAxis];
	header.columnCount = lightGridGlob.points[end - 1].pos[lightGridHeader.colAxis] - header.firstColumn + 1;
	header.minZ = rowBounds[0];
	header.zCount = rowBounds[1] - header.minZ + 1;
	memcpy(lightGridRowData + lightGridRowDataUsed, &header, sizeof(header));
	lightGridRowDataUsed += sizeof(header);
	unsigned int blockFirst = 0;
	unsigned short blockBounds[2] = {65535, 0};
	unsigned short blockColumn = 65535, blockColumns = 0;
	unsigned int point = first;
	while (point != end)
	{
		unsigned short column = lightGridGlob.points[point].pos[lightGridHeader.colAxis];
		unsigned int next = point + 1;
		while (next != end && lightGridGlob.points[next].pos[lightGridHeader.colAxis] == column)
			++next;
		unsigned short bounds[2] = {lightGridGlob.points[point].pos[2], lightGridGlob.points[next - 1].pos[2]};
		if (column == blockColumn + blockColumns && bounds[0] == blockBounds[0] && bounds[1] == blockBounds[1] && blockColumns < 255)
			++blockColumns;
		else
		{
			if (blockColumns)
			{
				EmitLightGridBlock(blockColumns, blockBounds, rowBounds, blockFirst, point);
				if (column != blockColumn + blockColumns)
					EmitEmptyLightGridBlock(column - blockColumn - blockColumns);
			}
			blockFirst = point;
			blockBounds[0] = bounds[0];
			blockBounds[1] = bounds[1];
			blockColumn = column;
			blockColumns = 1;
		}
		point = next;
	}
	EmitLightGridBlock(blockColumns, blockBounds, rowBounds, blockFirst, end);
	lightGridRowDataUsed = (lightGridRowDataUsed + 3) & ~3;
}

/*
=============
EncodeLightGrid
=============
*/
static void EncodeLightGrid()
{
#line 1795 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	assert( lightGridEntryCount == 0 );
	unsigned int first = 0;
	while (first < lightGridGlob.pointCount)
	{
		const GridSamplePoint *point = &lightGridGlob.points[first];
		unsigned short row = point->pos[lightGridHeader.rowAxis];
		unsigned short bounds[2] = {point->pos[2], point->pos[2]};
		unsigned int count = 1;
		while (first + count < lightGridGlob.pointCount)
		{
			point = &lightGridGlob.points[first + count];
			if (point->pos[lightGridHeader.rowAxis] != row)
				break;
			unsigned short height = point->pos[2];
			if (bounds[0] > height)
				bounds[0] = height;
			if (bounds[1] < height)
				bounds[1] = height;
			++count;
		}
		unsigned short rowIndex = row - lightGridHeader.mins[lightGridHeader.rowAxis];
		lightGridHeader.rowDataStart[rowIndex] = (unsigned int)lightGridRowDataUsed >> 2;
#line 1816 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
		vassert( static_cast< uint >( lightGridHeader.rowDataStart[rowIndex] * 4 ) == lightGridRowDataUsed, "%i, %i", lightGridHeader.rowDataStart[rowIndex] * 4, lightGridRowDataUsed );
		CompressLightGridRow(first, first + count, bounds);
#line 1818 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
		assert( lightGridHeader.rowDataStart[rowIndex] != lightGridRowDataUsed );
		first += count;
	}
#line 1821 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	vassert( lightGridEntryCount >= lightGridGlob.pointCount, "%i, %i", lightGridEntryCount, lightGridGlob.pointCount );
}

/*
=============
PrepareLightGridHeaderAndSortPoints
=============
*/
static void PrepareLightGridHeaderAndSortPoints()
{
	if (!lightGridGlob.pointCount)
	{
		lightGridHeader.mins[0] = 0;
		lightGridHeader.mins[1] = 0;
		lightGridHeader.mins[2] = 0;
		lightGridHeader.maxs[0] = 0;
		lightGridHeader.maxs[1] = 0;
		lightGridHeader.maxs[2] = 0;
		return;
	}
	lightGridHeader.mins[0] = 65535;
	lightGridHeader.mins[1] = 65535;
	lightGridHeader.mins[2] = 65535;
	lightGridHeader.maxs[0] = 0;
	lightGridHeader.maxs[1] = 0;
	lightGridHeader.maxs[2] = 0;
	for (unsigned int i = 0; i < lightGridGlob.pointCount; ++i)
	{
		lightGridHeader.mins[0] = (lightGridHeader.mins[0] > lightGridGlob.points[i].pos[0]) ? lightGridGlob.points[i].pos[0] : lightGridHeader.mins[0];
		lightGridHeader.maxs[0] = (lightGridHeader.maxs[0] < lightGridGlob.points[i].pos[0]) ? lightGridGlob.points[i].pos[0] : lightGridHeader.maxs[0];
		lightGridHeader.mins[1] = (lightGridHeader.mins[1] > lightGridGlob.points[i].pos[1]) ? lightGridGlob.points[i].pos[1] : lightGridHeader.mins[1];
		lightGridHeader.maxs[1] = (lightGridHeader.maxs[1] < lightGridGlob.points[i].pos[1]) ? lightGridGlob.points[i].pos[1] : lightGridHeader.maxs[1];
		lightGridHeader.mins[2] = (lightGridHeader.mins[2] > lightGridGlob.points[i].pos[2]) ? lightGridGlob.points[i].pos[2] : lightGridHeader.mins[2];
		lightGridHeader.maxs[2] = (lightGridHeader.maxs[2] < lightGridGlob.points[i].pos[2]) ? lightGridGlob.points[i].pos[2] : lightGridHeader.maxs[2];
	}
	if (lightGridHeader.maxs[1] - lightGridHeader.mins[1] < lightGridHeader.maxs[0] - lightGridHeader.mins[0])
	{
		lightGridHeader.rowAxis = 1;
		lightGridHeader.colAxis = 0;
	}
	else
	{
		lightGridHeader.rowAxis = 0;
		lightGridHeader.colAxis = 1;
	}
	memset(lightGridHeader.rowDataStart, 255, sizeof(lightGridHeader.rowDataStart));
	std::sort(lightGridGlob.points, lightGridGlob.points + lightGridGlob.pointCount, GridSamplePointSortsBefore);
}

/*
=============
CalculateLightGrid
=============
*/
void CalculateLightGrid(int threadCount)
{
	lightGridColorCount = 0;
	lightGridEntryCount = 0;
	lightGridRowDataUsed = 0;
	LoadGridPoints();
	PrepareLightGridHeaderAndSortPoints();
	RemoveBadOrDuplicateGridPoints();
	RemoveExcludedGridPoints();
	PrepareLightGridHeaderAndSortPoints();
	InsertIntermediateGridPoints();
	if (!lightGridGlob.pointCount)
		return;
	if (lightGridGlob.pointCount > MAX_MAP_LIGHTGRID_POINTS)
		ErrorMsg("Need %i light grid sample points, but the limit is %i\n", lightGridGlob.pointCount, MAX_MAP_LIGHTGRID_POINTS);
#line 1914 "C:\\trees\\cod3\\cod3src\\cod2rad\\lightgrid.cpp"
	vassert( lightGridHeader.mins[0] <= lightGridHeader.maxs[0], "%i, %i", lightGridHeader.mins[0], lightGridHeader.maxs[0] );
	vassert( lightGridHeader.mins[1] <= lightGridHeader.maxs[1], "%i, %i", lightGridHeader.mins[1], lightGridHeader.maxs[1] );
	vassert( lightGridHeader.mins[2] <= lightGridHeader.maxs[2], "%i, %i", lightGridHeader.mins[2], lightGridHeader.maxs[2] );
	if (lightGridHeader.maxs[0] > 8192 || lightGridHeader.maxs[1] > 8192 || lightGridHeader.maxs[2] > 4096)
		ErrorMsg("light grid extends past world bounds");
	GenerateGridSamples();
	Vec3Scale(options.skyColor, 4.0f / options.doubleTraces, lightGridGlob.colorScale);
	lightGridGlob.sampleScale = 4.0f / options.doubleTraces;
	lightGridGlob.colors = new (std::nothrow) GfxLightGridColors[lightGridGlob.pointCount + 1];
	if (!lightGridGlob.colors)
		ErrorMsg("Couldn't allocate %i bytes to hold light grid colors", (lightGridGlob.pointCount + 1) * sizeof(GfxLightGridColors));
	SetupLightRegions();
	BeginProgress("Calculating light grid...");
	ForEachQuantum(lightGridGlob.pointCount, ProcessLightGridPoint, threadCount);
	EndProgress();
	AddSkyGridSamplePoint();
	PrintMsg("----------------------------------------\nQuantizing light grid colors...\n");
	ClusterLightGridValues(threadCount);
	PrintMsg("----------------------------------------\nEncoding light grid...\n");
	EncodeLightGrid();
	delete[] lightGridGlob.colors;
}

