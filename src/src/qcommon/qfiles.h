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

#ifndef __QFILES_H__
#define __QFILES_H__

//
// qfiles.h: quake file formats
// This file must be identical in the quake and utils directories
//

enum TrisType
{
    TRIS_TYPE_LAYERED = 0,
    TRIS_TYPE_SIMPLE = 1,
    TRIS_TYPE_COUNT = 2
};

// surface geometry should not exceed these limits
#define	SHADER_MAX_VERTEXES	1000
#define	SHADER_MAX_INDEXES	(6*SHADER_MAX_VERTEXES)


// the maximum size of game relative pathnames
#define	MAX_QPATH		64

/*
========================================================================

QVM files

========================================================================
*/

#define	VM_MAGIC	0x12721444
typedef struct {
	int		vmMagic;

	int		instructionCount;

	int		codeOffset;
	int		codeLength;

	int		dataOffset;
	int		dataLength;
	int		litLength;			// ( dataLength - litLength ) should be byteswapped on load
	int		bssLength;			// zero filled memory appended to datalength
} vmHeader_t;


/*
========================================================================

PCX files are used for 8 bit images

========================================================================
*/

typedef struct {
    char	manufacturer;
    char	version;
    char	encoding;
    char	bits_per_pixel;
    unsigned short	xmin,ymin,xmax,ymax;
    unsigned short	hres,vres;
    unsigned char	palette[48];
    char	reserved;
    char	color_planes;
    unsigned short	bytes_per_line;
    unsigned short	palette_type;
    char	filler[58];
    unsigned char	data;			// unbounded
} pcx_t;


/*
========================================================================

TGA files are used for 24/32 bit images

========================================================================
*/

typedef struct _TargaHeader {
	unsigned char 	id_length, colormap_type, image_type;
	unsigned short	colormap_index, colormap_length;
	unsigned char	colormap_size;
	unsigned short	x_origin, y_origin, width, height;
	unsigned char	pixel_size, attributes;
} TargaHeader;

#line 106
/*
========================================================================

.MD3 triangle model file format

========================================================================
*/

#define MD3_IDENT			(('3'<<24)+('P'<<16)+('D'<<8)+'I')
#define MD3_VERSION			15

// limits
#define MD3_MAX_LODS		3
#define	MD3_MAX_TRIANGLES	8192	// per surface
#define MD3_MAX_VERTS		4096	// per surface
#define MD3_MAX_SHADERS		256		// per surface
#define MD3_MAX_FRAMES		1024	// per model
#define	MD3_MAX_SURFACES	32		// per model
#define MD3_MAX_TAGS		16		// per frame

// vertex scales
#define	MD3_XYZ_SCALE		(1.0/64)

typedef struct md3Frame_s {
	vec3_t		bounds[2];
	vec3_t		localOrigin;
	float		radius;
	char		name[16];
} md3Frame_t;

typedef struct md3Tag_s {
	char		name[MAX_QPATH];	// tag name
	vec3_t		origin;
	vec3_t		axis[3];
} md3Tag_t;

/*
** md3Surface_t
**
** CHUNK			SIZE
** header			sizeof( md3Surface_t )
** shaders			sizeof( md3Shader_t ) * numShaders
** triangles[0]		sizeof( md3Triangle_t ) * numTriangles
** st				sizeof( md3St_t ) * numVerts
** XyzNormals		sizeof( md3XyzNormal_t ) * numVerts * numFrames
*/
typedef struct {
	int		ident;				// 

	char	name[MAX_QPATH];	// polyset name

	int		flags;
	int		numFrames;			// all surfaces in a model should have the same

	int		numShaders;			// all surfaces in a model should have the same
	int		numVerts;

	int		numTriangles;
	int		ofsTriangles;

	int		ofsShaders;			// offset from start of md3Surface_t
	int		ofsSt;				// texture coords are common for all frames
	int		ofsXyzNormals;		// numVerts * numFrames

	int		ofsEnd;				// next surface follows
} md3Surface_t;

typedef struct {
	char			name[MAX_QPATH];
	int				shaderIndex;	// for in-game use
} md3Shader_t;

typedef struct {
	int			indexes[3];
} md3Triangle_t;

typedef struct {
	float		st[2];
} md3St_t;

typedef struct {
	short		xyz[3];
	short		normal;
} md3XyzNormal_t;

typedef struct {
	int			ident;
	int			version;

	char		name[MAX_QPATH];	// model name

	int			flags;

	int			numFrames;
	int			numTags;			
	int			numSurfaces;

	int			numSkins;

	int			ofsFrames;			// offset for first frame
	int			ofsTags;			// numFrames * numTags
	int			ofsSurfaces;		// first surface, others follow

	int			ofsEnd;				// end of file
} md3Header_t;

/*
==============================================================================

MD4 file format

==============================================================================
*/

#define MD4_IDENT			(('4'<<24)+('P'<<16)+('D'<<8)+'I')
#define MD4_VERSION			1
#define	MD4_MAX_BONES		128

typedef struct {
	int			boneIndex;		// these are indexes into the boneReferences,
	float		   boneWeight;		// not the global per-frame bone list
	vec3_t		offset;
} md4Weight_t;

typedef struct {
	vec3_t		normal;
	vec2_t		texCoords;
	int			numWeights;
	md4Weight_t	weights[1];		// variable sized
} md4Vertex_t;

typedef struct {
	int			indexes[3];
} md4Triangle_t;

typedef struct {
	int			ident;

	char		name[MAX_QPATH];	// polyset name
	char		shader[MAX_QPATH];
	int			shaderIndex;		// for in-game use

	int			ofsHeader;			// this will be a negative number

	int			numVerts;
	int			ofsVerts;

	int			numTriangles;
	int			ofsTriangles;

	// Bone references are a set of ints representing all the bones
	// present in any vertex weights for this surface.  This is
	// needed because a model may have surfaces that need to be
	// drawn at different sort times, and we don't want to have
	// to re-interpolate all the bones for each surface.
	int			numBoneReferences;
	int			ofsBoneReferences;

	int			ofsEnd;				// next surface follows
} md4Surface_t;

typedef struct {
	float		matrix[3][4];
} md4Bone_t;

typedef struct {
	vec3_t		bounds[2];			// bounds of all surfaces of all LOD's for this frame
	vec3_t		localOrigin;		// midpoint of bounds, used for sphere cull
	float		radius;				// dist from localOrigin to corner
	md4Bone_t	bones[1];			// [numBones]
} md4Frame_t;

typedef struct {
	int			numSurfaces;
	int			ofsSurfaces;		// first surface, others follow
	int			ofsEnd;				// next lod follows
} md4LOD_t;

typedef struct {
	int			ident;
	int			version;

	char		name[MAX_QPATH];	// model name

	// frames and bones are shared by all levels of detail
	int			numFrames;
	int			numBones;
	int			ofsBoneNames;		// char	name[ MAX_QPATH ]
	int			ofsFrames;			// md4Frame_t[numFrames]

	// each level of detail has completely separate sets of surfaces
	int			numLODs;
	int			ofsLODs;

	int			ofsEnd;				// end of file
} md4Header_t;


/*
==============================================================================

  .BSP file format

==============================================================================
*/


#define BSP_IDENT	(('P'<<24)+('S'<<16)+('B'<<8)+'I')
		// little-endian "IBSP"

#define BSP_VERSION			22


// limits of the bsp lumps (macro names from the tool's error strings where it prints them)
#define	MAX_MAP_MODELS		0xfff
#define	MAX_MAP_BRUSHES		0x8000
#define	MAX_MAP_ENTITIES	0x10000
#define	MAX_MAP_ENTSTRING	0x1000000
#define	MAX_MAP_MATERIALS	1224

#define	MAX_MAP_AREAS		0x100	// MAX_MAP_AREA_BYTES in q_shared must match!
#define	MAX_MAP_FOGS		0x100
#define	MAX_MAP_PLANES		0x10000
#define	MAX_MAP_NODES		0x8000
#define	MAX_MAP_BRUSHSIDES	0xa0000
#define	MAX_MAP_LEAFS		0x8000
#define	MAX_MAP_LEAFFACES	0x20000
#define	MAX_MAP_LEAFBRUSHES 0x40000
#define	MAX_MAP_PORTALS		0x20000
#define	MAX_MAP_LIGHTBYTES	0x5D00000
#define	MAX_MAP_LIGHTGRID_ENTRIES	0x100000
#define	MAX_MAP_LIGHTGRID_COLORS	0xffff
#define	MAX_MAP_VISIBILITY	0x200000
#define	MAX_MAP_PATHBYTES	0x200000

#define	MAX_MAP_DRAW_SURFS	0x40000
#define	MAX_MAP_DRAW_VERTS	0x90000
#define	MAX_MAP_DRAW_INDICES	1179648
#define	MAX_MAP_TRIANGLE_SURFS	(32 * 1024)	// spelling: tris.cpp assert text "(numTriangleSurfaces <= (32 * 1024))"

#define MAX_MAP_CULLGROUPS           0x800
#define MAX_MAP_CULLGROUP_INDEXES    0x1000
#define MAX_MAP_SHADOW_VERTS         0x80000
#define MAX_MAP_SHADOW_INDICES       0x300000
#define MAX_MAP_SHADOW_CLUSTERS      0x100
#define MAX_MAP_SHADOW_AABBS         0x20000
#define MAX_MAP_SHADOW_SOURCES       0x100
#define MAX_MAP_PORTAL_VERTS         0x4000
#define MAX_MAP_OCCLUDERS            0x1000
#define MAX_MAP_OCCLUDER_PLANES      0x8000
#define MAX_MAP_OCCLUDER_EDGES       0x10000
#define MAX_MAP_OCCLUDER_INDEXES     0xc000
#define MAX_MAP_AABB_TREES           32768
#define MAX_MAP_CELLS                0x400
#define MAX_MAP_BSP_PORTALS          0x800
#define MAX_MAP_COLLISIONVERTS       65536
#define MAX_MAP_COLLISIONEDGES       0x80000
#define MAX_MAP_COLLISIONTRIS        131072
#define MAX_MAP_COLLISIONBORDERS     32768
#define MAX_MAP_COLLISIONPARTITIONS  0x20000
#define MAX_MAP_COLLISIONAABBS       0x40000
#define MAX_MAP_LIGHTMAPS           31
#define MAX_MAP_REFLECTION_PROBES   255

// Parallel native-cell and cull-group lists.
#define MAX_MAP_CELL_LISTS           ( MAX_MAP_CELLS + MAX_MAP_CULLGROUPS )


// key / value pair sizes in the entities lump
#define	MAX_KEY				32
#define	MAX_VALUE			1024

// the editor uses these predefined yaw angles to orient entities up or down
#define	ANGLE_UP			-1
#define	ANGLE_DOWN			-2

#define MAX_WORLD_COORD		( 128*1024 )
#define MIN_WORLD_COORD		( -128*1024 )
#define WORLD_SIZE			( MAX_WORLD_COORD - MIN_WORLD_COORD )

//=============================================================================


enum LumpType
{
    LUMP_MATERIALS = 0, LUMP_LIGHTBYTES, LUMP_LIGHTGRIDENTRIES, LUMP_LIGHTGRIDCOLORS,
    LUMP_PLANES, LUMP_BRUSHSIDES, LUMP_BRUSHSIDEEDGECOUNTS, LUMP_BRUSHEDGES,
    LUMP_BRUSHES, LUMP_TRIANGLES, LUMP_DRAWVERTS, LUMP_DRAWINDICES,
    LUMP_CULLGROUPS, LUMP_CULLGROUPINDICES, LUMP_OBSOLETE_1, LUMP_OBSOLETE_2,
    LUMP_OBSOLETE_3, LUMP_OBSOLETE_4, LUMP_OBSOLETE_5, LUMP_PORTALVERTS,
    LUMP_OBSOLETE_6, LUMP_UINDS, LUMP_BRUSHVERTSCOUNTS, LUMP_BRUSHVERTS,
    LUMP_AABBTREES, LUMP_CELLS, LUMP_PORTALS, LUMP_NODES, LUMP_LEAFS,
    LUMP_LEAFBRUSHES, LUMP_LEAFSURFACES, LUMP_COLLISIONVERTS, LUMP_COLLISIONTRIS,
    LUMP_COLLISIONEDGEWALKABLE, LUMP_COLLISIONBORDERS, LUMP_COLLISIONPARTITIONS,
    LUMP_COLLISIONAABBS, LUMP_MODELS, LUMP_VISIBILITY, LUMP_ENTITIES,
    LUMP_PATHCONNECTIONS, LUMP_REFLECTION_PROBES, LUMP_VERTEX_LAYER_DATA,
    LUMP_PRIMARY_LIGHTS, LUMP_LIGHTGRIDHEADER, LUMP_LIGHTGRIDROWS, LUMP_OBSOLETE_10,
    LUMP_UNLAYERED_TRIANGLES, LUMP_UNLAYERED_DRAWVERTS, LUMP_UNLAYERED_DRAWINDICES,
    LUMP_UNLAYERED_CULLGROUPS, LUMP_UNLAYERED_AABBTREES,
    LUMP_LIGHTREGIONS, LUMP_LIGHTREGION_HULLS, LUMP_LIGHTREGION_AXES
};

#define BSP_CHUNK_LIMIT 100
struct BspLump
{
    LumpType type;
    unsigned int length;
};
struct BspHeader
{
    unsigned int ident, version, chunkCount;
    BspLump chunks[BSP_CHUNK_LIMIT];
};
struct BspLegacyLump
{
    unsigned int length, offset;
};
struct BspLegacyHeader
{
    unsigned int ident, version;
    BspLegacyLump lumps[47];
};

struct DiskModel
{
    float mins[3], maxs[3];
    unsigned short firstTriSoup[2], triSoupCount[2];
    unsigned int firstSurface, numSurfaces, firstBrush, numBrushes;
};

typedef struct {
    char material[MAX_QPATH];
    int surfaceFlags, contentFlags;
} dmaterial_t;

// planes x^1 is allways the opposite of plane x

typedef struct {
	float		normal[3];
	float		dist;
} dplane_t;

typedef struct {
	int			planeNum;
	int			children[2];	// negative numbers are -(leafs+1), not nodes
	int			mins[3];		// for frustom culling
	int			maxs[3];
} dnode_t;

struct DiskLeaf
{
    unsigned int cluster, firstCollAabbIndex, collAabbCount;
    unsigned int firstLeafBrush, leafBrushCount, cellIndex;
};

typedef union {
	int			planeNum;
	float		planeDist;
} dbrushsidePlane_t;

typedef struct {
	dbrushsidePlane_t u;		// axial sides store distance; others store plane index (member name: assert text 'cp->u.planeNum')
	int			shaderNum;
} dbrushside_t;

typedef struct {
	short		numSides;
	short		shaderNum;		// the shader that determines the contents flags
} dbrush_t;

struct DiskTriangleSoup
{
    unsigned short materialIndex;
    unsigned char lightmapIndex, reflectionProbeIndex, primaryLightIndex, flags;
    unsigned char unused[2];
    unsigned int firstVertexLayerData;
    int firstVertex;
    unsigned short vertexCount, indexCount;
    int firstIndex;
};

typedef struct {
	vec3_t			xyz;
	vec3_t			normal;
	unsigned char	color[4];
	float			st[2];
	float			lightmap[2];
	vec3_t			binormal;		// binormal at 0x2C, tangent at 0x38: tris.cpp reorder assert texts
	vec3_t			tangent;
} dvertex_t;

typedef struct {
	vec3_t			xyz;
	vec3_t			normal;
	unsigned char	color[4];
	float			st[2];
	float			lightmap[2];
	vec3_t			tangent;		// the reorder copy moves bspVertices[].binormal (0x2C) to 0x38
	vec3_t			binormal;
} DiskGfxVertex;

typedef struct {
	float		mins[3];
	float		maxs[3];
	int			firstSurface;
	int			surfaceCount;
} DiskGfxCullGroup;

typedef struct {
	int			firstVert;
	int			vertCount;
} dshadowCluster_t;

typedef struct {
	int				firstChildIndex;
	unsigned short	childCount;
	unsigned char	isLeaf;
	unsigned char	materialIndex;
	union {
		int			triSoupIndex;
		struct {
			int		shadowIndex;
			int		shadowIndexCount;
		} shared;
	} u;
	float			mins[3];
	float			maxs[3];
} dshadowAabbTree_t;

typedef struct {
	int			firstAabbIndex;
	int			aabbCount;
} dshadowSource_t;

typedef float dportalVert_t[3];

typedef struct {
	int				firstPlane;
	unsigned short	planeCount;
	unsigned short	edgeCount;
	int				firstEdge;
	int				firstPortalVertex;
	unsigned short	portalVertexCount;
} DiskGfxOccluder;

typedef struct {
	unsigned char	planeIndex[2];
	unsigned char	vertex[2];
} cod_bsp_occluder_edge_t;

typedef struct {
	int			firstSurface;
	int			surfaceCount;
	int			childCount;
} DiskGfxAabbTree;

struct DiskGfxCell
{
    float mins[3], maxs[3];
    unsigned short firstPortal, reflectionProbe;
    unsigned int portalCount, firstAabbTree, aabbTreeCount, firstCullGroup;
    unsigned char useCellLightBits, lightBits[64], padding[3];
};

typedef struct {
	int			planeIndex;
	int			cellIndex;
	int			firstPortalVertex;
	int			portalVertexCount;
} DiskGfxPortal;

typedef struct {
	int			checkStamp;
	float		xyz[3];
} dcollisionVert_t;

typedef struct {
	int			checkStamp;
	float		origin[3];
	float		axis[3][3];
	float		length;
} dcollisionEdge_t;

typedef struct {
	float		plane[4];
	float		svec[4];
	float		tvec[4];
	int			verts[3];
	int			edges[3];
} dcollisionTri_t;

// CoD4 CollisionBorder field names
typedef struct {
	float		distEq[3];
	float		zBase;
	float		zSlope;
	float		start;
	float		length;
} dcollisionBorder_t;

typedef struct {
	unsigned short	checkStamp;
	unsigned char	triCount;
	unsigned char	borderCount;
	int				firstTri;
	int				firstBorder;
} dcollisionPartition_t;

// collision AABB tree node (CoD4 CollisionAabbTree field names)
typedef union {
	int			firstChildIndex;
	int			partitionIndex;
} CollisionAabbTreeIndex;

typedef struct {
	float		origin[3];
	float		halfSize[3];
	unsigned short	materialIndex;
	unsigned short	childCount;
	CollisionAabbTreeIndex	u;
} CollisionAabbTree;

typedef struct {
	vec3_t		xyz;
	float		st[2];
	float		lightmap[2];
	vec3_t		normal;
	byte		color[4];
} drawVert_t;


#endif
