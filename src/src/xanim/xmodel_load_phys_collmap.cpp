#line 1 "C:\\trees\\cod3\\cod3src\\src\\xanim\\xmodel_load_phys_collmap.cpp"
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "common/q_shared.h"
#include "common/con_channels.h"
#include "common/polylib.h"
#include "common/brush_edges.h"
#include "assertive.h"
#include "com_math.h"
#include "com_vector.h"
#include "q_parse.h"
#include "src/xanim/xmodel.h"

struct cbrushside_t
{
	cplane_s *plane;
	unsigned int materialNum;
	unsigned short firstAdjacentSideOffset;
	unsigned char edgeCount;
};

struct __declspec(align(16)) BrushWrapper
{
	float mins[3];
	int contents;
	float maxs[3];
	unsigned int numsides;
	cbrushside_t *sides;
	short axialMaterialNum[2][3];
	unsigned char *baseAdjacentSide;
	unsigned short firstAdjacentSideOffsets[2][3];
	unsigned char edgeCount[2][3];
	unsigned char edgePadding[2];
	int totalEdgeCount;
	cplane_s *planes;
};

#define PHYS_GEOM_NONE 0
#define PHYS_GEOM_BOX 1
#define PHYS_GEOM_BRUSHMODEL 2
#define PHYS_GEOM_BRUSH 3
#define PHYS_GEOM_CYLINDER 4
#define PHYS_GEOM_CAPSULE 5

struct PhysGeomInfo
{
	BrushWrapper *brush;
	int type;
	float orientation[3][3];
	float offset[3];
	float halfLengths[3];
};

struct PhysMass
{
	float centerOfMass[3];
	float momentsOfInertia[3];
	float productsOfInertia[3];
};

struct PhysGeomList
{
	unsigned int count;
	PhysGeomInfo *geoms;
	PhysMass mass;
};

#define XMODEL_PHYS_COLL_MAP_VERSION 4
#define MAX_BUILD_SIDES 32

extern "C" int FS_ReadFile( const char *qpath, void **buffer );
extern "C" void FS_FreeFile( void *buffer );
extern void vectoangles( const vec3_t value1, vec3_t angles );
extern float I_fmax( float x, float y );
extern float I_fmin( float x, float y );
extern void Phys_ComputeMassProperties(
	const float *mins,
	const float *maxs,
	bool (*isPointInVolume)(const float *, const float *, const void *),
	const void *userData,
	float *centerOfMass,
	float *momentsOfInertia,
	float *productsOfInertia );

bool PlaneEqual( const float *p1, const float *p2 )
{
	if ( !VecNCompareCustomEpsilon( p1, p2, 0.001f, 3 ) )
		return false;
	if ( I_fabs( p1[3] - p2[3] ) >= 0.001 )
		return false;
	return true;
}

bool RemoveDuplicateBrushPlanes( float (*planes)[4], unsigned int *sideCount, const char *mapname, int brushnum )
{
	unsigned int i;
	unsigned int j;
	unsigned int k;
	float normal[3];

	for ( i = 1; i < *sideCount; ++i )
	{
		if ( !(I_fabs( Vec3LengthSq( planes[i] ) - 1.0f ) < 0.002f) )
		{
			Com_PrintWarning( CON_CHANNEL_ANIM, "Collmap for %s, Brush %i: degenerate plane\n", mapname, brushnum );
			for ( k = i + 1; k < *sideCount; ++k )
				Vec4Copy( planes[k], planes[k - 1] );
			*sideCount--;
			--i;
			continue;
		}

		for ( j = 0; j < i; ++j )
		{
			if ( PlaneEqual( planes[i], planes[j] ) )
			{
				for ( k = i + 1; k < *sideCount; ++k )
					Vec4Copy( planes[k], planes[k - 1] );
				*sideCount--;
				--i;
				break;
			}
			normal[0] = -planes[j][0];
			normal[1] = -planes[j][1];
			normal[2] = -planes[j][2];
			if ( VecNCompareCustomEpsilon( planes[i], normal, 0.001f, 3 ) && planes[i][3] <= -planes[j][3] )
			{
				Com_PrintWarning( CON_CHANNEL_ANIM, "Map %s, Brush %i: mirrored plane\n", mapname, brushnum );
				return false;
			}
		}
	}
	return true;
}

static bool AddBrushBevels( float (*planes)[4], adjacencyWinding_t *windings, unsigned int *sideCount, unsigned int maxSideCount, const float *mins, const float *maxs, const char *mapname, int brushnum )
{
	unsigned int axis;
	int dir;
	unsigned int order;
	unsigned int i;
	float planeTemp[4];
	adjacencyWinding_t windingTemp;

	order = 0;
	for ( axis = 0; axis < 3; ++axis )
	{
		for ( dir = -1; dir <= 1; dir += 2 )
		{
			for ( i = 0; i < *sideCount && planes[i][axis] != (float)dir; ++i )
				;
			if ( i == *sideCount )
			{
				if ( *sideCount == maxSideCount )
				{
					Com_PrintError( CON_CHANNEL_ANIM, "ERROR: MAX_BUILD_SIDES for physics collmap %s, Brush %i\n", mapname, brushnum );
					return false;
				}
				memset( planes[*sideCount], 0, sizeof( planes[*sideCount] ) );
				planes[*sideCount][axis] = (float)dir;
				if ( dir == 1 )
					planes[*sideCount][3] = maxs[axis];
				else
					planes[*sideCount][3] = -mins[axis];
				windings[(*sideCount)++].numsides = 0;
			}
			if ( i != order )
			{
				Vec4Copy( planes[order], planeTemp );
				Vec4Copy( planes[i], planes[order] );
				Vec4Copy( planeTemp, planes[i] );
				memcpy( &windingTemp, &windings[order], sizeof( windingTemp ) );
				memcpy( &windings[order], &windings[i], sizeof( windingTemp ) );
				memcpy( &windings[i], &windingTemp, sizeof( windingTemp ) );
			}
			++order;
		}
	}
	return true;
}

static bool SnapAxialVector( float *normal )
{
	int i;

	for ( i = 0; i < 3; ++i )
	{
		if ( I_fabs( normal[i] - 1.0f ) < 0.0000001 )
		{
			Vec3Set( normal, 0.0f, 0.0f, 0.0f );
			normal[i] = 1.0f;
			return true;
		}
		if ( I_fabs( normal[i] - -1.0f ) < 0.0000001 )
		{
			Vec3Set( normal, 0.0f, 0.0f, 0.0f );
			normal[i] = -1.0f;
			return true;
		}
	}
	return false;
}

void SnapPlane( float *plane )
{
	SnapAxialVector( plane );
	if ( I_fabs( plane[3] - Q_rint( plane[3] ) ) < 0.001 )
		plane[3] = Q_rint( plane[3] );
}

static int AddSimplePoint( const float (*planes)[4], unsigned int planeCount, const unsigned int *planeIndex, const float *xyz, SimplePlaneIntersection *pts, int ptCount, int maxPtCount )
{
	unsigned int sideIndex;
	float dist;

	for ( sideIndex = 0; sideIndex < planeCount; ++sideIndex )
	{
		if ( sideIndex != planeIndex[0] && sideIndex != planeIndex[1] && sideIndex != planeIndex[2] )
		{
			dist = Vec3Dot( planes[sideIndex], xyz ) - planes[sideIndex][3];
			if ( dist > 0.01f )
				return ptCount;
		}
	}
	if ( ptCount >= maxPtCount )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "More than %i points from plane intersections on %i-sided brush.  Simplify the collision geometry.\n", ptCount, planeCount );
		return 0;
	}
	Vec3Copy( xyz, pts[ptCount].xyz );
	pts[ptCount].planeIndex[0] = planeIndex[0];
	pts[ptCount].planeIndex[1] = planeIndex[1];
	pts[ptCount].planeIndex[2] = planeIndex[2];
	return ptCount + 1;
}

static unsigned int GetPlaneIntersections( const float (*planes)[4], unsigned int planeCount, SimplePlaneIntersection *outPts, int maxOutPts )
{
	const float *plane[3];
	unsigned int planeIndex[3];
	float xyz[3];
	int ptCount = 0;
	for ( planeIndex[0] = 0; planeIndex[0] < planeCount - 2; ++planeIndex[0] )
	{
		plane[0] = planes[planeIndex[0]];
		for ( planeIndex[1] = planeIndex[0] + 1; planeIndex[1] < planeCount - 1; ++planeIndex[1] )
		{
			plane[1] = planes[planeIndex[1]];
			for ( planeIndex[2] = planeIndex[1] + 1; planeIndex[2] < planeCount; ++planeIndex[2] )
			{
				plane[2] = planes[planeIndex[2]];
				if ( IntersectPlanes( plane, xyz ) )
				{
					SnapPointToIntersectingPlanes( plane, xyz, 0.25f, 0.01f );
					ptCount = AddSimplePoint( planes, planeCount, planeIndex, xyz, outPts, ptCount, maxOutPts );
				}
			}
		}
	}
	return ptCount;
}

static void Map_SkipOptionalArg( const char **parse, const char *argName )
{
	const char *token;

	token = Com_Parse( parse );
	if ( strcmp( token, argName ) )
		Com_UngetToken();
	else
		Com_ParseOnLine( parse );
}

static bool Map_SkipNamedFlags( const char **parse, const char *key )
{
	const char *token;

	token = Com_Parse( parse );
	if ( strcmp( token, key ) )
	{
		Com_UngetToken();
		return true;
	}
	for ( ;; )
	{
		token = Com_ParseOnLine( parse );
		if ( !token[0] )
			break;
		if ( token[0] == ';' )
			return true;
	}
	Com_PrintError( CON_CHANNEL_ANIM, "missing token for '%s'", key );
	return false;
}

static bool XModel_ParsePhysicsBrushGeom( const char **parse, const char *filename, int geomIndex, PhysGeomInfo *geom, void *(*alloc)(int) )
{
	float pts[3][3];
	float planes[MAX_BUILD_SIDES][4];
	SimplePlaneIntersection intersectionPts[1024];
	adjacencyWinding_t windings[MAX_BUILD_SIDES];
	float mins[3];
	float maxs[3];
	unsigned int sideCount;
	unsigned int ptCount;
	unsigned int totalEdges;
	unsigned int edgeIndex;
	unsigned int sideIndex;
	unsigned int axis;
	unsigned int dir;
	unsigned int order;
	unsigned int ptIndex;
	const char *token;

#line 301
	assert( geom );

	sideCount = 0;
	Map_SkipOptionalArg( parse, "layer" );
	if ( !Map_SkipNamedFlags( parse, "contents" ) )
		return false;
	if ( !Map_SkipNamedFlags( parse, "toolFlags" ) )
		return false;

	for ( ;; )
	{
		token = Com_Parse( parse );
		if ( !token[0] )
			return false;
		if ( !strcmp( token, "}" ) )
			break;
		Com_UngetToken();
		if ( sideCount == MAX_BUILD_SIDES )
		{
			Com_PrintError( CON_CHANNEL_ANIM, "ERROR: MAX_BUILD_SIDES (%i) -- brush too many sides.  Simplify the collision geometry.", MAX_BUILD_SIDES );
			return false;
		}
		Com_Parse1DMatrix( parse, 3, pts[0] );
		Com_Parse1DMatrix( parse, 3, pts[1] );
		Com_Parse1DMatrix( parse, 3, pts[2] );
		PlaneFromPoints( planes[sideCount], pts[0], pts[1], pts[2] );
		SnapPlane( planes[sideCount] );
		++sideCount;
		Com_SkipRestOfLine( parse );
	}

	if ( !RemoveDuplicateBrushPlanes( planes, &sideCount, filename, geomIndex ) )
		return false;
	if ( !sideCount )
		return false;

	ptCount = GetPlaneIntersections( planes, sideCount, intersectionPts, 1024 );
	Vec3Copy( intersectionPts[0].xyz, mins );
	Vec3Copy( intersectionPts[0].xyz, maxs );
	for ( ptIndex = 1; ptIndex < ptCount; ++ptIndex )
	{
		for ( axis = 0; axis < 3; ++axis )
		{
			if ( intersectionPts[ptIndex].xyz[axis] < mins[axis] )
				mins[axis] = intersectionPts[ptIndex].xyz[axis];
			else if ( intersectionPts[ptIndex].xyz[axis] > maxs[axis] )
				maxs[axis] = intersectionPts[ptIndex].xyz[axis];
		}
	}

	if ( !AddBrushBevels( planes, windings, &sideCount, MAX_BUILD_SIDES, mins, maxs, filename, geomIndex ) )
		return false;

	ptCount = GetPlaneIntersections( planes, sideCount, intersectionPts, 1024 );
	totalEdges = 0;
	for ( sideIndex = 0; sideIndex < sideCount; ++sideIndex )
	{
		if ( BuildBrushdAdjacencyWindingForSide( planes[sideIndex], sideIndex, intersectionPts, ptCount, &windings[sideIndex], 12 ) )
		{
#line 370
			assert( windings[sideIndex].numsides > 0 );
			totalEdges += windings[sideIndex].numsides;
		}
		else
		{
			windings[sideIndex].numsides = 0;
		}
	}

	if ( !totalEdges )
		return false;

	geom->brush = (BrushWrapper *)alloc( sizeof( BrushWrapper ) );
	memset( geom->brush, 0, sizeof( BrushWrapper ) );
	Vec3Copy( mins, geom->brush->mins );
	Vec3Copy( maxs, geom->brush->maxs );
	geom->brush->totalEdgeCount = totalEdges;
	geom->brush->baseAdjacentSide = (unsigned char *)alloc( totalEdges );

	edgeIndex = 0;
	order = 0;
	for ( axis = 0; axis < 3; ++axis )
	{
		for ( dir = 0; dir < 2; ++dir, ++order )
		{
			geom->brush->edgeCount[dir][axis] = (unsigned char)windings[order].numsides;
#line 398
			assert( geom->brush->edgeCount[dir][axis] == windings[order].numsides );
			geom->brush->firstAdjacentSideOffsets[dir][axis] = (unsigned short)edgeIndex;
			for ( ptIndex = 0; ptIndex < (unsigned int)windings[order].numsides; ++ptIndex )
			{
				geom->brush->baseAdjacentSide[edgeIndex + ptIndex] = (unsigned char)windings[order].sides[ptIndex];
#line 404
				assert( geom->brush->baseAdjacentSide[edgeIndex + ptIndex] == windings[order].sides[ptIndex] );
			}
			edgeIndex += windings[order].numsides;
		}
	}

	geom->brush->numsides = sideCount - 6;
	if ( geom->brush->numsides )
	{
		geom->brush->sides = (cbrushside_t *)alloc( sizeof( cbrushside_t ) * geom->brush->numsides );
		geom->brush->planes = (cplane_s *)alloc( sizeof( cplane_s ) * geom->brush->numsides );
		for ( sideIndex = 0; sideIndex < geom->brush->numsides; ++sideIndex, ++order )
		{
			assert( order == sideIndex + 6 );
			geom->brush->sides[sideIndex].edgeCount = (unsigned char)windings[order].numsides;
			assert( geom->brush->sides[sideIndex].edgeCount == windings[order].numsides );
			geom->brush->sides[sideIndex].firstAdjacentSideOffset = (unsigned short)edgeIndex;
			for ( ptIndex = 0; ptIndex < (unsigned int)windings[order].numsides; ++ptIndex )
			{
				geom->brush->baseAdjacentSide[edgeIndex + ptIndex] = (unsigned char)windings[order].sides[ptIndex];
#line 425
				assert( geom->brush->baseAdjacentSide[edgeIndex + ptIndex] == windings[order].sides[ptIndex] );
			}
			edgeIndex += windings[order].numsides;
			Vec3Copy( planes[order], geom->brush->planes[sideIndex].normal );
			geom->brush->planes[sideIndex].dist = planes[order][3];
			geom->brush->sides[sideIndex].plane = &geom->brush->planes[sideIndex];
		}
	}
#line 435
	assert( edgeIndex == totalEdges );
	return true;
}

static bool XModel_ParsePhysicsBoxGeom( const char **parse, PhysGeomInfo *geom )
{
#line 445
	assert( geom );
	if ( Com_Parse( parse )[0] != '{' )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "Expecting '{' while parsing physics cylinder" );
		return false;
	}
	geom->type = PHYS_GEOM_BOX;
	geom->orientation[0][0] = Com_ParseFloat( parse );
	geom->orientation[0][1] = Com_ParseFloatOnLine( parse );
	geom->orientation[0][2] = Com_ParseFloatOnLine( parse );
	geom->orientation[1][0] = Com_ParseFloat( parse );
	geom->orientation[1][1] = Com_ParseFloatOnLine( parse );
	geom->orientation[1][2] = Com_ParseFloatOnLine( parse );
	geom->orientation[2][0] = Com_ParseFloat( parse );
	geom->orientation[2][1] = Com_ParseFloatOnLine( parse );
	geom->orientation[2][2] = Com_ParseFloatOnLine( parse );
	geom->offset[0] = Com_ParseFloatOnLine( parse );
	geom->offset[1] = Com_ParseFloatOnLine( parse );
	geom->offset[2] = Com_ParseFloatOnLine( parse );
	geom->halfLengths[0] = Com_ParseFloatOnLine( parse );
	geom->halfLengths[1] = Com_ParseFloatOnLine( parse );
	geom->halfLengths[2] = Com_ParseFloatOnLine( parse );
	if ( !Com_MatchToken( parse, "}", 0 ) )
		return false;
	return true;
}

static bool XModel_ParsePhysicsCylinderGeom( const char **parse, PhysGeomInfo *geom )
{
	float axis[3];
	float angles[3];

#line 484
	assert( geom );
	if ( Com_Parse( parse )[0] != '{' )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "Expecting '{' while parsing physics cylinder" );
		return false;
	}
	geom->type = PHYS_GEOM_CYLINDER;
	axis[0] = Com_ParseFloat( parse );
	axis[1] = Com_ParseFloatOnLine( parse );
	axis[2] = Com_ParseFloatOnLine( parse );
	geom->offset[0] = Com_ParseFloatOnLine( parse );
	geom->offset[1] = Com_ParseFloatOnLine( parse );
	geom->offset[2] = Com_ParseFloatOnLine( parse );
	geom->halfLengths[0] = Com_ParseFloatOnLine( parse ) * 0.5f;
	geom->halfLengths[1] = Com_ParseFloatOnLine( parse );
	if ( !Com_MatchToken( parse, "}", 0 ) )
		return false;
	vectoangles( axis, angles );
	AnglesToAxis( angles, geom->orientation );
	return true;
}

bool SkipEpair( const char *token, const char **parse )
{
	const char *value;

	if ( token[strlen( token ) - 2] == '\\' )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "SkipEpair: key '%s' ends with a '\\'\n", token );
		return false;
	}
	if ( strchr( token, '\n' ) || strchr( token, '\r' ) )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "SkipEpair: key '%s' contains a newline character\n", token );
		return false;
	}
	if ( strchr( token, '"' ) )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "SkipEpair: key '%s' contains a \" character, will cause parsing errors\n", token );
		return false;
	}

	value = Com_ParseOnLine( parse );
	if ( value[strlen( value ) - 2] == '\\' )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "SkipEpair: value '%s' ends with a '\\'\n", value );
		return false;
	}
	if ( strchr( value, '\n' ) || strchr( value, '\r' ) )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "SkipEpair: value '%s' contains a newline character (use of '\\' at end of value?)\n", value );
		return false;
	}
	if ( strchr( value, '"' ) )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "SkipEpair: value '%s' contains a \" character, will cause parsing errors\n", value );
		return false;
	}
	return true;
}

static bool BrushContainsBox( const float *center, const float *halfLengths, const BrushWrapper *brush )
{
	unsigned int axis;
	unsigned int sideIndex;
	cplane_s *plane;
	float radius;
	float dist;

	for ( axis = 0; axis < 3; ++axis )
	{
		if ( center[axis] + halfLengths[axis] <= brush->mins[axis] )
			return false;
		if ( center[axis] - halfLengths[axis] >= brush->maxs[axis] )
			return false;
	}

	for ( sideIndex = 0; sideIndex < brush->numsides; ++sideIndex )
	{
		plane = brush->sides[sideIndex].plane;
		radius = I_fabs( halfLengths[1] * plane->normal[1] ) + I_fabs( plane->normal[0] * halfLengths[0] ) + I_fabs( halfLengths[2] * plane->normal[2] );
		dist = Vec3Dot( plane->normal, center ) - plane->dist - radius;
		if ( dist >= 0.0f )
			return false;
	}
	return true;
}

static bool BoxContainsBox( const float *center, const float *halfLengths, const PhysGeomInfo *geom )
{
	unsigned int axis;
	float radius;
	float dist;

#line 594
	assert( geom->type == PHYS_GEOM_BOX );
	for ( axis = 0; axis < 3; ++axis )
	{
		const float *dir = geom->orientation[axis];
		radius = I_fabs( dir[0] * halfLengths[0] ) + I_fabs( dir[1] * halfLengths[1] ) + I_fabs( dir[2] * halfLengths[2] );
		float c = Vec3Dot( center, dir );
		float o = Vec3Dot( dir, geom->offset );
		dist = I_fabs( c - o ) - geom->halfLengths[axis] - radius;
		if ( dist >= 0.0f )
			return false;
	}
	return true;
}

static bool CylinderContainsBox( const float *center, const float *halfLengths, const PhysGeomInfo *geom )
{
	unsigned int axis;
	float cosAngle;
	float rem;
	float sinAngle;
	float projExtent;
	float dist;

#line 623
	assert( geom->type == PHYS_GEOM_CYLINDER );
	for ( axis = 0; axis < 3; ++axis )
	{
		cosAngle = I_fabs( geom->orientation[0][axis] );
		rem = 1.0f - cosAngle;
		if ( !(rem >= 0.0f) )
			cosAngle = 1.0f;
		dist = I_fabs( geom->offset[axis] - center[axis] ) - halfLengths[axis];
		sinAngle = sqrtf( 1.0f - cosAngle * cosAngle );
		projExtent = geom->halfLengths[0] * cosAngle + geom->halfLengths[1] * sinAngle;
		if ( (float)(dist - projExtent) >= 0.0f )
			return false;
	}
	return true;
}

static bool PhysGeomListContainsBox( const float *center, const float *halfLengths, const void *userData )
{
	const PhysGeomList *geomList = (const PhysGeomList *)userData;
	unsigned int geomIndex;
	const PhysGeomInfo *geom;

	for ( geomIndex = 0, geom = geomList->geoms; geomIndex < geomList->count; ++geomIndex, ++geom )
	{
		if ( geom->brush )
		{
			if ( BrushContainsBox( center, halfLengths, geom->brush ) )
				return true;
		}
		else
		{
			switch ( geom->type )
			{
			case PHYS_GEOM_BOX:
				if ( BoxContainsBox( center, halfLengths, geom ) )
					return true;
				break;
			case PHYS_GEOM_CYLINDER:
				if ( CylinderContainsBox( center, halfLengths, geom ) )
					return true;
				break;
			default:
#line 674
				assertFail( "unhandled geom type" );
				break;
			}
		}
	}
	return false;
}

static void XModel_CalcPhysicsGeomBounds( const PhysGeomInfo *geom, float *outMins, float *outMaxs )
{
	float extent[3];
	unsigned int axis;
	float radius;

	if ( geom->brush )
	{
		Vec3Copy( geom->brush->mins, outMins );
		Vec3Copy( geom->brush->maxs, outMaxs );
		return;
	}

	Vec3Set( extent, 0.0f, 0.0f, 0.0f );
	switch ( geom->type )
	{
	case PHYS_GEOM_BOX:
		Vec3Copy( geom->halfLengths, extent );
		break;
	case PHYS_GEOM_CYLINDER:
		extent[0] = geom->halfLengths[0];
		extent[1] = geom->halfLengths[1];
		extent[2] = geom->halfLengths[1];
		break;
	default:
#line 713
		assertFail( "unhandled geom type" );
		break;
	}

	for ( axis = 0; axis < 3; ++axis )
	{
		radius = I_fabs( geom->orientation[1][axis] * extent[1] ) + I_fabs( geom->orientation[0][axis] * extent[0] ) + I_fabs( geom->orientation[2][axis] * extent[2] );
		outMins[axis] = geom->offset[axis] - radius;
		outMaxs[axis] = radius + geom->offset[axis];
	}
}

static unsigned int Xmodel_CountPhysicsCollMapGeoms( const char **parse, const char *filename )
{
	const char *token;
	unsigned int geomCount;

	token = Com_Parse( parse );
	if ( strcmp( token, "iwmap" ) )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "ERROR: '%s' is missing 'iwmap' version specification\n", filename );
		return 0;
	}

	token = Com_Parse( parse );
	if ( atoi( token ) != XMODEL_PHYS_COLL_MAP_VERSION )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "ERROR: '%s' is version '%s'; should be version '%i'\n", filename, token, XMODEL_PHYS_COLL_MAP_VERSION );
		return 0;
	}

	for ( ;; )
	{
		token = Com_Parse( parse );
		if ( !token[0] )
			return 0;
		if ( !strcmp( token, "{" ) )
			break;
		Com_SkipRestOfLine( parse );
	}

	if ( strcmp( token, "{" ) )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "ERROR: ParsePhysicsCollMap: { not found, found %s on line %d", token, Com_GetCurrentParseLine() );
		return 0;
	}

	geomCount = 0;
	for ( ;; )
	{
		token = Com_Parse( parse );
		if ( !token[0] )
		{
			Com_PrintError( CON_CHANNEL_ANIM, "ERROR: ParsePhysicsCollMap: EOF without closing brace" );
			return 0;
		}
		if ( !strcmp( token, "}" ) )
			return geomCount;

		if ( !strcmp( token, "{" ) )
		{
			token = Com_Parse( parse );
			if ( !token[0] )
				return geomCount;
			if ( !strcmp( token, "curve" ) )
			{
				Com_PrintError( CON_CHANNEL_ANIM, "ERROR: cannot have curves in collision maps" );
				return 0;
			}
			if ( !strcmp( token, "mesh" ) )
			{
				Com_PrintError( CON_CHANNEL_ANIM, "ERROR: cannot have patch terrain in collision maps" );
				return 0;
			}
			if ( !strcmp( token, "physics_cylinder" ) )
			{
				if ( Com_SkipBracedSection( parse, 0, 1 ) || !Com_MatchToken( parse, "}", 1 ) )
					return 0;
				++geomCount;
			}
			else if ( !strcmp( token, "physics_box" ) )
			{
				if ( Com_SkipBracedSection( parse, 0, 1 ) || !Com_MatchToken( parse, "}", 1 ) )
					return 0;
				++geomCount;
			}
			else
			{
				Com_UngetToken();
				if ( Com_SkipBracedSection( parse, 1, 1 ) )
					return 0;
				++geomCount;
			}
		}
		else if ( !SkipEpair( token, parse ) )
		{
			return 0;
		}
	}
}

static PhysGeomList *XModel_ParsePhysicsCollMap( const char **parse, const char *filename, unsigned int geomCount, void *(*alloc)(int) )
{
	unsigned int geomIndex;
	const char *token;
	PhysGeomList *geomList;
	float mins[3];
	float maxs[3];
	float geomMins[3];
	float geomMaxs[3];

#line 840
	assert( geomCount > 0 );
	token = Com_Parse( parse );
	if ( strcmp( token, "iwmap" ) )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "ERROR: '%s' is missing 'iwmap' version specification\n", filename );
		return NULL;
	}
	token = Com_Parse( parse );
	if ( atoi( token ) != XMODEL_PHYS_COLL_MAP_VERSION )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "ERROR: '%s' is version '%s'; should be version '%i'\n", filename, token, XMODEL_PHYS_COLL_MAP_VERSION );
		return NULL;
	}
	for ( ;; )
	{
		token = Com_Parse( parse );
		if ( !token[0] )
			return NULL;
		if ( !strcmp( token, "{" ) )
			break;
		Com_SkipRestOfLine( parse );
	}
	if ( strcmp( token, "{" ) )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "ERROR: ParsePhysicsCollMap: { not found, found %s on line %d", token, Com_GetCurrentParseLine() );
		return NULL;
	}

	geomList = (PhysGeomList *)alloc( sizeof( PhysGeomList ) );
	memset( geomList, 0, sizeof( *geomList ) );
	geomList->count = geomCount;
	geomList->geoms = (PhysGeomInfo *)alloc( sizeof( PhysGeomInfo ) * geomCount );
	memset( geomList->geoms, 0, sizeof( PhysGeomInfo ) * geomCount );

	geomIndex = 0;
	while ( geomIndex < geomCount )
	{
		token = Com_Parse( parse );
		if ( !token[0] )
		{
			Com_PrintError( CON_CHANNEL_ANIM, "ERROR: ParsePhysicsCollMap: EOF without closing brace" );
			return NULL;
		}
		if ( !strcmp( token, "}" ) )
			break;
		if ( !strcmp( token, "{" ) )
		{
			token = Com_Parse( parse );
			if ( !token[0] )
				break;
			if ( !strcmp( token, "curve" ) )
			{
				Com_PrintError( CON_CHANNEL_ANIM, "ERROR: cannot have curves in collision maps" );
				return NULL;
			}
			if ( !strcmp( token, "mesh" ) )
			{
				Com_PrintError( CON_CHANNEL_ANIM, "ERROR: cannot have patch terrain in collision maps" );
				return NULL;
			}
			if ( !strcmp( token, "physics_cylinder" ) )
			{
				if ( !XModel_ParsePhysicsCylinderGeom( parse, &geomList->geoms[geomIndex] ) )
					return NULL;
				if ( !Com_MatchToken( parse, "}", 0 ) )
					return NULL;
				++geomIndex;
			}
			else if ( !strcmp( token, "physics_box" ) )
			{
				if ( !XModel_ParsePhysicsBoxGeom( parse, &geomList->geoms[geomIndex] ) )
					return NULL;
				if ( !Com_MatchToken( parse, "}", 0 ) )
					return NULL;
				++geomIndex;
			}
			else
			{
				Com_UngetToken();
				if ( !XModel_ParsePhysicsBrushGeom( parse, filename, geomIndex, &geomList->geoms[geomIndex], alloc ) )
					return NULL;
#line 930
				sanityCheck( geomList->geoms[geomIndex].brush );
				++geomIndex;
			}
		}
		else if ( !SkipEpair( token, parse ) )
		{
			return NULL;
		}
	}

#line 943
	vassert( geomIndex == geomCount, "%i, %i", geomIndex, geomCount );
	Vec3Set( mins, FLT_MAX, FLT_MAX, FLT_MAX );
	Vec3Set( maxs, -FLT_MAX, -FLT_MAX, -FLT_MAX );
	for ( geomIndex = 0; geomIndex < geomCount; ++geomIndex )
	{
		XModel_CalcPhysicsGeomBounds( &geomList->geoms[geomIndex], geomMins, geomMaxs );
		maxs[0] = I_fmax( maxs[0], geomMaxs[0] );
		maxs[1] = I_fmax( maxs[1], geomMaxs[1] );
		maxs[2] = I_fmax( maxs[2], geomMaxs[2] );
		mins[0] = I_fmin( mins[0], geomMins[0] );
		mins[1] = I_fmin( mins[1], geomMins[1] );
		mins[2] = I_fmin( mins[2], geomMins[2] );
	}
#line 957
	assert( mins[0] < maxs[0] );
	assert( mins[1] < maxs[1] );
	assert( mins[2] < maxs[2] );
	Phys_ComputeMassProperties( mins, maxs, PhysGeomListContainsBox, geomList,
		geomList->mass.centerOfMass, geomList->mass.momentsOfInertia, geomList->mass.productsOfInertia );
	return geomList;
}

PhysGeomList *XModel_LoadPhysicsCollMap( const char *name, void *(*alloc)(int) )
{
	char buffer[1024];
	char *file;
	const char *parse;
	int fileSize;
	unsigned int geomCount;
	PhysGeomList *geomList;

	if ( Com_sprintf( buffer, sizeof( buffer ), "phys_collmaps/%s.map", name ) < 0 )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "ERROR: filename '%s' too long\n", buffer );
		return NULL;
	}

	fileSize = FS_ReadFile( buffer, (void **)&file );
	if ( fileSize < 0 )
	{
#line 985
		assert( !file );
		return NULL;
	}
	if ( !fileSize )
	{
		Com_PrintError( CON_CHANNEL_ANIM, "ERROR: physics collmap '%s' has 0 length\n", name );
		FS_FreeFile( file );
		return NULL;
	}

	parse = file;
	geomCount = Xmodel_CountPhysicsCollMapGeoms( &parse, buffer );
	FS_FreeFile( file );
	if ( !geomCount )
		return NULL;

	fileSize = FS_ReadFile( buffer, (void **)&file );
#line 1004
	assert( fileSize > 0 );
	parse = file;
	geomList = XModel_ParsePhysicsCollMap( &parse, buffer, geomCount, alloc );
	FS_FreeFile( file );
	return geomList;
}

int marker_xmodel_load_phys_collmap;
