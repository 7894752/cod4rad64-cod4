#line 1 "C:\\trees\\cod3\\cod3src\\common\\polylib.cpp"
#include "cmdlib.h"
#include <float.h>
#include "mathlib.h"
#include "polylib.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_convexhull.h"
#include "../src/universal/assertive.h"
#include "../src/qcommon/qfiles.h"

extern "C" {
#include "threads.h"
}

// counters are only bumped when running single threaded,
// because they are an awefull coherence problem
static int	c_active_windings;

#define	BOGUS_RANGE	WORLD_SIZE

/*
=============
AllocWinding
=============
*/
/* Dead-code reconstruction (not original source): AllocWinding. The unused standalone allocator
   retains the tool winding allocation contract also used by inlined callers. Its original name is
   not known. */
#line 43
winding_t *AllocWinding(int points)
{
	winding_t *w;
	size_t s;

	++c_active_windings;
	s = sizeof(vec_t) * 3 * points + sizeof(int);
	w = (winding_t *)malloc(s);
	if (!w)
		Error("out of memory: winding_t\n");
	w->ptCount = 0;
	return w;
}
#line 61


void FreeWinding(winding_t *w)
{
	--c_active_windings;
	free(w);
}

typedef struct windingList_s
{
	winding_t *w;
	struct windingList_s *next;
} windingList_t;

windingList_t *AllocWindingListNode()
{
	windingList_t *node;

	node = (windingList_t *)malloc( sizeof( *node ) );
	if ( !node )
		Error( "Out of memory" );
	node->w = NULL;
	node->next = NULL;
	return node;
}

/* Dead-code reconstruction (not original source): FreeWindingListNode. Frees a winding list node for
   the unused standalone winding-list helper. Its original name is not known. */
void FreeWindingListNode( windingList_t *node )
{
	free( node );
}
#line 97


/*
============
RemoveColinearPoints
============
*/
/* Dead-code reconstruction (not original source): RemoveColinearPoints. Strips colinear vertices from
   a convex winding for the unused standalone winding utility. Its original name is not known. */
void	RemoveColinearPoints (winding_t *w)
{
	unsigned int	i, j, k;
	vec3_t	v[2];
	unsigned int	nump;
	vec3_t	p[MAX_POINTS_ON_WINDING];

	nump = 0;
	for (i=0 ; i<w->ptCount ; i++)
	{
		j = (i+1)%w->ptCount;
		k = (i+w->ptCount-1)%w->ptCount;
		Vec3Sub (w->p[j], w->p[i], v[0]);
		Vec3Sub (w->p[i], w->p[k], v[1]);
		Vec3Normalize(v[0]);
		Vec3Normalize(v[1]);
		if (Vec3Dot(v[0], v[1]) < 0.999f)
		{
			Vec3Copy (w->p[i], p[nump]);
			nump++;
		}
	}

	if (nump == w->ptCount)
		return;

	w->ptCount = nump;
	memcpy (w->p, p, nump*sizeof(p[0]));
}

/*
============
WindingPlane
============
*/
qboolean WindingPlane( const winding_t *w, vec4_t plane )
{
	return PlaneFromPoints( plane, w->p[0], w->p[1], w->p[2] );
}

/* Dead-code reconstruction (not original source): WindingPlaneAndArea. The unused helper computes the
   normalized plane equation and area for a winding's vertex fan. Its original name is not known. */
float WindingPlaneAndArea( const winding_t *w, vec4_t plane )
{
	unsigned int i;
	vec3_t v1, v2, cross;
	float area;

	Vec3Clear( plane );
	for ( i = 2; i < w->ptCount; ++i )
	{
		Vec3Sub( w->p[i - 1], w->p[0], v1 );
		Vec3Sub( w->p[i], w->p[0], v2 );
		Vec3Cross( v2, v1, cross );
		Vec3Add( plane, cross, plane );
	}
	area = Vec3Normalize( plane ) * 0.5f;
	plane[3] = Vec3Dot( w->p[0], plane );
	return area;
}

/* Dead-code reconstruction (not original source): WindingPlaneFromPoints. The unused wrapper returns
   whether the winding defines a non-degenerate plane via WindingPlaneAndArea. Its original name is
   not known. */
qboolean WindingPlaneFromPoints( const winding_t *w, vec4_t plane )
{
	return WindingPlaneAndArea( w, plane ) != 0.0f ? qtrue : qfalse;
}

/*
=============
WindingArea
=============
*/
vec_t	WindingArea (winding_t *w)
{
	unsigned int	i;
	vec3_t	d1, d2, cross;
	vec_t	total;

	total = 0;
	for (i=2 ; i<w->ptCount ; i++)
	{
		Vec3Sub (w->p[i-1], w->p[0], d1);
		Vec3Sub (w->p[i], w->p[0], d2);
		Vec3Cross (d1, d2, cross);
		total += 0.5f * Vec3Length( cross );
	}
	return total;
}

/*
=============
WindingAreaWithKnownNormal
=============
*/
vec_t	WindingAreaWithKnownNormal (const winding_t *w, const vec3_t normal)
{
	unsigned int	i;
	vec3_t	d1, d2, cross;
	vec_t	total;

	total = 0;
	for (i=2 ; i<w->ptCount ; i++)
	{
		Vec3Sub (w->p[i-1], w->p[0], d1);
		Vec3Sub (w->p[i], w->p[0], d2);
		Vec3Cross (d2, d1, cross);
		total += Vec3Dot( cross, normal );
	}
	return total * 0.5f;
}

/* Dead-code reconstruction (not original source): WindingVertexIsConcave. The unused helper tests
   whether three consecutive winding vertices form a concave turn against the plane normal. Its
   original name is not known. */
bool WindingVertexIsConcave( const winding_t *w, unsigned int i0, unsigned int i1, unsigned int i2, const vec3_t normal )
{
	vec3_t d1, d2, cross;

	Vec3Sub( w->p[i1], w->p[i0], d1 );
	Vec3Sub( w->p[i2], w->p[i0], d2 );
	Vec3Cross( d2, d1, cross );
	if ( Vec3Dot( normal, cross ) >= -0.001f )
		return false;
	return true;
}

/* Dead-code reconstruction (not original source): WindingIsConvex. The unused helper checks whether
   all consecutive vertex triples of a winding are non-concave. Its original name is not known. */
bool WindingIsConvex( const winding_t *w, const vec3_t normal )
{
	unsigned int i;

	if ( WindingVertexIsConcave( w, w->ptCount - 2, w->ptCount - 1, 0, normal ) )
		return false;
	if ( WindingVertexIsConcave( w, w->ptCount - 1, 0, 1, normal ) )
		return false;
	for ( i = 2; i < w->ptCount; ++i )
	{
		if ( WindingVertexIsConcave( w, i - 2, i - 1, i, normal ) )
			return false;
	}
	return true;
}

/*
=============
WindingBounds
=============
*/
void	WindingBounds (winding_t *w, vec3_t mins, vec3_t maxs)
{
	unsigned int	i;
#line 223
	assert( w );
	assert( w->ptCount > 0 );

	Vec3Copy( w->p[0], mins );
	Vec3Copy( w->p[0], maxs );
	for (i=1 ; i<w->ptCount ; i++)
		AddPointToBounds( w->p[i], mins, maxs );
}

/*
=============
WindingCenter
=============
*/
void	WindingCenter (winding_t *w, vec3_t center)
{
	unsigned int	i;
	float	scale;

	Vec3Clear (center);
	for (i=0 ; i<w->ptCount ; i++)
		Vec3Add (w->p[i], center, center);

	scale = 1.0f/w->ptCount;
	Vec3Scale (center, scale, center);
}

/*
=================
BaseWindingForPlane
=================
*/
winding_t *BaseWindingForPlane (const float normal[3], vec_t dist)
{
	int		i, x;
	vec_t	max, v;
	vec3_t	org, vright, vup;
	winding_t	*w;

// find the major axis

	max = -BOGUS_RANGE;
	x = -1;
	for (i=0 ; i<3; i++)
	{
		v = fabs(normal[i]);
		if (v > max)
		{
			x = i;
			max = v;
		}
	}
	if (x==-1)
		Error ("BaseWindingForPlane: no axis found");

	Vec3Clear (vup);
	switch (x)
	{
	case 0:
	case 1:
		vup[2] = 1;
		break;
	case 2:
		vup[0] = 1;
		break;
	}

	v = Vec3Dot (vup, normal);
	Vec3Mad (vup, -v, normal, vup);
#line 322
	Vec3Normalize (vup);

	Vec3Scale (normal, dist, org);

	Vec3Cross (vup, normal, vright);

	Vec3Scale (vup, MAX_WORLD_COORD, vup);
	Vec3Scale (vright, MAX_WORLD_COORD, vright);

// project a really big	axis aligned box onto the plane
	w = AllocWinding (4);

	Vec3Sub (org, vright, w->p[0]);
	Vec3Add (w->p[0], vup, w->p[0]);

	Vec3Add (org, vright, w->p[1]);
	Vec3Add (w->p[1], vup, w->p[1]);

	Vec3Add (org, vright, w->p[2]);
	Vec3Sub (w->p[2], vup, w->p[2]);

	Vec3Sub (org, vright, w->p[3]);
	Vec3Sub (w->p[3], vup, w->p[3]);

	w->ptCount = 4;

	return w;
}

#line 353
vec_t WindingLargestTriangle( const vec3_t *points, int pointCount, const vec3_t normal, int *index0, int *index1, int *index2 );
winding_t *ReverseWinding( winding_t *w );

winding_t *WindingFromCoplanarPoints( const float *normal, const vec3_t *xyz, unsigned int xyzCount )
{
	float proj[64][2];
	unsigned int pointOrder[64];
	unsigned int hullOrder[64];
	int xAxis, yAxis;

#line 336
	assertWithInt( xyzCount <= ARRAY_COUNT( proj ), xyzCount );
	Vec3ProjectionCoords( normal, &xAxis, &yAxis );
	for ( unsigned int i = 0; i < xyzCount; ++i )
		Vec2Set( proj[i], xyz[i][xAxis], xyz[i][yAxis] );
	unsigned int hullCount = Com_ConvexHullOrder( proj, pointOrder, xyzCount, hullOrder );
#line 343
	vassert( hullCount <= xyzCount, "%i, %i", hullCount, xyzCount );
	winding_t *w = AllocWinding( hullCount );
	w->ptCount = hullCount;
	for ( unsigned int i = 0; i < hullCount; ++i )
		Vec3Copy( xyz[hullOrder[i]], w->p[i] );
	int idx0, idx1, idx2;
	if ( WindingLargestTriangle( w->p, w->ptCount, normal, &idx0, &idx1, &idx2 ) < 0.001f )
	{
		FreeWinding( w );
		return NULL;
	}
	vec4_t plane;
	PlaneFromPoints( plane, w->p[idx0], w->p[idx1], w->p[idx2] );
	if ( Vec3Dot( normal, plane ) < 0.0f )
	{
		winding_t *rev = ReverseWinding( w );
		FreeWinding( w );
		w = rev;
	}
	return w;
}

winding_t *MergeWindingList( const float *normal, const windingList_t *list )
{
	vec3_t xyz[64];
	unsigned int xyzCount;
	winding_t *hull;

#line 373
	assert( list );
	if ( !list->next )
		return CopyWinding( list->w );
	xyzCount = 0;
	do
	{
		if ( xyzCount + list->w->ptCount > ARRAY_COUNT( xyz ) )
		{
#line 383
			assert( xyzCount );
			hull = WindingFromCoplanarPoints( normal, xyz, xyzCount );
			if ( list->w->ptCount + hull->ptCount > ARRAY_COUNT( xyz ) )
				Error( "convex hull has too many vertices" );
			memcpy( xyz, hull->p, hull->ptCount * sizeof( vec3_t ) );
			xyzCount = hull->ptCount;
			FreeWinding( hull );
		}
		memcpy( &xyz[xyzCount], list->w->p, list->w->ptCount * sizeof( vec3_t ) );
		xyzCount += list->w->ptCount;
		list = list->next;
	}
	while ( list );
	return WindingFromCoplanarPoints( normal, xyz, xyzCount );
}

/* Dead-code reconstruction (not original source): BoxPlaneIntersectEdges. Computes intersections of a plane with parallel box edges for the unused standalone box-plane winding builder.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
int BoxPlaneIntersectEdges( const vec4_t plane, const vec3_t mins, const vec3_t maxs, const vec4_t boxPlanes[2][3], int axis0, int axis1, vec3_t *xyz );

/* Dead-code reconstruction (not original source): BoxPlaneWinding. Builds a winding by intersecting a plane with an AABB for the unused standalone box-plane helper.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
winding_t *BoxPlaneWinding( const vec4_t plane, const vec3_t mins, const vec3_t maxs )
{
	vec4_t boxPlanes[2][3];
	vec3_t xyz[12];
	int xyzCount;

	Vec4Set( boxPlanes[0][0], 1.0f, 0.0f, 0.0f, maxs[0] );
	Vec4Set( boxPlanes[0][1], 0.0f, 1.0f, 0.0f, maxs[1] );
	Vec4Set( boxPlanes[0][2], 0.0f, 0.0f, 1.0f, maxs[2] );
	Vec4Set( boxPlanes[1][0], -1.0f, 0.0f, 0.0f, -mins[0] );
	Vec4Set( boxPlanes[1][1], 0.0f, -1.0f, 0.0f, -mins[1] );
	Vec4Set( boxPlanes[1][2], 0.0f, 0.0f, -1.0f, -mins[2] );
	xyzCount = 0;
	xyzCount += BoxPlaneIntersectEdges( plane, mins, maxs, boxPlanes, 0, 1, &xyz[xyzCount] );
	xyzCount += BoxPlaneIntersectEdges( plane, mins, maxs, boxPlanes, 1, 2, &xyz[xyzCount] );
	xyzCount += BoxPlaneIntersectEdges( plane, mins, maxs, boxPlanes, 2, 0, &xyz[xyzCount] );
	if ( xyzCount < 3 )
		return NULL;
	return WindingFromCoplanarPoints( plane, xyz, xyzCount );
}

/* Dead-code reconstruction (not original source): BoxPlaneIntersectEdges. Computes intersections of a plane with parallel box edges for the unused standalone box-plane winding builder.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
int BoxPlaneIntersectEdges( const vec4_t plane, const vec3_t mins, const vec3_t maxs, const vec4_t boxPlanes[2][3], int axis0, int axis1, vec3_t *xyz )
{
	const float *planes[3];
	int count;

	planes[0] = plane;
	count = 0;
	planes[1] = boxPlanes[0][axis0];
	planes[2] = boxPlanes[0][axis1];
	if ( IntersectPlanes( planes, xyz[count] ) && PointInBounds( xyz[count], mins, maxs ) )
		++count;
	planes[2] = boxPlanes[1][axis1];
	if ( IntersectPlanes( planes, xyz[count] ) && PointInBounds( xyz[count], mins, maxs ) )
		++count;
	planes[1] = boxPlanes[1][axis0];
	if ( IntersectPlanes( planes, xyz[count] ) && PointInBounds( xyz[count], mins, maxs ) )
		++count;
	planes[2] = boxPlanes[0][axis1];
	if ( IntersectPlanes( planes, xyz[count] ) && PointInBounds( xyz[count], mins, maxs ) )
		++count;
	return count;
}

/* Dead-code reconstruction (not original source): WindingForAxialRect. Allocates an axial rectangle winding for the unused standalone box-face builder.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
winding_t *WindingForAxialRect( const vec3_t mins, const vec3_t maxs, unsigned int axis0, unsigned int axis1, unsigned int axis2, float dist )
{
	winding_t *w;

	w = AllocWinding( 4 );
	w->ptCount = 4;
	w->p[0][axis0] = mins[axis0];
	w->p[0][axis1] = mins[axis1];
	w->p[0][axis2] = dist;
	w->p[1][axis0] = maxs[axis0];
	w->p[1][axis1] = mins[axis1];
	w->p[1][axis2] = dist;
	w->p[2][axis0] = maxs[axis0];
	w->p[2][axis1] = maxs[axis1];
	w->p[2][axis2] = dist;
	w->p[3][axis0] = mins[axis0];
	w->p[3][axis1] = maxs[axis1];
	w->p[3][axis2] = dist;
	return w;
}

#line 443
/*
==================
CopyWinding
==================
*/
winding_t	*CopyWinding (const winding_t *w)
{
	int			size;
	winding_t	*c;

	c = AllocWinding (w->ptCount);
	size = (int)((winding_t *)0)->p[w->ptCount];
	memcpy (c, w, size);
	return c;
}

/*
==================
ReverseWinding
==================
*/
winding_t	*ReverseWinding (winding_t *w)
{
	unsigned int	i;
	winding_t	*c;

	c = AllocWinding (w->ptCount);
	for (i=0 ; i<w->ptCount ; i++)
	{
		Vec3Copy (w->p[w->ptCount-1-i], c->p[i]);
	}
	c->ptCount = w->ptCount;
	return c;
}

SideClassification ClipWindingEpsilonInPlace( const winding_t *in, const float normal[3], float dist, float epsilon, winding_t **front, winding_t **back )
{
	double dists[MAX_POINTS_ON_WINDING + 4];
	SideClassification sides[MAX_POINTS_ON_WINDING + 4];
	int counts[4];
	unsigned int i;
	float mid[3];
	unsigned int maxPts;
	winding_t *f, *b;
	int exactAxialPlane;
	int axialPlaneAxis;
	float axialDistance;
	unsigned int axis;

#line 534
	assert( in );
	assert( normal );
	assert( Vec3LengthSq( normal ) > 0 );
	assert( front );
	assert( back );
	counts[0] = 0;
	counts[1] = 0;
	counts[2] = 0;
	for ( i = 0; i < in->ptCount; ++i )
	{
		double dot = Vec3Dot( in->p[i], normal );
		dot -= dist;
		dists[i] = dot;
		if ( dot > epsilon )
			sides[i] = SIDE_FRONT;
		else if ( dot < -epsilon )
			sides[i] = SIDE_BACK;
		else
			sides[i] = SIDE_ON;
		++counts[sides[i]];
	}
	sides[i] = sides[0];
	dists[i] = dists[0];
	if ( !counts[SIDE_FRONT] )
		return counts[SIDE_BACK] ? SIDE_BACK : SIDE_ON;
	if ( !counts[SIDE_BACK] )
		return SIDE_FRONT;
	exactAxialPlane = 1;
	axialPlaneAxis = -1;
	axialDistance = 0.0f;
	for ( axis = 0; axis < 3; ++axis )
	{
		if ( normal[axis] == 1.0f )
		{
			axialPlaneAxis = axis;
			axialDistance = dist;
		}
		else if ( normal[axis] == -1.0f )
		{
			axialPlaneAxis = axis;
			axialDistance = -dist;
		}
		else if ( normal[axis] != 0.0f )
		{
			exactAxialPlane = 0;
			break;
		}
	}
#line 590
	assertWithInt( !exactAxialPlane || (axialPlaneAxis >= 0 && axialPlaneAxis < 3), axialPlaneAxis );
	maxPts = in->ptCount + 4;
	f = AllocWinding( maxPts );
	b = AllocWinding( maxPts );
	for ( i = 0; i < in->ptCount; ++i )
	{
		const float *p1 = in->p[i];
		if ( sides[i] == SIDE_ON )
		{
			Vec3Copy( p1, f->p[f->ptCount] );
			++f->ptCount;
			Vec3Copy( p1, b->p[b->ptCount] );
			++b->ptCount;
			continue;
		}
		if ( sides[i] == SIDE_FRONT )
		{
			Vec3Copy( p1, f->p[f->ptCount] );
			++f->ptCount;
		}
		if ( sides[i] == SIDE_BACK )
		{
			Vec3Copy( p1, b->p[b->ptCount] );
			++b->ptCount;
		}
		if ( sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i] )
			continue;
		const float *p2 = in->p[(i + 1) % in->ptCount];
		double denominator = dists[i] - dists[i + 1];
		mid[0] = (float)((p2[0] * dists[i] - p1[0] * dists[i + 1]) / denominator);
		mid[1] = (float)((p2[1] * dists[i] - p1[1] * dists[i + 1]) / denominator);
		mid[2] = (float)((p2[2] * dists[i] - p1[2] * dists[i + 1]) / denominator);
		if ( exactAxialPlane )
			mid[axialPlaneAxis] = axialDistance;
		Vec3Copy( mid, f->p[f->ptCount] );
		++f->ptCount;
		Vec3Copy( mid, b->p[b->ptCount] );
		++b->ptCount;
	}
#line 638
	vassert( f->ptCount <= maxPts, "%i, %i", f->ptCount, maxPts );
	vassert( b->ptCount <= maxPts, "%i, %i", b->ptCount, maxPts );
	assertWithInt( f->ptCount <= MAX_POINTS_ON_WINDING, f->ptCount );
	assertWithInt( b->ptCount <= MAX_POINTS_ON_WINDING, b->ptCount );
	*front = f;
	*back = b;
	return SIDE_CROSS;
}

SideClassification ClipWindingEpsilon( const winding_t *in, const float normal[3], float dist, float epsilon, winding_t **front, winding_t **back, qboolean keepOn )
{
	SideClassification side;

	side = ClipWindingEpsilonInPlace( in, normal, dist, epsilon, front, back );
	if ( side == SIDE_BACK )
	{
		*front = NULL;
		*back = CopyWinding( in );
	}
	else if ( side != SIDE_CROSS )
	{
		*front = CopyWinding( in );
		if ( keepOn && side == SIDE_ON )
			*back = CopyWinding( in );
		else
			*back = NULL;
	}
	return side;
}

void ChopWindingInPlace( winding_t **inout, const float normal[3], float dist, float epsilon )
{
	winding_t *in;
	float dists[MAX_POINTS_ON_WINDING + 4];
	SideClassification sides[MAX_POINTS_ON_WINDING + 4];
	int counts[3];
	unsigned int i;
	unsigned int maxPts;
	winding_t *f;

	in = *inout;
	counts[0] = counts[1] = counts[2] = 0;
	for ( i = 0; i < in->ptCount; ++i )
	{
		float dot = Vec3Dot( normal, in->p[i] );
		dot -= dist;
		dists[i] = dot;
		if ( dot > epsilon )
			sides[i] = SIDE_FRONT;
		else if ( dot < -epsilon )
			sides[i] = SIDE_BACK;
		else
			sides[i] = SIDE_ON;
		++counts[sides[i]];
	}
	sides[i] = sides[0];
	dists[i] = dists[0];
	if ( !counts[SIDE_FRONT] )
	{
		FreeWinding( in );
		*inout = NULL;
		return;
	}
	if ( !counts[SIDE_BACK] )
		return;
	maxPts = in->ptCount + 4;
	f = AllocWinding( maxPts );
	for ( i = 0; i < in->ptCount; ++i )
	{
		const float *p1 = in->p[i];
		if ( sides[i] == SIDE_ON )
		{
			Vec3Copy( p1, f->p[f->ptCount] );
			++f->ptCount;
			continue;
		}
		if ( sides[i] == SIDE_FRONT )
		{
			Vec3Copy( p1, f->p[f->ptCount] );
			++f->ptCount;
		}
		if ( sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i] )
			continue;
		const float *p2 = in->p[(i + 1) % in->ptCount];
		float mid[3];
		for ( int j = 0; j < 3; ++j )
		{
			if ( normal[j] == 1.0f )
				mid[j] = dist;
			else if ( normal[j] == -1.0f )
				mid[j] = -dist;
			else
				mid[j] = (p2[j] * dists[i] - p1[j] * dists[i + 1]) / (dists[i] - dists[i + 1]);
		}
		Vec3Copy( mid, f->p[f->ptCount] );
		++f->ptCount;
	}
#line 760
	vassert( f->ptCount <= maxPts, "%i, %i", f->ptCount, maxPts );
	if ( f->ptCount > MAX_POINTS_ON_WINDING )
		Error( "ClipWinding: MAX_POINTS_ON_WINDING" );
	FreeWinding( in );
	*inout = f;
}

/* Dead-code reconstruction (not original source): ChopWindingInPlaceByBounds. Chops a winding in place
   against all six planes of an axis-aligned bounding box. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
void ChopWindingInPlaceByBounds( winding_t **inout, const vec3_t mins, const vec3_t maxs, float epsilon )
{
	vec3_t normal;

	Vec3Set( normal, 1.0f, 0.0f, 0.0f );
	ChopWindingInPlace( inout, normal, mins[0], epsilon );
	if ( !*inout )
		return;
	Vec3Set( normal, -1.0f, 0.0f, 0.0f );
	ChopWindingInPlace( inout, normal, -maxs[0], epsilon );
	if ( !*inout )
		return;
	Vec3Set( normal, 0.0f, 1.0f, 0.0f );
	ChopWindingInPlace( inout, normal, mins[1], epsilon );
	if ( !*inout )
		return;
	Vec3Set( normal, 0.0f, -1.0f, 0.0f );
	ChopWindingInPlace( inout, normal, -maxs[1], epsilon );
	if ( !*inout )
		return;
	Vec3Set( normal, 0.0f, 0.0f, 1.0f );
	ChopWindingInPlace( inout, normal, mins[2], epsilon );
	if ( !*inout )
		return;
	Vec3Set( normal, 0.0f, 0.0f, -1.0f );
	ChopWindingInPlace( inout, normal, -maxs[2], epsilon );
}

winding_t	*ChopWinding (winding_t *in, vec3_t normal, vec_t dist)
{
	winding_t	*f, *b;

	ClipWindingEpsilon (in, normal, dist, ON_EPSILON, &f, &b, qfalse);
	FreeWinding (in);
	if (b)
		FreeWinding (b);
	return f;
}

/* Dead-code reconstruction (not original source): WindingMaxPlaneDist. The unused helper computes the
   maximum signed distance from a winding's vertices to a plane. Its original name is not known. */
vec_t WindingMaxPlaneDist( const winding_t *w, const vec3_t normal, vec_t dist )
{
	unsigned int i;
	vec_t d;
	vec_t maxDist;

	maxDist = 0.0f;
	for ( i = 0; i < w->ptCount; ++i )
	{
		d = Vec3Dot( w->p[i], normal ) - dist;
		if ( d < 0.0f )
			d = -d;
		if ( d > maxDist )
			maxDist = d;
	}
	return maxDist;
}

void WindingDistanceBounds( winding_t *w, const vec3_t normal, vec_t dist, vec_t *minDist, vec_t *maxDist )
{
	unsigned int	i;
	vec_t	d;

	*minDist = FLT_MAX;
	*maxDist = -FLT_MAX;
	for ( i = 0; i < w->ptCount; i++ )
	{
		d = Vec3Dot( w->p[i], normal ) - dist;
		if ( *minDist > d )
			*minDist = d;
		if ( *maxDist < d )
			*maxDist = d;
	}
}

/*
============
WindingOnPlaneSide
============
*/
int		WindingOnPlaneSide (winding_t *w, vec3_t normal, vec_t dist)
{
	qboolean	front, back;
	unsigned int	i;
	vec_t		d;

	front = qfalse;
	back = qfalse;
	for (i=0 ; i<w->ptCount ; i++)
	{
		d = Vec3Dot (w->p[i], normal) - dist;
		if (d < -ON_EPSILON)
		{
			if (front)
				return SIDE_CROSS;
			back = qtrue;
			continue;
		}
		if (d > ON_EPSILON)
		{
			if (back)
				return SIDE_CROSS;
			front = qtrue;
			continue;
		}
	}

	if (back)
		return SIDE_BACK;
	if (front)
		return SIDE_FRONT;
	return SIDE_ON;
}

/*
============
WindingIsOnPlane
============
*/
qboolean WindingIsOnPlane( winding_t *w, const vec3_t normal, vec_t dist, vec_t epsilon )
{
	unsigned int	i;
	vec_t	d;

	vec_t epsilonSq = epsilon * epsilon;
	for ( i = 0; i < w->ptCount; i++ )
	{
		d = Vec3Dot( w->p[i], normal ) - dist;
		if ( d * d > epsilonSq )
			return qfalse;
	}
	return qtrue;
}

/*
============
SnapWindingToPlane
============
*/
void SnapWindingToPlane( winding_t *w, const vec3_t normal, vec_t dist )
{
	unsigned int	i;
	vec_t	d;

#line 918
	assert( w );
	assert( normal );

	for ( i = 0; i < w->ptCount; i++ )
	{
		d = Vec3Dot( w->p[i], normal ) - dist;
		Vec3Mad( w->p[i], -d, normal, w->p[i] );
		w->p[i][0] = FudgeFloat( w->p[i][0], 8, 12 );
		w->p[i][1] = FudgeFloat( w->p[i][1], 8, 12 );
		w->p[i][2] = FudgeFloat( w->p[i][2], 8, 12 );
	}
}

/*
=================
AddWindingToConvexHull

Both w and *hull are on the same plane
=================
*/
#define	MAX_HULL_POINTS		128

void	AddWindingToConvexHull( winding_t *w, winding_t **hull, vec3_t normal ) {
	unsigned int	i, j, k;
	float		*p, *copy;
	vec3_t		dir;
	float		d;
	unsigned int	numHullPoints, numNew;
	vec3_t		hullPoints[MAX_HULL_POINTS];
	vec3_t		newHullPoints[MAX_HULL_POINTS];
	vec3_t		hullDirs[MAX_HULL_POINTS];
	qboolean	hullSide[MAX_HULL_POINTS];
	qboolean	outside;

	if ( !*hull ) {
		*hull = CopyWinding( w );
		return;
	}

	numHullPoints = (*hull)->ptCount;
	memcpy( hullPoints, (*hull)->p, numHullPoints * sizeof(vec3_t) );

	for ( i = 0 ; i < w->ptCount ; i++ ) {
		p = w->p[i];

		// calculate hull side vectors
		for ( j = 0 ; j < numHullPoints ; j++ ) {
			k = ( j + 1 ) % numHullPoints;

			Vec3Sub( hullPoints[k], hullPoints[j], dir );
			Vec3Normalize( dir );
			Vec3Cross( normal, dir, hullDirs[j] );
		}

		outside = qfalse;
		for ( j = 0 ; j < numHullPoints ; j++ ) {
			Vec3Sub( p, hullPoints[j], dir );
			d = Vec3Dot( dir, hullDirs[j] );
			if ( d >= ON_EPSILON ) {
				outside = qtrue;
			}
			if ( d >= -ON_EPSILON ) {
				hullSide[j] = qtrue;
			} else {
				hullSide[j] = qfalse;
			}
		}

		// if the point is effectively inside, do nothing
		if ( !outside ) {
			continue;
		}

		// find the back side to front side transition
		for ( j = 0 ; j < numHullPoints ; j++ ) {
			if ( !hullSide[ j % numHullPoints ] && hullSide[ (j + 1) % numHullPoints ] ) {
				break;
			}
		}
		if ( j == numHullPoints ) {
			continue;
		}

		// insert the point here
		Vec3Copy( p, newHullPoints[0] );
		numNew = 1;

		// copy over all points that aren't double fronts
		j = (j+1)%numHullPoints;
		for ( k = 0 ; k < numHullPoints ; k++ ) {
			if ( hullSide[ (j+k) % numHullPoints ] && hullSide[ (j+k+1) % numHullPoints ] ) {
				continue;
			}
			copy = hullPoints[ (j+k+1) % numHullPoints ];
			Vec3Copy( copy, newHullPoints[numNew] );
			numNew++;
		}

		numHullPoints = numNew;
		memcpy( hullPoints, newHullPoints, numHullPoints * sizeof(vec3_t) );
	}

	FreeWinding( *hull );
	*hull = AllocWinding( numHullPoints );
	(*hull)->ptCount = numHullPoints;
	memcpy( (*hull)->p, hullPoints, numHullPoints * sizeof(vec3_t) );
}

// snapping windings to the integer grid

/*
=============
SnapWindingToPlaneDouble
=============
*/
/*
=============
CheckWindingPlane
=============
*/
void CheckWindingPlane( winding_t *w, vec3_t normal, vec_t dist ) {
	unsigned int	i;
	vec_t	error;

	if ( !w )
		return;

	for ( i = 0; i < w->ptCount; i++ ) {
		error = Vec3Dot( w->p[i], normal ) - dist;
#line 1041
		assertWithFloat( I_fabs( error ) < I_fmax( 0.1f, 0.00001f * I_fabs( dist ) ), error );
	}
}

/*
=============
ColinearEdge
=============
*/
int ColinearEdge( vec3_t pointA, vec3_t pointB, vec3_t lineEnd, vec_t tolerance ) {
	vec3_t delta, direction, projected, perp;
	vec_t projection;
	float length;
	Vec3Sub( pointB, pointA, delta );
	Vec3Sub( lineEnd, pointA, direction );
	length = Vec3Normalize( direction );
	if ( length == 0 ) {
		return 0;
	}
	projection = Vec3Dot( direction, delta );
	Vec3Scale( direction, projection, projected );
	Vec3Sub( delta, projected, perp );
	if ( Vec3Length( perp ) < tolerance ) {
		return 1;
	}
	return 0;
}
/*
=============
ColinearEdge2D
=============
*/
int ColinearEdge2D( vec2_t pointA, vec2_t pointB, vec2_t lineEnd, vec_t tolerance ) {
	vec3_t delta, direction, projected, perp;
	vec_t projection;
	float length;
	Vec2Sub( pointB, pointA, delta );
	Vec2Sub( lineEnd, pointA, direction );
	length = Vec2Normalize( direction );
	if ( length == 0 ) {
		return 0;
	}
	projection = Vec2Dot( direction, delta );
	Vec2Scale( direction, projection, projected );
	Vec2Sub( delta, projected, perp );
	if ( Vec2Length( perp ) < tolerance ) {
		return 1;
	}
	return 0;
}
/* Dead-code reconstruction (not original source): WindingMinWidth. Computes minimum width across edge
   planes of a convex winding for the unused standalone winding utility. Its original name is not
   known. */
float WindingMinWidth( const winding_t *w, const vec3_t normal )
{
	unsigned int i, j, k;
	vec3_t edge;
	vec4_t plane;
	float edgeLen, dist, maxDist, minWidth;

#line 1114
	assert( w );
	assert( w->ptCount >= 3 );
	minWidth = FLT_MAX;
	for ( j = w->ptCount - 1, i = 0; i < w->ptCount; j = i, ++i )
	{
		Vec3Sub( w->p[i], w->p[j], edge );
		Vec3Cross( edge, normal, plane );
		edgeLen = Vec3Normalize( plane );
		plane[3] = Vec3Dot( w->p[j], plane );
		maxDist = -FLT_MAX;
		k = (i + 1) % w->ptCount;
		do
		{
			dist = Vec3Dot( w->p[k], plane ) - plane[3];
#line 1130
			assertWithFloat( dist >= -0.1f || edgeLen < 1.0f, dist );
			if ( dist < maxDist )
				break;
			maxDist = dist;
			k = (k + 1) % w->ptCount;
		} while ( k != j );
		if ( maxDist < minWidth )
			minWidth = maxDist;
	}
	return minWidth;
}

/*
=============
PointsInFrontOfPlane
=============
*/
/* Dead-code reconstruction (not original source): PointsInFrontOfPlane. Tests winding points for the
   unused standalone coplanar winding predicates. Its original name is not known. */
#line 1235
qboolean PointsInFrontOfPlane( vec3_t *points, int pointCount, const vec3_t normal, vec_t dist, vec_t epsilon ) {
	int i;
	vec_t d;
	for ( i = 0; i < pointCount; i++ ) {
		d = Vec3Dot( points[i], normal ) - dist;
		if ( d < -epsilon )
			return qfalse;
	}
	return qtrue;
}

/*
=============
PointsBehindPlane
=============
*/
qboolean PointsBehindPlane( vec3_t *points, int pointCount, const vec3_t normal, vec_t dist, vec_t epsilon ) {
	int i;
	vec_t d;

	for ( i = 0; i < pointCount; i++ ) {
		d = Vec3Dot( points[i], normal ) - dist;
		if ( d > epsilon )
			return qfalse;
	}
	return qtrue;
}

/*
=============
WindingEdgeSeparates

True if one of the edge planes of w puts all of other on its front side
=============
*/
qboolean WindingEdgeSeparates( winding_t *w, winding_t *other, const vec3_t normal, vec_t epsilon ) {
	unsigned int	i;
	vec3_t	edge;
	vec4_t	plane;
	vec_t	minDist, maxDist;
	vec_t	minEpsilon;

	minEpsilon = (epsilon * 0.01f);
	for ( i = 0; i < w->ptCount; i++ ) {
		Vec3Sub( w->p[(i + 1) % w->ptCount], w->p[i], edge );
		Vec3Cross( normal, edge, plane );
		Vec3Normalize( plane );
		plane[3] = Vec3Dot( w->p[i], plane );
		WindingDistanceBounds( other, plane, plane[3], &minDist, &maxDist );
		if ( minDist >= -minEpsilon )
			return qtrue;
		if ( minDist > -epsilon && maxDist > -3.0f * minDist && minDist > -0.25f * WindingMaxPlaneDist( w, plane, plane[3] ) )
			return qtrue;
	}
	return qfalse;
}

/* Dead-code reconstruction (not original source): CoplanarWindingsDisjoint. Tests whether two coplanar
   windings are separated by an edge plane for the unused standalone winding predicates. Its
   original name is not known. */
qboolean CoplanarWindingsDisjoint( winding_t *a, winding_t *b, const vec3_t normal, vec_t epsilon ) {
	return WindingEdgeSeparates( a, b, normal, epsilon ) || WindingEdgeSeparates( b, a, normal, epsilon ) ? qtrue : qfalse;
}

/*
=============
WindingContainsWinding

True if every point of inner is behind all edge planes of outer
=============
*/
qboolean WindingContainsWinding( winding_t *outer, winding_t *inner, const vec3_t normal, vec_t epsilon ) {
	unsigned int	i, j;
	vec3_t	edge;
	vec4_t	plane;

	for ( i = 0; i < outer->ptCount; i++ ) {
		Vec3Sub( outer->p[(i + 1) % outer->ptCount], outer->p[i], edge );
		Vec3Cross( normal, edge, plane );
		Vec3Normalize( plane );
		plane[3] = Vec3Dot( plane, outer->p[i] ) + epsilon;
		for ( j = 0; j < inner->ptCount; j++ ) {
			if ( Vec3Dot( inner->p[j], plane ) > plane[3] )
				return qfalse;
		}
	}
	return qtrue;
}

/*
=============
WindingsAreEqual
=============
*/
qboolean WindingsAreEqual( winding_t *a, winding_t *b, const vec3_t normal, vec_t epsilon ) {
	return WindingContainsWinding( a, b, normal, epsilon ) && WindingContainsWinding( b, a, normal, epsilon ) ? qtrue : qfalse;
}

/*
=============
WindingLargestTriangle
=============
*/
vec_t WindingLargestTriangle( const vec3_t *points, int pointCount, const vec3_t normal, int *index0, int *index1, int *index2 ) {
	int		i, j, k;
	vec3_t	edge0, edge1, cross;
	vec_t	area, bestArea;

	*index0 = 0;
	*index1 = 1;
	*index2 = 2;
	bestArea = 0;
	for ( k = 2; k < pointCount; k++ ) {
		for ( j = 1; j < k; j++ ) {
			Vec3Sub( points[k], points[j], edge1 );
			for ( i = 0; i < j; i++ ) {
				Vec3Sub( points[i], points[j], edge0 );
				Vec3Cross( edge0, edge1, cross );
				area = I_fabs( Vec3Dot( cross, normal ) );
				if ( area > bestArea ) {
					bestArea = area;
					*index0 = i;
					*index1 = j;
					*index2 = k;
				}
			}
		}
	}
	return bestArea;
}

#line 1363
/*
=============
WindingContainsAnyPoint

False if every point is outside one of the edges of w
=============
*/
qboolean WindingContainsAnyPoint( winding_t *w, const vec3_t normal, vec_t dist, vec3_t *points, unsigned int ptCount ) {
	byte	culled[16384];
	unsigned int	culledCount;
	unsigned int	i, j, k;
	vec3_t	edge;
	vec4_t	plane;

#line 1296
	assertWithInt( ptCount <= ARRAY_COUNT( culled ), ptCount );

	memset( culled, 0, ptCount );
	culledCount = 0;
	for ( j = w->ptCount - 1, i = 0; i < w->ptCount; j = i, i++ ) {
		Vec3Sub( w->p[i], w->p[j], edge );
		if ( Vec3LengthSq( edge ) < ON_EPSILON )
			continue;
		Vec3Cross( normal, edge, plane );
		Vec3Normalize( plane );
		plane[3] = Vec3Dot( plane, w->p[i] );
		for ( k = 0; k < ptCount; k++ ) {
			if ( culled[k] )
				continue;
			if ( Vec3Dot( plane, points[k] ) > plane[3] + ON_EPSILON ) {
				culled[k] = qtrue;
				culledCount++;
				if ( culledCount == ptCount )
					return qfalse;
			}
		}
	}
	return qtrue;
}

#line 1409
/*
============
RemoveDuplicatePoints
============
*/
void RemoveDuplicatePoints( winding_t *w, vec_t epsilon ) {
	unsigned int	ptIndex, lastKeptPtIndex;
	vec_t	epsilonSq;

#line 1336
	assert( w );
	assert( w->ptCount >= 3 );

	epsilonSq = epsilon * epsilon;
	while ( w->ptCount && Vec3DistanceSq( w->p[0], w->p[w->ptCount - 1] ) <= epsilonSq )
		w->ptCount--;

	if ( w->ptCount < 3 ) {
		w->ptCount = 0;
		return;
	}

	lastKeptPtIndex = 0;
	for ( ptIndex = 1; ptIndex < w->ptCount; ptIndex++ ) {
		if ( Vec3DistanceSq( w->p[ptIndex], w->p[lastKeptPtIndex] ) > epsilonSq ) {
			lastKeptPtIndex++;
			Vec3Copy( w->p[ptIndex], w->p[lastKeptPtIndex] );
		}
	}

#line 1358
	vsanityCheck( w->ptCount >= lastKeptPtIndex + 1, "%i, %i", w->ptCount, lastKeptPtIndex + 1 );
	w->ptCount = lastKeptPtIndex + 1;
}


void WindingToLightmapCoords( const winding_t *w, const float (*lmBasis)[4], float (*coords)[2] )
{
	unsigned int i;

	for ( i = 0; i < w->ptCount; ++i )
	{
		coords[i][0] = (Vec3Dot( w->p[i], lmBasis[0] ) + lmBasis[0][3]) * 1024.0f;
		coords[i][1] = (Vec3Dot( w->p[i], lmBasis[1] ) + lmBasis[1][3]) * 1024.0f;
	}
}

void LightmapCoordsToWorldBasis( const vec4_t plane, const float (*lmBasis)[4], vec3_t sVec, vec3_t tVec, vec3_t origin )
{
	double det;
	double p0, p1, p2, p3;
	float sOff, tOff;
	float cross0, cross1, cross2;

	cross0 = lmBasis[0][1] * lmBasis[1][2] - lmBasis[0][2] * lmBasis[1][1];
	cross1 = lmBasis[0][2] * lmBasis[1][0] - lmBasis[0][0] * lmBasis[1][2];
	cross2 = lmBasis[0][0] * lmBasis[1][1] - lmBasis[0][1] * lmBasis[1][0];
	det = (double)(plane[0] * cross0) + (double)(plane[1] * cross1) + (double)(plane[2] * cross2);
	if ( det == 0.0 )
		Error( "singular lightmap coordinates" );
	p0 = plane[0] / det;
	p1 = plane[1] / det;
	p2 = plane[2] / det;
	p3 = plane[3] / det;
	sVec[0] = (float)(lmBasis[1][1] * p2 - lmBasis[1][2] * p1);
	sVec[1] = (float)(lmBasis[1][2] * p0 - lmBasis[1][0] * p2);
	sVec[2] = (float)(lmBasis[1][0] * p1 - lmBasis[1][1] * p0);
	tVec[0] = (float)(lmBasis[0][2] * p1 - lmBasis[0][1] * p2);
	tVec[1] = (float)(lmBasis[0][0] * p2 - lmBasis[0][2] * p0);
	tVec[2] = (float)(lmBasis[0][1] * p0 - lmBasis[0][0] * p1);
	origin[0] = (float)((lmBasis[0][1] * lmBasis[1][2] - lmBasis[0][2] * lmBasis[1][1]) * p3);
	origin[1] = (float)((lmBasis[0][2] * lmBasis[1][0] - lmBasis[0][0] * lmBasis[1][2]) * p3);
	origin[2] = (float)((lmBasis[0][0] * lmBasis[1][1] - lmBasis[0][1] * lmBasis[1][0]) * p3);
	tOff = -lmBasis[1][3];
	sOff = -lmBasis[0][3];
	origin[0] = origin[0] + sOff * sVec[0] + tOff * tVec[0];
	origin[1] = origin[1] + sOff * sVec[1] + tOff * tVec[1];
	origin[2] = origin[2] + sOff * sVec[2] + tOff * tVec[2];
	Vec3Scale( sVec, 1.0f / 1024.0f, sVec );
	Vec3Scale( tVec, 1.0f / 1024.0f, tVec );
}

/* Dead-code reconstruction (not original source): WindingsAreCoplanar. Checks whether two windings
   share the same plane within angular and distance tolerances. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
bool WindingsAreCoplanar( const winding_t *w0, const vec3_t normal0, float dist0, const winding_t *w1, const vec3_t normal1, float dist1 )
{
	unsigned int i;

	if ( Vec3Dot( normal0, normal1 ) < 0.999f )
		return false;
	if ( I_fabs( dist0 - dist1 ) > 0.001f )
		return false;
	for ( i = 0; i < w0->ptCount; ++i )
	{
		if ( Vec3Dot( w0->p[i], normal1 ) - dist1 > 0.001f )
			return false;
	}
	for ( i = 0; i < w1->ptCount; ++i )
	{
		if ( Vec3Dot( w1->p[i], normal0 ) - dist0 > 0.001f )
			return false;
	}
	return true;
}
