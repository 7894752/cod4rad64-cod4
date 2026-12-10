/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
#line 1 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
#include "cmdlib.h"
#include "mathlib.h"
#include "bspfile.h"
#include "q_shared.h"
#include "../src/universal/q_parse.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include <windows.h>
#include <limits.h>


#define BSP_EXTENSION_SUFFIX		"bsp"
#define PORTAL_EXTENSION_SUFFIX		"prt"
#define POLYFILE_EXTENSION_SUFFIX	"poly"
#define ENTITY_ORIGIN_TEXT_CAPACITY 32
#define ENTITY_PAIR_LINE_CAPACITY 2048

typedef unsigned int uint;

int diskBrushModelCount;
DiskModel diskBrushModels[MAX_MAP_MODELS];
int numShaders;
dmaterial_t dshaders[MAX_MAP_MATERIALS];
int entdatasize;
char dentdata[MAX_MAP_ENTSTRING];
int numleafs;
DiskLeaf dleafs[MAX_MAP_LEAFS];
int numplanes;
dplane_t dplanes[MAX_MAP_PLANES];
int numnodes;
dnode_t dnodes[MAX_MAP_NODES];
int numleafsurfaces;
int dleafsurfaces[MAX_MAP_LEAFFACES];
int numleafbrushes;
int dleafbrushes[MAX_MAP_LEAFBRUSHES];
int numbrushes;
dbrush_t dbrushes[MAX_MAP_BRUSHES];
int numbrushsides;
dbrushside_t dbrushsides[MAX_MAP_BRUSHSIDES];
unsigned char dbrushsideEdgeCounts[MAX_MAP_BRUSHSIDES];
unsigned char dbrushedges[2097152];
int numbrushedges;
int collisionVertCount;
vec3_t collisionVerts[MAX_MAP_COLLISIONVERTS];
int collisionTriCount;
unsigned short collisionTris[MAX_MAP_COLLISIONTRIS][3];
unsigned char collisionTriEdgeIsWalkable[49152];
int collisionBorderCount;
dcollisionBorder_t collisionBorders[MAX_MAP_COLLISIONBORDERS];
int collisionPartCount;
dcollisionPartition_t collisionParts[MAX_MAP_COLLISIONPARTITIONS];
int collisionAabbCount;
CollisionAabbTree collisionAabbs[MAX_MAP_COLLISIONAABBS];
int numLightBytes;
unsigned char lightBytes[MAX_MAP_LIGHTBYTES];
int numVisBytes;
unsigned char visBytes[MAX_MAP_VISIBILITY];
unsigned int diskVertCount[2];
DiskGfxVertex diskGfxVertices[2][MAX_MAP_DRAW_VERTS];
unsigned char diskVertLayerData[2097152];
int diskVertLayerDataUsed;
int drawIndexCount[2];
unsigned short drawIndexes[2][MAX_MAP_DRAW_INDICES];
int diskTriSoupCount[2];
DiskTriangleSoup diskTriSoups[2][MAX_MAP_TRIANGLE_SURFS];
int numCullGroups;
DiskGfxCullGroup cullGroups[2][MAX_MAP_CULLGROUPS];
int numCullGroupIndexes;
int cullGroupIndexes[MAX_MAP_CULLGROUP_INDEXES];
int numPortalVerts;
vec3_t dportalVerts[MAX_MAP_PORTAL_VERTS];
int diskAabbTreeCount[2];
DiskGfxAabbTree diskAabbTrees[2][MAX_MAP_AABB_TREES];
int numCells;
DiskGfxCell dcells[MAX_MAP_CELLS];
int numPortals;
DiskGfxPortal dportals[MAX_MAP_BSP_PORTALS];
unsigned int numReflectionProbes;
DiskReflectionProbe reflectionProbes[MAX_MAP_REFLECTION_PROBES];
DiskPrimaryLight primaryLights[255];
int primaryLightCount;
LightGridHeader lightGridHeader;
unsigned char lightGridRowData[262144];
unsigned int lightGridRowDataUsed;
GfxLightGridEntry lightGridEntries[MAX_MAP_LIGHTGRID_ENTRIES];
unsigned int lightGridEntryCount;
GfxLightGridColors lightGridColors[MAX_MAP_LIGHTGRID_COLORS];
unsigned int lightGridColorCount;
unsigned char lightRegions[255];
int lightRegionCount;
DiskLightRegionHull lightRegionHulls[2040];
int lightRegionHullCount;
DiskLightRegionAxis lightRegionAxes[16320];
int lightRegionAxisCount;
unsigned char dpaths[MAX_MAP_PATHBYTES];
int pathSize = 0;
int num_entities;
entity_t entities[MAX_MAP_ENTITIES];
char bspFileExtension[10];
char prtFileExtension[10];
char polyFileExtension[10];

struct DiskTriangleSoup8
{
    unsigned short materialIndex;
    unsigned char lightmapIndex, reflectionProbeIndex;
    unsigned int firstVertex;
    unsigned short vertexCount, indexCount;
    unsigned int firstIndex;
};
struct DiskTriangleSoup12
{
    unsigned short materialIndex;
    unsigned char lightmapIndex, reflectionProbeIndex;
    unsigned int firstVertexLayerData, firstVertex;
    unsigned short vertexCount, indexCount;
    unsigned int firstIndex;
};
struct DiskLeaf14
{
    unsigned int cluster, unused0, firstCollAabbIndex, collAabbCount;
    unsigned int firstLeafBrush, leafBrushCount, cellIndex, unused1, unused2;
};
struct DiskGfxCell14
{
    float mins[3], maxs[3];
    int firstPortal;
    unsigned int portalCount, firstAabbTree, aabbTreeCount, firstCullGroup;
    unsigned int unused[2];
};
struct DiskGfxCell21
{
    float mins[3], maxs[3];
    unsigned short firstPortal, reflectionProbe;
    unsigned int portalCount, firstAabbTree, aabbTreeCount, firstCullGroup;
};
struct DiskPrimaryLight_Version16
{
    unsigned char unused[3], type;
    float color[3], dir[3], origin[3], radius, cosHalfFovOuter, cosHalfFovInner;
    unsigned int exponent;
    char defName[40];
};
struct DiskReflectionProbe11
{
    float origin[3];
    unsigned char pixels[131064];
};

/* Dead-code reconstruction (not original source): BspAlignedPackedCount. This BSP storage helper
   rounds packed byte counts to alignment. The shipped binary contains an unreferenced copy of this
   function; its original name is not known. */
#line 150
static int BspAlignedPackedCount(int triCount)
{
	return (((triCount * 3 + 7) >> 3) + 3) & ~3;
}

static const void *ValidateLumpData(
	const BspHeader *header, LumpType type, uint offset, uint length, uint elemSize,
	uint capacity, uint *count)
{
	if (length % elemSize)
		Error("LoadBspFile: lump %i has odd size", type);
	if (length > capacity)
		Error("LoadBspFile: buffer for lump %i is too small (%i < %i)", type, capacity, length);
	*count = length / elemSize;
	return (const byte *)header + offset;
}

static const void *GetLumpData(
	const BspHeader *header, LumpType type, uint elemSize, uint capacity, uint *count)
{
	const BspLegacyLump *lump;
	const BspLump *chunk;
	uint offset;

	if (header->version <= 18)
	{
		lump = &((const BspLegacyHeader *)header)->lumps[type];
		if (type >= 47)
		{
			*count = 0;
			return 0;
		}
		return ValidateLumpData(header, type, lump->offset, lump->length, elemSize, capacity, count);
	}
	offset = 12 + sizeof(BspLump) * header->chunkCount;
	for (uint i = 0; i < header->chunkCount; ++i)
	{
		chunk = &header->chunks[i];
		if (chunk->type == type)
			return ValidateLumpData(header, type, offset, chunk->length, elemSize, capacity, count);
		offset += (chunk->length + 3) & ~3u;
	}
	*count = 0;
	return 0;
}

static uint CopyLump(
	const BspHeader *header, LumpType type, void *dest, uint elemSize, uint capacity)
{
	uint count;
	const void *data = GetLumpData(header, type, elemSize, capacity, &count);
	if (count)
		memcpy(dest, data, count * elemSize);
	return count;
}

static uint CopyTrianglesLump_Version12(
	const BspHeader *header, LumpType type, DiskTriangleSoup *out, uint elemSize, uint capacity)
{
	uint count;
	const DiskTriangleSoup12 *in = (const DiskTriangleSoup12 *)GetLumpData(header, type, elemSize, capacity, &count);
	if (!count)
		return 0;
	for (uint i = 0; i < count; ++i)
	{
		out[i].materialIndex = in[i].materialIndex;
		out[i].lightmapIndex = in[i].lightmapIndex;
		out[i].reflectionProbeIndex = in[i].reflectionProbeIndex;
		out[i].primaryLightIndex = 0;
		out[i].flags = 1;
		out[i].firstVertexLayerData = in[i].firstVertexLayerData;
		out[i].firstVertex = in[i].firstVertex;
		out[i].vertexCount = in[i].vertexCount;
		out[i].indexCount = in[i].indexCount;
		out[i].firstIndex = in[i].firstIndex;
	}
	return count;
}

static uint CopyTrianglesLump_Version8(
	const BspHeader *header, LumpType type, DiskTriangleSoup *out, uint elemSize, uint capacity)
{
	uint count;
	const DiskTriangleSoup8 *in = (const DiskTriangleSoup8 *)GetLumpData(header, type, elemSize, capacity, &count);
	if (!count)
		return 0;
	for (uint i = 0; i < count; ++i)
	{
		out[i].materialIndex = in[i].materialIndex;
		out[i].lightmapIndex = in[i].lightmapIndex;
		out[i].reflectionProbeIndex = in[i].reflectionProbeIndex;
		out[i].primaryLightIndex = 0;
		out[i].flags = 1;
		out[i].firstVertexLayerData = 0;
		out[i].firstVertex = in[i].firstVertex;
		out[i].vertexCount = in[i].vertexCount;
		out[i].indexCount = in[i].indexCount;
		out[i].firstIndex = in[i].firstIndex;
	}
	return count;
}

static uint CopyLeafsLump_Version14(
	const BspHeader *header, LumpType type, DiskLeaf *dest, uint elemSize, uint capacity)
{
	uint count;
	const DiskLeaf14 *in = (const DiskLeaf14 *)GetLumpData(header, type, elemSize, capacity, &count);
	if (!count)
		return 0;
	for (uint i = 0; i < count; ++i)
	{
		const DiskLeaf14 &leaf = in[i];
		DiskLeaf &out = dest[i];
		out.cluster = leaf.cluster;
		out.firstCollAabbIndex = leaf.firstCollAabbIndex;
		out.collAabbCount = leaf.collAabbCount;
		out.firstLeafBrush = leaf.firstLeafBrush;
		out.leafBrushCount = leaf.leafBrushCount;
		out.cellIndex = leaf.cellIndex;
	}
	return count;
}

/* Dead-code reconstruction (not original source): LoadBspFileHeader. Loads and validates a BSP file
   header; inlined at call sites, leaving an unreferenced standalone copy. Its original name is not
   known. */
#line 270
static bool LoadBspFileHeader(const char *filename, BspHeader **buffer, bool allowMissing)
{
    if (LoadFile(filename, (void **)buffer) < 0)
    {
        if (!allowMissing)
            Error("Could not load file '%s'\n", filename);
        return false;
    }
    if ((*buffer)->ident != BSP_IDENT)
    {
        free(*buffer);
        if (!allowMissing)
            Error("%s is not a IBSP file", filename);
        return false;
    }
    return true;
}

static void CopyLumpReflectionProbes_Version11(const BspHeader *header)
{
	const DiskReflectionProbe11 *in = (const DiskReflectionProbe11 *)
	    GetLumpData(header, LUMP_REFLECTION_PROBES, 131076, sizeof(in), &numReflectionProbes);
	if ((uint)numReflectionProbes > MAX_MAP_REFLECTION_PROBES)
		Error("Map has too many reflection probes %d > %d", numReflectionProbes, MAX_MAP_REFLECTION_PROBES);
	for (uint i = 0; i < numReflectionProbes; ++i)
	{
		memcpy(reflectionProbes[i].origin, in[i].origin, sizeof(in[i].origin));
		memcpy(reflectionProbes[i].pixels, in[i].pixels, sizeof(in[i].pixels));
		reflectionProbes[i].name[0] = 0;
	}
}

/* Dead-code reconstruction (not original source): LoadReflectionProbes. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 302
void LoadReflectionProbes(const char *filename)
{
    BspHeader *header;
    if (!LoadBspFileHeader(filename, &header, true))
    {
        numReflectionProbes = 0;
        return;
    }
    if (header->version <= 7)
        numReflectionProbes = 0;
    else if (header->version <= 11)
        CopyLumpReflectionProbes_Version11(header);
    else
        numReflectionProbes = CopyLump(header, LUMP_REFLECTION_PROBES, reflectionProbes, sizeof(reflectionProbes[0]), sizeof(reflectionProbes));
    free(header);
}

static void SanitizeLayeredMaterialNames()
{
    for (int materialIndex = 0; materialIndex < numShaders; ++materialIndex)
    {
        char *name = dshaders[materialIndex].material;
        if (name[0] == '*')
        {
            int from = 0;
            int to = 0;
            do
            {
                do
                {
                    name[++to] = name[++from];
                } while (isdigit(name[from]));
                to += (name[from] == 'n');
                from += 7;
#line 506 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
                iassert(name[from] == '_' || name[from] == '\0');
                name[to] = name[from];
            } while (name[to]);
        }
    }
}

static uint ConvertPrimaryLightsFromVersion14(
	DiskPrimaryLight_Version16 lights[], uint count)
{
	for (uint i = count; i > 0; --i)
	{
		lights[i] = lights[i - 1];
		++lights[i].type;
	}
	// Clear the first entry using the current disk format.
	memset(lights, 0, sizeof(DiskPrimaryLight));
#line 527 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
	sanityCheck(lights[0].type == GFX_LIGHT_TYPE_NONE);
	for (uint i = 0; i < (uint)diskTriSoupCount[0]; ++i)
	{
		if (diskTriSoups[0][i].primaryLightIndex == 255)
			diskTriSoups[0][i].primaryLightIndex = 0;
		else
			++diskTriSoups[0][i].primaryLightIndex;
	}
	return count + 1;
}

static uint CopyPrimaryLightsLump_Version16(
	const BspHeader *header, LumpType type, DiskPrimaryLight *out, uint elemSize, uint capacity)
{
	DiskPrimaryLight_Version16 oldLights[255];
	int lightCount = CopyLump(header, type, oldLights, sizeof(DiskPrimaryLight_Version16), sizeof(oldLights));
	if (header->version <= 14)
		lightCount = ConvertPrimaryLightsFromVersion14(oldLights, lightCount);
	for (int i = 0; i < lightCount; ++i)
	{
		out[i].type = oldLights[i].type;
		out[i].canUseShadowMap = 0;
		Vec3Copy(oldLights[i].color, out[i].color);
		Vec3Copy(oldLights[i].dir, out[i].dir);
		Vec3Copy(oldLights[i].origin, out[i].origin);
		out[i].radius = oldLights[i].radius;
		out[i].cosHalfFovOuter = oldLights[i].cosHalfFovOuter;
		out[i].cosHalfFovInner = oldLights[i].cosHalfFovInner;
		out[i].exponent = oldLights[i].exponent;
		out[i].rotationLimit = 1.0f;
		out[i].translationLimit = 0.0f;
		strcpy(out[i].defName, oldLights[i].defName);
	}
	return lightCount;
}

static uint CopyCellsLump_Version21(
	const BspHeader *header, LumpType type, DiskGfxCell *dest, uint elemSize, uint capacity)
{
	uint count;
	const DiskGfxCell21 *in = (const DiskGfxCell21 *)GetLumpData(header, type, elemSize, capacity, &count);
	if (!count)
		return 0;
	for (uint i = 0; i < count; ++i)
	{
		Vec3Copy(in[i].mins, dest[i].mins);
		Vec3Copy(in[i].maxs, dest[i].maxs);
		dest[i].firstPortal = truncate_cast<unsigned short>(in[i].firstPortal);
		dest[i].reflectionProbe = truncate_cast<unsigned short>(in[i].reflectionProbe);
		dest[i].portalCount = in[i].portalCount;
		dest[i].firstAabbTree = in[i].firstAabbTree;
		dest[i].aabbTreeCount = in[i].aabbTreeCount;
		dest[i].firstCullGroup = in[i].firstCullGroup;
		memset(dest[i].lightBits, 0, sizeof(dest[i].lightBits));
		dest[i].useCellLightBits = 1;
	}
	return count;
}

static uint CopyCellsLump_Version14(
	const BspHeader *header, LumpType type, DiskGfxCell *dest, uint elemSize, uint capacity)
{
	uint count;
	const DiskGfxCell14 *in = (const DiskGfxCell14 *)GetLumpData(header, type, elemSize, capacity, &count);
	if (!count)
		return 0;
	for (uint i = 0; i < count; ++i)
	{
		Vec3Copy(in[i].mins, dest[i].mins);
		Vec3Copy(in[i].maxs, dest[i].maxs);
		dest[i].firstPortal = truncate_cast<unsigned short>(in[i].firstPortal);
		dest[i].reflectionProbe = 65535;
		dest[i].portalCount = in[i].portalCount;
		dest[i].firstAabbTree = in[i].firstAabbTree;
		dest[i].aabbTreeCount = in[i].aabbTreeCount;
		dest[i].firstCullGroup = in[i].firstCullGroup;
		memset(dest[i].lightBits, 0, sizeof(dest[i].lightBits));
	}
	return count;
}

void LoadBspFile(const char *filename, int allowConversion)
{
	BspHeader *header;
	LoadBspFileHeader(filename, &header, false);
	if (header->version < 6)
		Error("%s is version %i, but %i is the oldest supported version", filename, header->version, 6);
	if (header->version > BSP_VERSION)
		Error("%s is version %i, but the compiler uses older version %i", filename, header->version, BSP_VERSION);
	if (header->version != BSP_VERSION && !allowConversion)
		Error("bsp is version %i, not %i - recompile to fix", header->version, BSP_VERSION);
	numShaders = CopyLump(header, LUMP_MATERIALS, dshaders, sizeof(dshaders[0]), sizeof(dshaders));
	if (header->version < 10)
		SanitizeLayeredMaterialNames();
	if (header->version >= 7)
		numLightBytes = CopyLump(header, LUMP_LIGHTBYTES, lightBytes, 1, sizeof(lightBytes));
	else
		numLightBytes = 0;
	if (header->version < 16)
	{
		lightGridRowDataUsed = 0;
		lightGridEntryCount = 0;
		lightGridColorCount = 0;
	}
	else
	{
		CopyLump(header, LUMP_LIGHTGRIDHEADER, &lightGridHeader, 1, sizeof(lightGridHeader));
		lightGridRowDataUsed = CopyLump(header, LUMP_LIGHTGRIDROWS, lightGridRowData, 1, sizeof(lightGridRowData));
		lightGridEntryCount = CopyLump(header, LUMP_LIGHTGRIDENTRIES, lightGridEntries, sizeof(lightGridEntries[0]), sizeof(lightGridEntries));
		lightGridColorCount = CopyLump(header, LUMP_LIGHTGRIDCOLORS, lightGridColors, sizeof(lightGridColors[0]), sizeof(lightGridColors));
	}
	numplanes = CopyLump(header, LUMP_PLANES, dplanes, sizeof(dplanes[0]), sizeof(dplanes));
	numbrushsides = CopyLump(header, LUMP_BRUSHSIDES, dbrushsides, sizeof(dbrushsides[0]), sizeof(dbrushsides));
	uint sideCount = CopyLump(header, LUMP_BRUSHSIDEEDGECOUNTS, dbrushsideEdgeCounts, 1, sizeof(dbrushsideEdgeCounts));
	if (numbrushsides != sideCount)
		Error("Number of brush side edge counts does not equal the number of brush sides");
	numbrushedges = CopyLump(header, LUMP_BRUSHEDGES, dbrushedges, 1, sizeof(dbrushedges));
	numbrushes = CopyLump(header, LUMP_BRUSHES, dbrushes, sizeof(dbrushes[0]), sizeof(dbrushes));
	if (header->version <= 8)
		diskTriSoupCount[0] = CopyTrianglesLump_Version8(header, LUMP_TRIANGLES, diskTriSoups[0], sizeof(diskTriSoups[0][0]), sizeof(diskTriSoups[0]));
	else if (header->version <= 12)
		diskTriSoupCount[0] = CopyTrianglesLump_Version12(header, LUMP_TRIANGLES, diskTriSoups[0], sizeof(diskTriSoups[0][0]), sizeof(diskTriSoups[0]));
	else
		diskTriSoupCount[0] = CopyLump(header, LUMP_TRIANGLES, diskTriSoups[0], sizeof(diskTriSoups[0][0]), sizeof(diskTriSoups[0]));
	diskTriSoupCount[1] = CopyLump(header, LUMP_UNLAYERED_TRIANGLES, diskTriSoups[1], sizeof(diskTriSoups[1][0]), sizeof(diskTriSoups[1]));
	diskVertCount[0] = CopyLump(header, LUMP_DRAWVERTS, diskGfxVertices[0], sizeof(diskGfxVertices[0][0]), sizeof(diskGfxVertices[0]));
	diskVertCount[1] = CopyLump(header, LUMP_UNLAYERED_DRAWVERTS, diskGfxVertices[1], sizeof(diskGfxVertices[1][0]), sizeof(diskGfxVertices[1]));
	// Layered draw indices have a 2 MB input limit.
	drawIndexCount[0] = CopyLump(header, LUMP_DRAWINDICES, drawIndexes[0], 2, 0x200000);
	drawIndexCount[1] = CopyLump(header, LUMP_UNLAYERED_DRAWINDICES, drawIndexes[1], sizeof(drawIndexes[1][0]), sizeof(drawIndexes[1]));
	numCullGroups = CopyLump(header, LUMP_CULLGROUPS, cullGroups[0], 32, sizeof(cullGroups[0]));
	uint unlayeredCount = CopyLump(header, LUMP_UNLAYERED_CULLGROUPS, cullGroups[1], 32, sizeof(cullGroups[1]));
#line 653 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
	iassert(unlayeredCount == numCullGroups || unlayeredCount == 0);
	numCullGroupIndexes = CopyLump(header, LUMP_CULLGROUPINDICES, cullGroupIndexes, 4, sizeof(cullGroupIndexes));
	numPortalVerts = CopyLump(header, LUMP_PORTALVERTS, dportalVerts, 12, sizeof(dportalVerts));
	diskAabbTreeCount[0] = CopyLump(header, LUMP_AABBTREES, diskAabbTrees[0], 12, sizeof(diskAabbTrees[0]));
	diskAabbTreeCount[1] = CopyLump(header, LUMP_UNLAYERED_AABBTREES, diskAabbTrees[1], 12, sizeof(diskAabbTrees[1]));
	if (header->version <= 14)
		numCells = CopyCellsLump_Version14(header, LUMP_CELLS, dcells, 112, 114688);
	else if (header->version <= 21)
		numCells = CopyCellsLump_Version21(header, LUMP_CELLS, dcells, 112, 114688);
	else
		numCells = CopyLump(header, LUMP_CELLS, dcells, sizeof(dcells[0]), sizeof(dcells));
	numPortals = CopyLump(header, LUMP_PORTALS, dportals, 16, sizeof(dportals));
	numnodes = CopyLump(header, LUMP_NODES, dnodes, sizeof(dnodes[0]), sizeof(dnodes));
	if (header->version <= 14)
		numleafs = CopyLeafsLump_Version14(header, LUMP_LEAFS, dleafs, 24, 786432);
	else
		numleafs = CopyLump(header, LUMP_LEAFS, dleafs, sizeof(dleafs[0]), sizeof(dleafs));
	numleafbrushes = CopyLump(header, LUMP_LEAFBRUSHES, dleafbrushes, sizeof(dleafbrushes[0]), sizeof(dleafbrushes));
	numleafsurfaces = CopyLump(header, LUMP_LEAFSURFACES, dleafsurfaces, 4, sizeof(dleafsurfaces));
	collisionVertCount = CopyLump(header, LUMP_COLLISIONVERTS, collisionVerts, 12, sizeof(collisionVerts));
	collisionTriCount = CopyLump(header, LUMP_COLLISIONTRIS, collisionTris, 6, sizeof(collisionTris));
	CopyLump(header, LUMP_COLLISIONEDGEWALKABLE, collisionTriEdgeIsWalkable, 1, sizeof(collisionTriEdgeIsWalkable));
	collisionBorderCount = CopyLump(header, LUMP_COLLISIONBORDERS, collisionBorders, 28, sizeof(collisionBorders));
	collisionPartCount = CopyLump(header, LUMP_COLLISIONPARTITIONS, collisionParts, sizeof(collisionParts[0]), sizeof(collisionParts));
	collisionAabbCount = CopyLump(header, LUMP_COLLISIONAABBS, collisionAabbs, 32, sizeof(collisionAabbs));
	diskBrushModelCount = CopyLump(header, LUMP_MODELS, diskBrushModels, sizeof(diskBrushModels[0]), sizeof(diskBrushModels));
	numVisBytes = CopyLump(header, LUMP_VISIBILITY, visBytes, 1, sizeof(visBytes));
	entdatasize = CopyLump(header, LUMP_ENTITIES, dentdata, 1, sizeof(dentdata));
	if (header->version <= 13)
	{
		primaryLights[1].dir[0] = 0;
		primaryLights[1].dir[1] = 0;
		primaryLightCount = 2;
		primaryLights[1].type = 1;
		primaryLights[1].dir[2] = 1.0f;
	}
	else if (header->version <= 16)
		primaryLightCount = CopyPrimaryLightsLump_Version16(header, LUMP_PRIMARY_LIGHTS, primaryLights, sizeof(primaryLights[0]), sizeof(primaryLights));
	else
		primaryLightCount = CopyLump(header, LUMP_PRIMARY_LIGHTS, primaryLights, sizeof(primaryLights[0]), sizeof(primaryLights));
	lightRegionCount = CopyLump(header, LUMP_LIGHTREGIONS, lightRegions, 1, sizeof(lightRegions));
	lightRegionHullCount = CopyLump(header, LUMP_LIGHTREGION_HULLS, lightRegionHulls, sizeof(lightRegionHulls[0]), sizeof(lightRegionHulls));
	lightRegionAxisCount = CopyLump(header, LUMP_LIGHTREGION_AXES, lightRegionAxes, sizeof(lightRegionAxes[0]), sizeof(lightRegionAxes));
	pathSize = CopyLump(header, LUMP_PATHCONNECTIONS, dpaths, 1, sizeof(dpaths));
	if (header->version <= 7)
		numReflectionProbes = 0;
	else if (header->version <= 11)
		CopyLumpReflectionProbes_Version11(header);
	else
		numReflectionProbes = CopyLump(header, LUMP_REFLECTION_PROBES, reflectionProbes, sizeof(reflectionProbes[0]), sizeof(reflectionProbes));
	if (header->version >= 9)
		diskVertLayerDataUsed = CopyLump(header, LUMP_VERTEX_LAYER_DATA, diskVertLayerData, 1, sizeof(diskVertLayerData));
	else
		diskVertLayerDataUsed = 0;
	free(header);
}

/* Dead-code reconstruction (not original source): BspIntervalItemCount. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 563
static int BspIntervalItemCount()
{
	unsigned int i = lightGridHeader.rowAxis;
	int start = lightGridHeader.mins[i];
	int end = lightGridHeader.maxs[i];
	return end - start + 1;
}

/* Dead-code reconstruction (not original source): BspIntervalEncodedLength. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
#line 571
static int BspIntervalEncodedLength()
{
	return (int)(sizeof(unsigned short) * BspIntervalItemCount() + 20);
}

static void AddLump(BspHeader *header, const void *dataPointers[], LumpType type, const void *data, uint length)
{
#line 731 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
    iassert(header->chunkCount < BSP_CHUNK_LIMIT);
    if (length)
    {
        for (uint chunkIter = 0; chunkIter < header->chunkCount; ++chunkIter)
        {
#line 737 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
            assertWithInt(header->chunks[chunkIter].type != type, type);
        }
        header->chunks[header->chunkCount].type = type;
        header->chunks[header->chunkCount].length = length;
        dataPointers[header->chunkCount++] = data;
    }
}

static void AssertTrisValid(const DiskTriangleSoup *triSoups, uint triSoupCount, uint diskVertCount, unsigned short *diskIndices, int diskIndexCount)
{
	for (uint triSoupIter = 0; triSoupIter < triSoupCount; ++triSoupIter)
	{
#line 753 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
		vassert(triSoups[triSoupIter].firstVertex + triSoups[triSoupIter].vertexCount <= diskVertCount, "%i, %i", triSoups[triSoupIter].firstVertex + triSoups[triSoupIter].vertexCount, diskVertCount);
		vassert(triSoups[triSoupIter].firstIndex + triSoups[triSoupIter].indexCount <= diskIndexCount, "%i, %i", triSoups[triSoupIter].firstIndex + triSoups[triSoupIter].indexCount, diskIndexCount);
		for (uint indexIter = 0; indexIter < triSoups[triSoupIter].indexCount; ++indexIter)
			bcassert(diskIndices[triSoups[triSoupIter].firstIndex + indexIter], triSoups[triSoupIter].vertexCount);
	}
}

extern "C" void WriteBspFile(const char *filename)
{
	BspHeader headerStorage;
	const void *lumps[100];
	uint pad; // Contents of the alignment padding are unspecified.
	char text[1024];
	if (numnodes != (short)numnodes)
		Error("numnodes is %d, exceeds limit of %d.\n"
		      "Blocksize is a possible cause, try increasing it (0 will set it as large as possible).\n"
		      "Also, you might try making geometry detail.\n",
		      numnodes, 32767);
	BspHeader *header = &headerStorage;
	memset(header, 0, sizeof(headerStorage));
	FILE *f = fopen(filename, "wb");
	if (!f)
	{
		unsigned long attributes = GetFileAttributesA(filename);
		if (attributes == ~0ul || !(attributes & 1))
			Error("could not open '%s' for writing\n", filename);
		sprintf(text, "could not open '%s' for writing; replace read-only file?", filename);
		if (MessageBoxA(GetActiveWindow(), text, "OUTPUT FILE IS READ ONLY", MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
			return;
		SetFileAttributesA(filename, attributes & ~1u);
		f = fopen(filename, "wb");
		if (!f)
			Error("could not open '%s' for writing\n", filename);
	}
	header->ident = LittleLong(BSP_IDENT);
	header->version = LittleLong(BSP_VERSION);
	header->chunkCount = 0;
	AssertTrisValid(diskTriSoups[0], diskTriSoupCount[0], diskVertCount[0], drawIndexes[0], drawIndexCount[0]);
	AssertTrisValid(diskTriSoups[1], diskTriSoupCount[1], diskVertCount[1], drawIndexes[1], drawIndexCount[1]);
	AddLump(header, lumps, LUMP_MATERIALS, dshaders, numShaders * sizeof(dshaders[0]));
	AddLump(header, lumps, LUMP_LIGHTBYTES, lightBytes, numLightBytes);
	AddLump(header, lumps, LUMP_LIGHTGRIDHEADER, &lightGridHeader, BspIntervalEncodedLength());
	AddLump(header, lumps, LUMP_LIGHTGRIDROWS, lightGridRowData, lightGridRowDataUsed);
	AddLump(header, lumps, LUMP_LIGHTGRIDENTRIES, lightGridEntries, lightGridEntryCount * sizeof(lightGridEntries[0]));
	AddLump(header, lumps, LUMP_LIGHTGRIDCOLORS, lightGridColors, lightGridColorCount * sizeof(lightGridColors[0]));
	AddLump(header, lumps, LUMP_PLANES, dplanes, numplanes * sizeof(dplanes[0]));
	AddLump(header, lumps, LUMP_BRUSHSIDES, dbrushsides, numbrushsides * sizeof(dbrushsides[0]));
	AddLump(header, lumps, LUMP_BRUSHSIDEEDGECOUNTS, dbrushsideEdgeCounts, numbrushsides);
	AddLump(header, lumps, LUMP_BRUSHEDGES, dbrushedges, numbrushedges);
	AddLump(header, lumps, LUMP_BRUSHES, dbrushes, numbrushes * sizeof(dbrushes[0]));
	AddLump(header, lumps, LUMP_TRIANGLES, diskTriSoups[0], diskTriSoupCount[0] * sizeof(diskTriSoups[0][0]));
	AddLump(header, lumps, LUMP_DRAWVERTS, diskGfxVertices[0], diskVertCount[0] * sizeof(diskGfxVertices[0][0]));
	AddLump(header, lumps, LUMP_VERTEX_LAYER_DATA, diskVertLayerData, diskVertLayerDataUsed);
	AddLump(header, lumps, LUMP_DRAWINDICES, drawIndexes[0], drawIndexCount[0] * sizeof(drawIndexes[0][0]));
	AddLump(header, lumps, LUMP_CULLGROUPS, cullGroups[0], 32 * numCullGroups);
	AddLump(header, lumps, LUMP_CULLGROUPINDICES, cullGroupIndexes, 4 * numCullGroupIndexes);
	AddLump(header, lumps, LUMP_PORTALVERTS, dportalVerts, 12 * numPortalVerts);
	AddLump(header, lumps, LUMP_AABBTREES, diskAabbTrees[0], 12 * diskAabbTreeCount[0]);
	AddLump(header, lumps, LUMP_CELLS, dcells, numCells * sizeof(dcells[0]));
	AddLump(header, lumps, LUMP_PORTALS, dportals, 16 * numPortals);
	AddLump(header, lumps, LUMP_NODES, dnodes, numnodes * sizeof(dnodes[0]));
	AddLump(header, lumps, LUMP_LEAFS, dleafs, numleafs * sizeof(dleafs[0]));
	AddLump(header, lumps, LUMP_LEAFBRUSHES, dleafbrushes, numleafbrushes * sizeof(dleafbrushes[0]));
	AddLump(header, lumps, LUMP_LEAFSURFACES, dleafsurfaces, 4 * numleafsurfaces);
	AddLump(header, lumps, LUMP_COLLISIONVERTS, collisionVerts, 12 * collisionVertCount);
	AddLump(header, lumps, LUMP_COLLISIONTRIS, collisionTris, 6 * collisionTriCount);
	AddLump(header, lumps, LUMP_COLLISIONEDGEWALKABLE, collisionTriEdgeIsWalkable, BspAlignedPackedCount(collisionTriCount));
	AddLump(header, lumps, LUMP_COLLISIONBORDERS, collisionBorders, 28 * collisionBorderCount);
	AddLump(header, lumps, LUMP_COLLISIONPARTITIONS, collisionParts, sizeof(collisionParts[0]) * collisionPartCount);
	AddLump(header, lumps, LUMP_COLLISIONAABBS, collisionAabbs, 32 * collisionAabbCount);
	AddLump(header, lumps, LUMP_MODELS, diskBrushModels, diskBrushModelCount * sizeof(diskBrushModels[0]));
	AddLump(header, lumps, LUMP_VISIBILITY, visBytes, numVisBytes);
	AddLump(header, lumps, LUMP_ENTITIES, dentdata, entdatasize);
	AddLump(header, lumps, LUMP_PRIMARY_LIGHTS, primaryLights, primaryLightCount * sizeof(primaryLights[0]));
	AddLump(header, lumps, LUMP_LIGHTREGIONS, lightRegions, lightRegionCount);
	AddLump(header, lumps, LUMP_LIGHTREGION_HULLS, lightRegionHulls, lightRegionHullCount * sizeof(lightRegionHulls[0]));
	AddLump(header, lumps, LUMP_LIGHTREGION_AXES, lightRegionAxes, 20 * lightRegionAxisCount);
	AddLump(header, lumps, LUMP_UNLAYERED_TRIANGLES, diskTriSoups[1], sizeof(diskTriSoups[1][0]) * diskTriSoupCount[1]);
	AddLump(header, lumps, LUMP_UNLAYERED_DRAWVERTS, diskGfxVertices[1], 68 * diskVertCount[1]);
	AddLump(header, lumps, LUMP_UNLAYERED_DRAWINDICES, drawIndexes[1], 2 * drawIndexCount[1]);
	AddLump(header, lumps, LUMP_UNLAYERED_CULLGROUPS, cullGroups[1], 32 * numCullGroups);
	AddLump(header, lumps, LUMP_UNLAYERED_AABBTREES, diskAabbTrees[1], 12 * diskAabbTreeCount[1]);
	if (pathSize > 0)
		AddLump(header, lumps, LUMP_PATHCONNECTIONS, dpaths, pathSize);
	AddLump(header, lumps, LUMP_REFLECTION_PROBES, reflectionProbes, numReflectionProbes * sizeof(reflectionProbes[0]));

    SafeWrite(f, header, 12 + 8 * header->chunkCount);
    for (uint i = 0; i < header->chunkCount; ++i)
    {
        SafeWrite(f, lumps[i], header->chunks[i].length);
        uint padding = (-header->chunks[i].length) & 3;
        if (padding)
            SafeWrite(f, &pad, padding);
    }
    fclose(f);
}

/* Dead-code reconstruction (not original source): PrintLumpUsage. Formats one BSP lump usage row; its
   standalone reporting path and incoming statistics caller are unused. Its original name is not
   known. */
#line 850
void PrintLumpUsage(const char *name, int count, int bytes, int capacity, float percentPerByte)
{
    char countText[16];
    countText[0] = 0;
    if (count >= 0)
        itoa(count, countText, 10);
    float used;
    if (!capacity)
        used = 0.0f;
    else
        used = (float)bytes / (float)capacity * 100.0f;
    if (used > 75.0f)
        printf("^1", used);
    printf("%6.2f%% ", used);
    printf("%6s %-18s %8i B %6.0f KB %5.1f%%\n", countText, name, bytes,
           (float)bytes / 1024.0f, (float)bytes * percentPerByte);
}

void ParseEntities(void);
void PrintBSPFileSizes(int fileSize)
{
	if (!num_entities)
		ParseEntities();
	const float percentPerByte = 100.0f / fileSize;
	printf("\n");
	printf(" Limit%%  Count Lump                    Bytes Kilobytes   BSP%%\n");
	printf("------------------------------------------------------------\n");
	PrintLumpUsage("models", diskBrushModelCount, diskBrushModelCount * sizeof(diskBrushModels[0]), sizeof(diskBrushModels), percentPerByte);
	PrintLumpUsage("materials", numShaders, numShaders * sizeof(dshaders[0]), sizeof(dshaders), percentPerByte);
	PrintLumpUsage("brushes", numbrushes, numbrushes * sizeof(dbrushes[0]), sizeof(dbrushes), percentPerByte);
	PrintLumpUsage("brushsides", numbrushsides, numbrushsides * sizeof(dbrushsides[0]), sizeof(dbrushsides), percentPerByte);
	PrintLumpUsage("planes", numplanes, numplanes * sizeof(dplanes[0]), sizeof(dplanes), percentPerByte);
	PrintLumpUsage("entdata", num_entities, entdatasize, sizeof(dentdata), percentPerByte);
	printf("\n");
	PrintLumpUsage("nodes", numnodes, numnodes * sizeof(dnodes[0]), sizeof(dnodes), percentPerByte);
	PrintLumpUsage("leafs", numleafs, numleafs * sizeof(dleafs[0]), sizeof(dleafs), percentPerByte);
	PrintLumpUsage("leafbrushes", numleafbrushes, numleafbrushes * sizeof(dleafbrushes[0]), sizeof(dleafbrushes), percentPerByte);
	PrintLumpUsage("leafsurfaces", numleafsurfaces, 4 * numleafsurfaces, sizeof(dleafsurfaces), percentPerByte);
	PrintLumpUsage("collisionverts", collisionVertCount, 12 * collisionVertCount, sizeof(collisionVerts), percentPerByte);
	PrintLumpUsage("collisiontris", collisionTriCount, 6 * collisionTriCount, sizeof(collisionTris), percentPerByte);
	PrintLumpUsage("collisionedgewalk", 3 * collisionTriCount, BspAlignedPackedCount(collisionTriCount), sizeof(collisionTriEdgeIsWalkable), percentPerByte);
	PrintLumpUsage("collisionborders", collisionBorderCount, 28 * collisionBorderCount, sizeof(collisionBorders), percentPerByte);
	PrintLumpUsage("collisionparts", collisionPartCount, sizeof(collisionParts[0]) * collisionPartCount, sizeof(collisionParts), percentPerByte);
	PrintLumpUsage("collisionaabbs", collisionAabbCount, 32 * collisionAabbCount, sizeof(collisionAabbs), percentPerByte);
	PrintLumpUsage("layered verts", diskVertCount[0], diskVertCount[0] * sizeof(diskGfxVertices[0][0]), 524288 * sizeof(diskGfxVertices[0][0]), percentPerByte);
	PrintLumpUsage("layered data", diskVertCount[0], diskVertLayerDataUsed, sizeof(diskVertLayerData), percentPerByte);
	PrintLumpUsage("simple verts", diskVertCount[1], 68 * diskVertCount[1], sizeof(diskGfxVertices[1]), percentPerByte);
	PrintLumpUsage("layered indexes", drawIndexCount[0], drawIndexCount[0] * sizeof(drawIndexes[0][0]), 1048576 * sizeof(drawIndexes[0][0]), percentPerByte);
	PrintLumpUsage("simple indexes", drawIndexCount[1], 2 * drawIndexCount[1], sizeof(drawIndexes[1]), percentPerByte);
	PrintLumpUsage("layered tri soups", diskTriSoupCount[0], diskTriSoupCount[0] * sizeof(diskTriSoups[0][0]), sizeof(diskTriSoups[0]), percentPerByte);
	PrintLumpUsage("simple tri soups", diskTriSoupCount[1], sizeof(diskTriSoups[1][0]) * diskTriSoupCount[1], sizeof(diskTriSoups[1]), percentPerByte);
	PrintLumpUsage("lightmaps", numLightBytes / (512 * 1536 * 4), numLightBytes, sizeof(lightBytes), percentPerByte);
	PrintLumpUsage("light grid header", 1, sizeof(lightGridHeader) - sizeof(lightGridHeader.rowDataStart) + sizeof(lightGridHeader.rowDataStart[0]) * (lightGridHeader.maxs[lightGridHeader.rowAxis] - lightGridHeader.mins[lightGridHeader.rowAxis] + 1), 0, percentPerByte);
	PrintLumpUsage("light grid rows", BspIntervalItemCount(), lightGridRowDataUsed, sizeof(lightGridRowData), percentPerByte);
	PrintLumpUsage("light grid points", lightGridEntryCount, lightGridEntryCount * sizeof(lightGridEntries[0]), sizeof(lightGridEntries), percentPerByte);
	PrintLumpUsage("light grid colors", lightGridColorCount, lightGridColorCount * sizeof(lightGridColors[0]), sizeof(lightGridColors), percentPerByte);
	PrintLumpUsage("visibility", -1, numVisBytes, sizeof(visBytes), percentPerByte);
	PrintLumpUsage("portalverts", numPortalVerts, 12 * numPortalVerts, sizeof(dportalVerts), percentPerByte);
	PrintLumpUsage("layered aabbtrees", diskAabbTreeCount[0], 12 * diskAabbTreeCount[0], sizeof(diskAabbTrees[0]), percentPerByte);
	PrintLumpUsage("simple aabbtrees", diskAabbTreeCount[1], 12 * diskAabbTreeCount[1], sizeof(diskAabbTrees[1]), percentPerByte);
	PrintLumpUsage("cells", numCells, numCells * sizeof(dcells[0]), sizeof(dcells), percentPerByte);
	PrintLumpUsage("portals", numPortals, 16 * numPortals, sizeof(dportals), percentPerByte);
	PrintLumpUsage("cullgroups", numCullGroups, 32 * numCullGroups, sizeof(cullGroups[0]), percentPerByte);
	PrintLumpUsage("cullgroupindexes", numCullGroupIndexes, 4 * numCullGroupIndexes, sizeof(cullGroupIndexes), percentPerByte);
	PrintLumpUsage("reflection_probes", numReflectionProbes, numReflectionProbes * sizeof(reflectionProbes[0]), sizeof(reflectionProbes), percentPerByte);
	PrintLumpUsage("primary lights", primaryLightCount, primaryLightCount * sizeof(primaryLights[0]), sizeof(primaryLights), percentPerByte);
	PrintLumpUsage("light regions", lightRegionCount, lightRegionCount, sizeof(lightRegions), percentPerByte);
	PrintLumpUsage("light region hulls", lightRegionHullCount, lightRegionHullCount * sizeof(lightRegionHulls[0]), sizeof(lightRegionHulls), percentPerByte);
	PrintLumpUsage("light region axes", lightRegionAxisCount, 20 * lightRegionAxisCount, sizeof(lightRegionAxes), percentPerByte);
	printf("\n");
	PrintLumpUsage("paths", pathSize != 0, pathSize, sizeof(dpaths), percentPerByte);
}

void StripTrailing( char *e ) {
	char	*s;

	s = e + strlen(e)-1;
	while (s >= e && *s <= 32)
	{
		*s = 0;
		s--;
	}
}

/*
=================
ParseEpair
=================
*/
epair_t *ParseEpair( const char *key, const char **data_p ) {
	epair_t	*e;
	const char	*value;

	e = (epair_t *)malloc( sizeof(epair_t) );
	memset( e, 0, sizeof(epair_t) );

	if ( strlen(key) >= MAX_KEY-1 ) {
		Error ("ParseEpair: token too long");
	}
	if ( key[strlen(key) - 2] == '\\' ) {
		Error( "ParseEpair: key '%s' ends with a '\\'\n", key );
	}
	if ( strchr( key, '\n' ) || strchr( key, '\r' ) ) {
		Error( "ParseEpair: key '%s' contains a newline character\n", key );
	}
	if ( strchr( key, '"' ) ) {
		Error( "ParseEpair: key '%s' contains a \" character, will cause parsing errors\n", key );
	}
	e->key = strdup( key );

	value = Com_ParseOnLine( data_p );
	if ( strlen(value) >= MAX_VALUE-1 ) {
		Error ("ParseEpair: token too long");
	}
	if ( value[strlen(value) - 2] == '\\' ) {
		Error( "ParseEpair: value '%s' ends with a '\\'\n", value );
	}
	if ( strchr( value, '\n' ) || strchr( value, '\r' ) ) {
		Error( "ParseEpair: value '%s' contains a newline character (use of '\\' at end of value?)\n", value );
	}
	if ( strchr( value, '"' ) ) {
		Error( "ParseEpair: value '%s' contains a \" character, will cause parsing errors\n", value );
	}
	e->value = strdup( value );

	// strip trailing spaces that sometimes get accidentally
	// added in the editor
	StripTrailing( e->key );
	StripTrailing( e->value );

	return e;
}


/*
================
ParseEntity
================
*/
/* Dead-code reconstruction (not original source): FreeEPairs. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 934
void FreeEPairs( epair_t *epairs )
{
    epair_t *ep;
    epair_t *next;

    for ( ep = epairs; ep; ep = next )
    {
        next = ep->next;
        free( ep->key );
        free( ep->value );
        free( ep );
    }
}

int ParseEntity(const char **data_p, entity_t *entityList, int *entityCountPtr)
{
	const char *token = Com_Parse(data_p);
	if (!token[0])
		return 0;
	if (strcmp(token, "{"))
		Error("ParseEntity: { not found");
	int entityCount = *entityCountPtr;
	if (entityCount == 65536)
		Error("MAX_MAP_ENTITIES exceeded");
	entity_t *mapent = &entityList[entityCount];
	*entityCountPtr = entityCount + 1;
	for (;;)
	{
		token = Com_Parse(data_p);
		if (!token[0])
			Error("ParseEntity: EOF without closing brace");
		if (!strcmp(token, "}"))
			break;
		epair_t *ep = ParseEpair(token, data_p);
		ep->next = mapent->epairs;
		mapent->epairs = ep;
	}
	return 1;
}

/*
================
ParseEntities

Parses the dentdata string into entities
================
*/
static void ParseEntities(const char *data, entity_t *entityList, int *entityCountPtr)
{
	*entityCountPtr = 0;
	Com_BeginParseSession("LUMP_ENTITIES");
	while (ParseEntity(&data, entityList, entityCountPtr))
		;
	Com_EndParseSession();
}

extern "C" void ParseEntities()
{
    ParseEntities(dentdata, entities, &num_entities);
}


/*
================
UnparseEntities

Generates the dentdata string from all the entities
This allows the utilities to add or remove key/value pairs
to the data created by the map editor.
================
*/
#line 1356
void UnparseEntities( void ) {
	char	*buf, *end;
	epair_t	*ep;
	char	line[2048];
	int		i;
	char	key[1024], value[1024];

	buf = dentdata;
	end = buf;
	*end = 0;

	for (i=0 ; i<num_entities ; i++) {
		ep = entities[i].epairs;
		if ( !ep ) {
			continue;	// ent got removed
		}

		strcat (end,"{\n");
		end += 2;

		for ( ep = entities[i].epairs ; ep ; ep=ep->next ) {
			strcpy (key, ep->key);
			StripTrailing (key);
			strcpy (value, ep->value);
			StripTrailing (value);

			sprintf (line, "\"%s\" \"%s\"\n", key, value);
			strcat (end, line);
			end += strlen(line);
		}
		strcat (end,"}\n");
		end += 2;

#line 1171 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
		assert( end == buf + strlen( buf ) );
		if (end > buf + MAX_MAP_ENTSTRING) {
			Error ("Entity string buffer overflow.  This is caused by too many entities and/or too many key pairs.  Max may need to be increased.");
		}
	}
	entdatasize = end - buf + 1;
}

/*
=============
UnparseEntitiesWithOrigins
=============
*/


/* Dead-code reconstruction (not original source): FindEntityWithPair. Searches entity key/value pairs
   for the unused standalone entity-origin rebuilding helpers. Its original name is not known. */
#line 1186
entity_t *FindEntityWithPair( entity_t *ents, int numEnts, const char *key, const char *value )
{
    entity_t *ent;
    epair_t  *ep;
    int       entIter;

#line 1183 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
    iassert( ents );
    iassert( key );
    iassert( value );

    for ( entIter = 0; entIter < numEnts; entIter++ )
    {
        ent = &ents[entIter];
        for ( ep = ent->epairs; ep; ep = ep->next )
        {
            if ( !strcmp( ep->key, key ) && !strcmp( ep->value, value ) )
                return ent;
        }
    }

    return NULL;
}

void SetKeyValue(entity_t *entity, const char *key, const char *value);
const char *ValueForKey(const entity_t *ent, const char *key);

/* Dead-code reconstruction (not original source): FindOldMiscModelEntity. Finds an old misc_model entity for the unused standalone entity-origin rebuilding helpers.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
#line 775
static entity_t *FindOldMiscModelEntity( entity_t *oldEnts, int numOldEnts, entity_t *newEnt )
{
    const char *newOrigin;
    const char *newModel;
    entity_t   *oldEnt;
    int         entIter;

#line 1212 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
    iassert( oldEnts );
    iassert( newEnt );

    newOrigin = ValueForKey( newEnt, "origin" );
    newModel  = ValueForKey( newEnt, "model" );

    if ( !newOrigin[0] )
        return NULL;
    if ( !newModel[0] )
        return NULL;

    for ( entIter = 0; entIter < numOldEnts; entIter++ )
    {
        oldEnt = &oldEnts[entIter];

        const char *oldClassname = ValueForKey(oldEnt, "classname");
        if (strcmp(oldClassname, "misc_model"))
            continue;
        const char *oldOrigin = ValueForKey(oldEnt, "origin");
        if (strcmp(oldOrigin, newOrigin))
            continue;
        const char *oldModel = ValueForKey(oldEnt, "model");
        if (!strcmp(oldModel, newModel))
            return oldEnt;
    }

    return NULL;
}

/* Dead-code reconstruction (not original source): CopyMiscModelKeys. Copies model keys for the unused
   standalone entity-origin rebuilding helpers. Its original name is not known. */
#line 1239
static void CopyMiscModelKeys( entity_t *oldEnts, int numOldEnts, entity_t *newEnt )
{
    entity_t   *oldEnt;
    const char *gndLt;

#line 1255 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
    iassert( oldEnts );
    iassert( newEnt );

    oldEnt = FindOldMiscModelEntity( oldEnts, numOldEnts, newEnt );
    if ( !oldEnt )
        return;

    gndLt = ValueForKey( oldEnt, "gndLt" );
    if ( gndLt[0] )
        SetKeyValue( newEnt, "gndLt", gndLt );
}

/* Dead-code reconstruction (not original source): CopyBrushModelOrigin. Copies brush-model origins for
   the unused standalone entity rebuilding helpers. Its original name is not known. */
#line 1267
static void CopyBrushModelOrigin( entity_t *oldEnts, int numOldEnts, entity_t *newEnt )
{
    const char *oldEntityModel;
    const char *origin;
    entity_t   *oldEnt;

#line 1274 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
    iassert( oldEnts );
    iassert( newEnt );

    oldEntityModel = ValueForKey( newEnt, "model" );
#line 1278 "C:\\trees\\cod3\\cod3src\\common\\bspfile.cpp"
    iassert( oldEntityModel[0] == '*' );

    oldEnt = FindEntityWithPair( oldEnts, numOldEnts, "model", oldEntityModel );
    if ( !oldEnt )
        return;

    origin = ValueForKey( oldEnt, "origin" );
    if ( origin[0] )
        SetKeyValue( newEnt, "origin", origin );
}

/* Dead-code reconstruction (not original source): UnparseEntitiesWithOrigins. Rebuilds entity text
   with model origins; this standalone rebuilding path is unused by the lighting compiler. Its
   original name is not known. */
#line 1289
void UnparseEntitiesWithOrigins( void )
{
    entity_t  oldEnts[MAX_MAP_ENTITIES];
    int       numOldEnts;
    entity_t *ent;
    epair_t  *ep;
    int       entIter;

    ParseEntities( dentdata, oldEnts, &numOldEnts );

    for ( entIter = 0; entIter < num_entities; entIter++ )
    {
        ent = &entities[entIter];
        for ( ep = ent->epairs; ep; ep = ep->next )
        {
            if ( !strcmp( ep->key, "classname" ) && !strcmp( ep->value, "misc_model" ) )
                CopyMiscModelKeys( oldEnts, numOldEnts, ent );

            if ( !strcmp( ep->key, "model" ) && ep->value[0] == '*' )
                CopyBrushModelOrigin( oldEnts, numOldEnts, ent );
        }
    }

    UnparseEntities();
}

void PrintEntity( const entity_t *ent ) {
	epair_t	*ep;

	printf ("------- entity %p -------\n", ent);
	for (ep=ent->epairs ; ep ; ep=ep->next) {
		printf( "%s = %s\n", ep->key, ep->value );
	}

}

/* Dead-code reconstruction (not original source): RemoveKey. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1210
void RemoveKey( entity_t *ent, const char *key )
{
    epair_t **prev;
    epair_t  *ep;

    prev = &ent->epairs;
    while ( *prev )
    {
        ep = *prev;
        if ( !stricmp( ep->key, key ) )
        {
            *prev = ep->next;
            free( ep->key );
            free( ep->value );
            free( ep );
            return;
        }
        prev = &ep->next;
    }
}

extern "C" epair_t *EPairList_SetKeyValue(epair_t *list, const char *key, const char *value);
const char *ValueForKey(const epair_s *epairs, const char *key);
void GetVectorForKey(const epair_s *epairs, const char *key, vec3_t vec);
int IntForKey(const epair_s *epairs, const char *key);
void SetKeyValue(entity_t *entity, const char *key, const char *value)
{
    entity->epairs = EPairList_SetKeyValue(entity->epairs, key, value);
}

const char *ValueForKey(const entity_t *ent, const char *key)
{
    return ValueForKey(ent->epairs, key);
}

float FloatForKey(const entity_t *ent, const char *key)
{
    return (float)atof(ValueForKey(ent->epairs, key));
}

/* Dead-code reconstruction (not original source): IntForKey. Reads an integer key of an entity.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
#line 1320
int IntForKey(const entity_t *ent, const char *key)
{
    return atoi(ValueForKey(ent->epairs, key));
}

extern "C" epair_t *EPairList_SetKeyValue(epair_t *list, const char *key, const char *value)
{
	for (epair_t *pair = list; pair; pair = pair->next)
	{
		if (!stricmp(pair->key, key))
		{
			free(pair->value);
			pair->value = strdup(value);
			return list;
		}
	}
	epair_t *pair = (epair_t *)malloc(sizeof(epair_t));
	pair->next = list;
	pair->key = strdup(key);
	pair->value = strdup(value);
	return pair;
}

/* Dead-code reconstruction (not original source): RemoveKeyFromPairs. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1249
void RemoveKeyFromPairs( epair_t **epairs, const char *key )
{
    epair_t **prev;
    epair_t  *ep;

    prev = epairs;
    while ( *prev )
    {
        ep = *prev;
        if ( !stricmp( ep->key, key ) )
        {
            *prev = ep->next;
            free( ep->key );
            free( ep->value );
            free( ep );
            return;
        }
        prev = &ep->next;
    }
}

/* Dead-code reconstruction (not original source): KeyExistsInPairs. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1270
bool KeyExistsInPairs( const epair_t *epairs, const char *key )
{
    const epair_t *ep;

    for ( ep = epairs; ep; ep = ep->next )
    {
        if ( !stricmp( ep->key, key ) )
            return true;
    }

    return false;
}

const char *ValueForKey(const epair_t *pair, const char *key)
{
	for (; pair; pair = pair->next)
	{
		if (!stricmp(pair->key, key))
			return pair->value;
	}
	return "";
}

void GetVectorForKey(const epair_t *pairs, const char *key, float out[3])
{
	const char *value = ValueForKey(pairs, key);
	out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
	const int count = sscanf(value, "%f %f %f", &out[0], &out[1], &out[2]);
	if (count == 1 || count == 2)
		printf("WARNING: key '%s' with value '%s', when it should be a vector; treating as '%g %g %g'\n",
		       key, value, out[0], out[1], out[2]);
}

/* Dead-code reconstruction (not original source): IntForKey. This BSP/entity helper reads an integer
   key through the existing key/value and numeric conversion providers. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 1305
int IntForKey(const epair_t *pairs, const char *key)
{
	return atoi(ValueForKey(pairs, key));
}

void GetVectorForKey(const entity_t *ent, const char *key, float out[3])
{
    const char *value = ValueForKey(ent, key);
    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    const int count = sscanf(value, "%f %f %f", &out[0], &out[1], &out[2]);
    if (count == 1 || count == 2)
        printf("WARNING: entity %i: key '%s' with value '%s', when it should be a vector; treating as '%g %g %g'\n",
               (int)(ent - entities), key, value, out[0], out[1], out[2]);
}

/*
=============
SetFileExtensionRoot
=============
*/
#line 1506
void SetFileExtensionRoot( const char *root ) {
	assert( strlen( root ) + strlen( BSP_EXTENSION_SUFFIX ) < ARRAY_COUNT( bspFileExtension ) );
	assert( strlen( root ) + strlen( PORTAL_EXTENSION_SUFFIX ) < ARRAY_COUNT( prtFileExtension ) );
	assert( strlen( root ) + strlen( POLYFILE_EXTENSION_SUFFIX ) < ARRAY_COUNT( polyFileExtension ) );

	sprintf( bspFileExtension, ".%s" BSP_EXTENSION_SUFFIX, root );
	sprintf( prtFileExtension, ".%s" PORTAL_EXTENSION_SUFFIX, root );
	sprintf( polyFileExtension, ".%s" POLYFILE_EXTENSION_SUFFIX, root );
}

/*
=============
GetBspFileExtension
=============
*/
#line 1518
const char *GetBspFileExtension( void ) {
	assert( bspFileExtension[0] );
	return bspFileExtension;
}

/*
=============
GetPrtExtension
=============
*/
#line 1525
/* Dead-code reconstruction (not original source): GetPrtExtension. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1525
const char *GetPrtExtension( void ) {
	assert( prtFileExtension[0] );
	return prtFileExtension;
}

/*
=============
GetPolyFileExtension
=============
*/
#line 1532
const char *GetPolyFileExtension( void ) {
	assert( polyFileExtension[0] );
	return polyFileExtension;
}


/* Dead-code reconstruction (not original source): ConvertBSPFile. Loads a BSP file and writes it back.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
#line 769
void ConvertBSPFile(const char *source, const char *dest)
{
    LoadBspFile(source, 0);
    WriteBspFile(dest);
}
