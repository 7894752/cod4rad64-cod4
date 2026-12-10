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

#ifdef _TTIMOBUILD
#include "qfiles.h"
#include "surfaceflags.h"
#else
#include "../src/qcommon/qfiles.h"
#include "../src/universal/surfaceflags.h"
#endif

#include "lightgrid_types.h"

struct DiskReflectionProbe
{
    float origin[3];
    char name[64];
    unsigned char pixels[131064];
};


#ifdef __cplusplus
extern "C" {
#endif

extern int diskBrushModelCount;
extern DiskModel diskBrushModels[MAX_MAP_MODELS];
extern int numShaders;
extern dmaterial_t dshaders[MAX_MAP_MATERIALS];
extern int entdatasize;
extern char dentdata[MAX_MAP_ENTSTRING];
extern int numleafs;
extern DiskLeaf dleafs[MAX_MAP_LEAFS];
extern int numplanes;
extern dplane_t dplanes[MAX_MAP_PLANES];
extern int numnodes;
extern dnode_t dnodes[MAX_MAP_NODES];
extern int numleafsurfaces;
extern int dleafsurfaces[MAX_MAP_LEAFFACES];
extern int numleafbrushes;
extern int dleafbrushes[MAX_MAP_LEAFBRUSHES];
extern int numbrushes;
extern dbrush_t dbrushes[MAX_MAP_BRUSHES];
extern int numbrushsides;
extern dbrushside_t dbrushsides[MAX_MAP_BRUSHSIDES];
extern unsigned char dbrushsideEdgeCounts[MAX_MAP_BRUSHSIDES];
extern unsigned char dbrushedges[2097152];
extern int numbrushedges;
extern int collisionVertCount;
extern vec3_t collisionVerts[MAX_MAP_COLLISIONVERTS];
extern int collisionTriCount;
extern unsigned short collisionTris[MAX_MAP_COLLISIONTRIS][3];
extern unsigned char collisionTriEdgeIsWalkable[49152];
extern int collisionBorderCount;
extern dcollisionBorder_t collisionBorders[MAX_MAP_COLLISIONBORDERS];
extern int collisionPartCount;
extern dcollisionPartition_t collisionParts[MAX_MAP_COLLISIONPARTITIONS];
extern int collisionAabbCount;
extern CollisionAabbTree collisionAabbs[MAX_MAP_COLLISIONAABBS];
extern int numLightBytes;
extern unsigned char lightBytes[MAX_MAP_LIGHTBYTES];
extern int numVisBytes;
extern unsigned char visBytes[MAX_MAP_VISIBILITY];
extern unsigned int diskVertCount[2];
extern DiskGfxVertex diskGfxVertices[2][MAX_MAP_DRAW_VERTS];
extern unsigned char diskVertLayerData[2097152];
extern int diskVertLayerDataUsed;
extern int drawIndexCount[2];
extern unsigned short drawIndexes[2][MAX_MAP_DRAW_INDICES];
extern int diskTriSoupCount[2];
extern DiskTriangleSoup diskTriSoups[2][MAX_MAP_TRIANGLE_SURFS];
extern int numCullGroups;
extern DiskGfxCullGroup cullGroups[2][MAX_MAP_CULLGROUPS];
extern int numCullGroupIndexes;
extern int cullGroupIndexes[MAX_MAP_CULLGROUP_INDEXES];
extern int numPortalVerts;
extern vec3_t dportalVerts[MAX_MAP_PORTAL_VERTS];
extern int diskAabbTreeCount[2];
extern DiskGfxAabbTree diskAabbTrees[2][MAX_MAP_AABB_TREES];
extern int numCells;
extern DiskGfxCell dcells[MAX_MAP_CELLS];
extern int numPortals;
extern DiskGfxPortal dportals[MAX_MAP_BSP_PORTALS];
extern unsigned int numReflectionProbes;
extern DiskReflectionProbe reflectionProbes[MAX_MAP_REFLECTION_PROBES];
extern DiskPrimaryLight primaryLights[255];
extern int primaryLightCount;
extern LightGridHeader lightGridHeader;
extern unsigned char lightGridRowData[262144];
extern unsigned int lightGridRowDataUsed;
extern GfxLightGridEntry lightGridEntries[MAX_MAP_LIGHTGRID_ENTRIES];
extern unsigned int lightGridEntryCount;
extern GfxLightGridColors lightGridColors[MAX_MAP_LIGHTGRID_COLORS];
extern unsigned int lightGridColorCount;
extern unsigned char lightRegions[255];
extern int lightRegionCount;
extern DiskLightRegionHull lightRegionHulls[2040];
extern int lightRegionHullCount;
extern DiskLightRegionAxis lightRegionAxes[16320];
extern int lightRegionAxisCount;
extern unsigned char dpaths[MAX_MAP_PATHBYTES];
extern int pathSize;

void LoadBspFile(const char *filename, int allowConversion);
void WriteBspFile(const char *filename);
void PrintBSPFileSizes(int fileSize);

//===============

typedef struct epair_s {
	struct epair_s	*next;
	char	*key;
	char	*value;
} epair_t;

typedef struct {
    vec3_t origin;
    struct bspbrush_s *brushes;
    struct bspbrush_s *physicsBrushes;
    struct parseMesh_s *patches;
    struct terrainSurface_s *terrainSurfaces;
    int firstDrawSurf;
    int firstTriSurf[TRIS_TYPE_COUNT];
    epair_t *epairs;
    int mapIndex;
    int entityNum;
} entity_t;

extern	int			num_entities;
extern	entity_t	entities[MAX_MAP_ENTITIES];

void FreeEPairs(epair_t *epairs);
void RemoveKey(entity_t *ent, const char *key);
epair_t *EPairList_SetKeyValue(epair_t *list, const char *key, const char *value);
void ConvertBSPFile(const char *source, const char *dest);
int IntForKey(const entity_t *ent, const char *key);
void	ParseEntities( void );
void	UnparseEntities( void );
void UnparseEntitiesWithOrigins( void );

void 	SetKeyValue( entity_t *ent, const char *key, const char *value );
const char 	*ValueForKey( const entity_t *ent, const char *key );
// will return "" if not present

vec_t	FloatForKey( const entity_t *ent, const char *key );
void 	GetVectorForKey( const entity_t *ent, const char *key, vec3_t vec );

// Cursor-based CoD parser, distinct from the legacy global-token parser.
epair_t *ParseEpair( const char *key, const char **data_p );

void	PrintEntity( const entity_t *ent );

void SetFileExtensionRoot( const char *root );
const char *GetBspFileExtension( void );
const char *GetPrtExtension( void );
const char *GetPolyFileExtension( void );

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
const char *ValueForKey(const epair_t *pair, const char *key);
void GetVectorForKey(const epair_t *pair, const char *key, float out[3]);
int IntForKey(const epair_t *pair, const char *key);
#endif
