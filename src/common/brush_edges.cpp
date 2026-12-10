#line 1 "C:\\trees\\cod3\\cod3src\\common\\brush_edges.cpp"
#include "cmdlib.h"
#include <float.h>
#include "mathlib.h"
#include "polylib.h"
#include "brush_edges.h"
#include "../src/universal/com_math.h"
#include "../src/universal/assertive.h"

__inline int Vec3CompareCustomEpsilon( const vec3_t v0, const vec3_t v1, float epsilon )
{
	return VecNCompareCustomEpsilon( v0, v1, epsilon, 3 );
}

__inline float BrushVec3Distance( const vec3_t p1, const vec3_t p2 )
{
	vec3_t delta;
	Vec3Sub( p2, p1, delta );
	return Vec3Length( delta );
}


static adjacencyWinding_t *AllocAdjacencyWinding( int points )
{
	adjacencyWinding_t *w;
	int s;

	s = sizeof( int ) * (points + 1);
	w = (adjacencyWinding_t *)malloc( s );
	if ( !w )
		Error( "out of memory: adjacencyWinding_t\n" );
	memset( w, 0, s );
	return w;
}

void FreeWinding( adjacencyWinding_t *w )
{
	if ( w->numsides == 0xDEADDEAD )
		Error( "FreeWinding: freed a freed winding" );
	w->numsides = 0xDEADDEAD;
	free( w );
}

adjacencyWinding_t *ReallocAdjacencyWinding( adjacencyWinding_t *w )
{
	adjacencyWinding_t *newWinding;

#line 54
	assert( w );
	newWinding = AllocAdjacencyWinding( w->numsides );
	memcpy( newWinding, w, (int)sizeof( int ) * (w->numsides + 1) );
	return newWinding;
}

static void ReverseAdjacencyWinding( adjacencyWinding_t *w )
{
	int count = w->numsides;
	int *start = &w->sides[0];
	int *end = &w->sides[count - 1];
	while ( start < end )
	{
		int temp = *start;
		*start = *end;
		*end = temp;
		--end;
		++start;
	}
}

static float RepresentativeTriangleFromWinding( const float (*xyz)[3], int pointCount, const float *normal, int *i0, int *i1, int *i2 )
{
	int i, j, k;
	float vb[3], vc[3], va[3];
	float signedArea, areaMagnitude, areaBest;

	*i0 = 0;
	*i1 = 1;
	*i2 = 2;
	areaBest = 0.0f;
	for ( k = 2; k < pointCount; ++k )
	{
		for ( j = 1; j < k; ++j )
		{
			Vec3Sub( xyz[k], xyz[j], vb );
			for ( i = 0; i < j; ++i )
			{
				Vec3Sub( xyz[i], xyz[j], va );
				Vec3Cross( va, vb, vc );
				signedArea = Vec3Dot( vc, normal );
				areaMagnitude = I_fabs( signedArea );
				if ( areaMagnitude > areaBest )
				{
					areaBest = areaMagnitude;
					*i0 = i;
					*i1 = j;
					*i2 = k;
				}
			}
		}
	}
	return areaBest;
}

static bool IntAlreadyInList( const int *list, int listCount, int value )
{
	int listIndex;

	for ( listIndex = 0; listIndex < listCount; ++listIndex )
	{
		if ( list[listIndex] == value )
			return true;
	}
	return false;
}

static int GetPointListAllowDupes( int planeIndex, const SimplePlaneIntersection *pts, int ptCount, const SimplePlaneIntersection **xyz, int xyzLimit )
{
	int xyzCount;
	int ptIndex;

	xyzCount = 0;
	for ( ptIndex = 0; ptIndex < ptCount; ++ptIndex )
	{
		if ( planeIndex == pts[ptIndex].planeIndex[0] || planeIndex == pts[ptIndex].planeIndex[1] || planeIndex == pts[ptIndex].planeIndex[2] )
		{
			if ( xyzCount == xyzLimit )
				return 0;
			xyz[xyzCount++] = &pts[ptIndex];
		}
	}
	return xyzCount;
}

static bool IsPtFormedByThisPlane( int plane, const SimplePlaneIntersection *pt )
{
	if ( pt->planeIndex[0] == plane )
		return true;
	if ( pt->planeIndex[1] == plane )
		return true;
	if ( pt->planeIndex[2] == plane )
		return true;
	return false;
}

static bool PlaneInCommonExcluding( const SimplePlaneIntersection *pt1, const SimplePlaneIntersection *pt2, int excludePlane, int *result )
{
	int j;
	int i;

	for ( i = 0; i < 3; ++i )
	{
		for ( j = 0; j < 3; ++j )
		{
			if ( pt1->planeIndex[i] == pt2->planeIndex[j] && pt1->planeIndex[i] != excludePlane )
			{
				*result = pt1->planeIndex[i];
				return true;
			}
		}
	}
	return false;
}

static int SecondPlane( const SimplePlaneIntersection *point, int plane )
{
	int planeIndex;

	for ( planeIndex = 0; planeIndex < 3; ++planeIndex )
	{
		if ( point->planeIndex[planeIndex] != plane )
			return point->planeIndex[planeIndex];
	}
#line 198
	assertFail( "all planes identical" );
	return -1;
}

static int ThirdPlane( const SimplePlaneIntersection *point, int plane1, int plane2 )
{
	int planeIndex;

	for ( planeIndex = 0; planeIndex < 3; ++planeIndex )
	{
		if ( point->planeIndex[planeIndex] != plane1 && point->planeIndex[planeIndex] != plane2 )
			return point->planeIndex[planeIndex];
	}
#line 212
	assertFail( "no third plane" );
	return -1;
}

static const SimplePlaneIntersection **NextPointFormedByThisPlane( int planeIndex, const SimplePlaneIntersection **begin, const SimplePlaneIntersection **end )
{
	while ( begin != end )
	{
		const SimplePlaneIntersection *point = *begin;
		if ( IsPtFormedByThisPlane( planeIndex, point ) )
			break;
		++begin;
	}
	return begin;
}

static int NumberOfOccurancesOfPlane( int planeIndex, const SimplePlaneIntersection **pts, int ptCount )
{
	const SimplePlaneIntersection **end;
	int occurances;
	const SimplePlaneIntersection **pt;

#line 232
	assert( pts );
	if ( !ptCount )
		return 0;
	end = &pts[ptCount];
	occurances = 0;
	for ( pt = NextPointFormedByThisPlane( planeIndex, pts, end );
	      pt != end;
	      pt = NextPointFormedByThisPlane( planeIndex, pt + 1, end ) )
	{
		++occurances;
	}
	return occurances;
}

static bool FindCycleBFS(
	int basePlane,
	const SimplePlaneIntersection **pts,
	int ptsCount,
	const SimplePlaneIntersection *start,
	const SimplePlaneIntersection *end,
	int connectingPlane,
	const SimplePlaneIntersection **resultCycle,
	int *resultCycleCount )
{
	struct QueueNode
	{
		const SimplePlaneIntersection *point;
		int plane;
		int depth;
		QueueNode *parent;
	};

	QueueNode queue[1024];
	int queueTail;
	int queueHead;
	int goalPlane;

#line 266
	assert( IsPtFormedByThisPlane( connectingPlane, start ) );
	assert( IsPtFormedByThisPlane( connectingPlane, end ) );

	queue[0].point = start;
	queue[0].plane = ThirdPlane( start, basePlane, connectingPlane );
	queue[0].depth = 1;
	queue[0].parent = NULL;
	queueTail = 0;
	queueHead = 1;
	goalPlane = ThirdPlane( end, basePlane, connectingPlane );

	while ( queueHead > queueTail )
	{
		const SimplePlaneIntersection **ptsEnd = pts + ptsCount;
		const SimplePlaneIntersection **found = NextPointFormedByThisPlane( queue[queueTail].plane, pts, ptsEnd );
		while ( found != ptsEnd )
		{
			int nextPlane = ThirdPlane( *found, basePlane, queue[queueTail].plane );
			if ( nextPlane != connectingPlane )
			{
				int previousIndex = 0;
				while ( previousIndex < queueHead && queue[previousIndex].plane != nextPlane )
					++previousIndex;

				if ( previousIndex >= queueHead )
				{
#line 299
					bcassert( queueHead, ARRAY_COUNT( queue ) );
					queue[queueHead].point = *found;
					queue[queueHead].plane = nextPlane;
					queue[queueHead].depth = queue[queueTail].depth + 1;
					queue[queueHead].parent = &queue[queueTail];
					++queueHead;
					if ( nextPlane == goalPlane )
					{
						QueueNode *node = &queue[queueHead - 1];
						int cycleIndex;
#line 318
						sanityCheck( node->plane == goalPlane );
						*resultCycleCount = node->depth + 1;
						cycleIndex = node->depth;
						do
						{
							resultCycle[cycleIndex--] = node->point;
							node = node->parent;
						} while ( node );
						sanityCheck( cycleIndex == 0 );
						resultCycle[0] = end;
						return true;
					}
				}
			}
			found = NextPointFormedByThisPlane( queue[queueTail].plane, found + 1, ptsEnd );
		}
		++queueTail;
	}

	*resultCycleCount = 0;
	return false;
}

static int RemovePtsWithPlanesThatOccurLessThanTwice( const SimplePlaneIntersection **pts, int ptsCount )
{
	int ptsIndex;

	ptsIndex = 0;
	while ( ptsIndex < ptsCount )
	{
		if ( NumberOfOccurancesOfPlane( pts[ptsIndex]->planeIndex[0], pts, ptsCount ) >= 2
		    && NumberOfOccurancesOfPlane( pts[ptsIndex]->planeIndex[1], pts, ptsCount ) >= 2
		    && NumberOfOccurancesOfPlane( pts[ptsIndex]->planeIndex[2], pts, ptsCount ) >= 2 )
		{
			++ptsIndex;
		}
		else
		{
			memmove( &pts[ptsIndex], &pts[ptsIndex + 1], sizeof( pts[0] ) * (ptsCount - ptsIndex - 1) );
			--ptsCount;
			ptsIndex = 0;
		}
	}
	return ptsIndex;
}

static const SimplePlaneIntersection *RemoveNextPointFormedByThisPlane( int planeIndex, const SimplePlaneIntersection **begin, const SimplePlaneIntersection **end )
{
	const SimplePlaneIntersection **found = NextPointFormedByThisPlane( planeIndex, begin, end );
	if ( found == end )
		return NULL;
	const SimplePlaneIntersection *point = *found;
	memmove( found, found + 1, sizeof( *found ) * (end - (found + 1)) );
	return point;
}

static int GetPtsFormedByPlane( int planeIndex, const SimplePlaneIntersection **pts, int ptCount, const SimplePlaneIntersection **result, int maxResults )
{
	const SimplePlaneIntersection **end;
	int occurances;
	const SimplePlaneIntersection **pt;

#line 375
	assert( pts );
	assert( result );
	if ( !ptCount )
		return 0;
	end = &pts[ptCount];
	occurances = 0;
	for ( pt = NextPointFormedByThisPlane( planeIndex, pts, end );
	      pt != end;
	      pt = NextPointFormedByThisPlane( planeIndex, pt + 1, end ) )
	{
#line 387
		assert( occurances < maxResults );
		result[occurances++] = *pt;
	}
	return occurances;
}

static float CyclePerimiter( const SimplePlaneIntersection **pts, int ptsCount )
{
	float perimeter;
	int ptsIndex;

#line 403
	assert( ptsCount > 2 );
	perimeter = BrushVec3Distance( pts[0]->xyz, pts[ptsCount - 1]->xyz );
	for ( ptsIndex = 1; ptsIndex < ptsCount; ++ptsIndex )
		perimeter += BrushVec3Distance( pts[ptsIndex]->xyz, pts[ptsIndex - 1]->xyz );
	return perimeter;
}

static bool IsConvex( const float (*pts)[3], unsigned int ptCount )
{
	unsigned int ptIndex3;
	float edge1[3];
	float edge2[3];
	float normal[3];
	unsigned int ptIndex2;
	unsigned int ptIndex1;
	float normal2[3];
	float normalMag;

#line 424
	assert( ptCount > 2 );
	ptIndex2 = ptCount - 1;
	ptIndex1 = ptIndex2 - 1;
	for ( ptIndex3 = 0; ptIndex3 < ptCount; ++ptIndex3 )
	{
		Vec3Sub( pts[ptIndex2], pts[ptIndex1], edge1 );
		Vec3Sub( pts[ptIndex3], pts[ptIndex2], edge2 );
#line 434
		assert( Vec3LengthSq( edge1 ) > 0 );
		assert( Vec3LengthSq( edge2 ) > 0 );
		Vec3Cross( edge1, edge2, normal );
		normalMag = Vec3Normalize( normal );
		if ( !(normalMag < 0.01) )
			break;
		if ( Vec3Dot( edge1, edge2 ) < 0.0 )
			return false;
		ptIndex1 = ptIndex2;
		ptIndex2 = ptIndex3;
	}
	ptIndex1 = ptIndex2;
	ptIndex2 = ptIndex3;
	for ( ++ptIndex3; ptIndex3 < ptCount; ++ptIndex3 )
	{
		Vec3Sub( pts[ptIndex2], pts[ptIndex1], edge1 );
		Vec3Sub( pts[ptIndex3], pts[ptIndex2], edge2 );
#line 458
		assert( Vec3LengthSq( edge1 ) > 0 );
		assert( Vec3LengthSq( edge2 ) > 0 );
		Vec3Cross( edge1, edge2, normal2 );
		normalMag = Vec3Normalize( normal2 );
		if ( normalMag < 0.01 )
		{
			if ( Vec3Dot( edge1, edge2 ) < 0.0 )
				return false;
		}
		else if ( Vec3Dot( normal, normal2 ) < 0.5 )
		{
			return false;
		}
		ptIndex1 = ptIndex2;
		ptIndex2 = ptIndex3;
	}
	return true;
}

static bool TestConvexWithoutNearPoints( const SimplePlaneIntersection **pts, unsigned int ptCount )
{
	float p1[1024][3];
	unsigned int i;

	for ( i = 0; i < ptCount; ++i )
		Vec3Copy( pts[i]->xyz, p1[i] );
	i = 1;
	while ( i < ptCount )
	{
		if ( Vec3DistanceSq( p1[i], p1[i - 1] ) < 1.0f )
		{
			memmove( &p1[i], &p1[i + 1], sizeof( p1[0] ) * (ptCount - i - 1) );
			--ptCount;
		}
		else
		{
			++i;
		}
	}
	if ( Vec3DistanceSq( p1[0], p1[ptCount - 1] ) < 1.0f )
		--ptCount;
	if ( ptCount < 3 )
		return false;
	return IsConvex( p1, ptCount );
}

static bool CycleLess( bool isConvex1, bool isConvex2, float perimiter1, float perimiter2, int nodeCount1, int nodeCount2 )
{
	if ( isConvex1 )
	{
		if ( !isConvex2 )
			return false;
	}
	else if ( isConvex2 )
	{
		return true;
	}
	if ( perimiter1 < perimiter2 - 1.0f )
		return true;
	if ( perimiter2 < perimiter1 - 1.0f )
		return false;
	if ( nodeCount1 > nodeCount2 )
		return true;
	return false;
}

static int ChooseEdgeToRemove( int basePlane, int connectingPlane, const SimplePlaneIntersection **pts, int ptsCount, const SimplePlaneIntersection **edges )
{
	const SimplePlaneIntersection *cycles[3][1024];
	int cycleCount[3];
	float cyclePerimeter[3];
	bool isConvex[3];
	bool isCycle[3];
	int bestCycle;

	isCycle[0] = FindCycleBFS( basePlane, pts, ptsCount, edges[0], edges[1], connectingPlane, cycles[0], &cycleCount[0] );
	isCycle[1] = FindCycleBFS( basePlane, pts, ptsCount, edges[0], edges[2], connectingPlane, cycles[1], &cycleCount[1] );
	isCycle[2] = FindCycleBFS( basePlane, pts, ptsCount, edges[1], edges[2], connectingPlane, cycles[2], &cycleCount[2] );
#line 549
	assert( isCycle[0] && isCycle[1] && isCycle[2] );

	cyclePerimeter[0] = CyclePerimiter( cycles[0], cycleCount[0] );
	cyclePerimeter[1] = CyclePerimiter( cycles[1], cycleCount[1] );
	cyclePerimeter[2] = CyclePerimiter( cycles[2], cycleCount[2] );

	isConvex[0] = TestConvexWithoutNearPoints( cycles[0], cycleCount[0] );
	isConvex[1] = TestConvexWithoutNearPoints( cycles[1], cycleCount[1] );
	isConvex[2] = TestConvexWithoutNearPoints( cycles[2], cycleCount[2] );

	if ( CycleLess( isConvex[0], isConvex[1], cyclePerimeter[0], cyclePerimeter[1], cycleCount[0], cycleCount[1] ) )
		bestCycle = 1;
	else
		bestCycle = 0;
	if ( CycleLess( isConvex[bestCycle], isConvex[2], cyclePerimeter[bestCycle], cyclePerimeter[2], cycleCount[bestCycle], cycleCount[2] ) )
		bestCycle = 2;
	return 2 - bestCycle;
}

static int PartitionEdges( int basePlane, int connectingPlane, const SimplePlaneIntersection **pts, int ptsCount, const SimplePlaneIntersection **edges, int edgeCount, int *partition )
{
	const SimplePlaneIntersection *edgeToMove;
	const SimplePlaneIntersection *resultCycle[1024];
	int partitionCount;
	int i;
	int resultCycleCount;
	int j;
	int nextEdgeIndex;

	partitionCount = 1;
	partition[0] = 1;
	while ( partition[partitionCount - 1] < edgeCount )
	{
		nextEdgeIndex = partition[partitionCount - 1];
		for ( i = 0; i < partitionCount; ++i )
		{
			if ( FindCycleBFS( basePlane, pts, ptsCount, edges[partition[i] - 1], edges[nextEdgeIndex], connectingPlane, resultCycle, &resultCycleCount ) )
			{
				if ( i < partitionCount - 1 )
				{
					edgeToMove = edges[nextEdgeIndex];
					memmove( &edges[partition[i] + 1], &edges[partition[i]], sizeof( edges[0] ) * (nextEdgeIndex - partition[i]) );
					edges[partition[i]] = edgeToMove;
				}
				for ( j = i; j < partitionCount; ++j )
					++partition[j];
				break;
			}
		}
		if ( i == partitionCount )
			partition[partitionCount++] = nextEdgeIndex + 1;
	}
	return partitionCount;
}

static int Remove( const SimplePlaneIntersection **pts, int ptsCount, const SimplePlaneIntersection *removePoint )
{
	int ptsIndex;
	for ( ptsIndex = 0; ptsIndex < ptsCount; ++ptsIndex )
	{
		if ( pts[ptsIndex] == removePoint )
			break;
	}
	if ( ptsIndex == ptsCount )
		return ptsCount;
	memmove( &pts[ptsIndex], &pts[ptsIndex + 1], sizeof( pts[0] ) * (ptsCount - ptsIndex - 1) );
	--ptsCount;
	if ( ptsCount < 3 )
		return ptsCount;
	return RemovePtsWithPlanesThatOccurLessThanTwice( pts, ptsCount );
}

static int ReduceToACycle( int basePlane, const SimplePlaneIntersection **pts, int ptsCount )
{
	int partitions[1024];
	int partitionStart;
	int planeCount;
	bool isCycle[2];
	int partitionSize;
	const SimplePlaneIntersection *cycle[2][1024];
	int planeList[1024];
	int partitionCount;
	bool isConvex[2];
	int i;
	int removeIndex;
	int edgeCount;
	int k;
	int cycleCount[2];
	float perimeter[2];
	const SimplePlaneIntersection *points[1024];
	int j;

	ptsCount = RemovePtsWithPlanesThatOccurLessThanTwice( pts, ptsCount );
	if ( ptsCount < 3 )
		return ptsCount;
	planeCount = 0;
	for ( i = 0; i < ptsCount; ++i )
	{
		for ( j = 0; j < 3; ++j )
		{
			if ( basePlane != pts[i]->planeIndex[j] && !IntAlreadyInList( planeList, planeCount, pts[i]->planeIndex[j] ) )
			{
#line 678
				bcassert( planeCount, ARRAY_COUNT( planeList ) );
				planeList[planeCount++] = pts[i]->planeIndex[j];
			}
		}
	}
#line 685
	sanityCheck( planeCount > 2 );
	for ( j = 0; j < planeCount; ++j )
	{
		for ( edgeCount = GetPtsFormedByPlane( planeList[j], pts, ptsCount, points, ARRAY_COUNT( points ) );
		      edgeCount > 2;
		      edgeCount = GetPtsFormedByPlane( planeList[j], pts, ptsCount, points, ARRAY_COUNT( points ) ) )
		{
			partitionCount = PartitionEdges( basePlane, planeList[j], pts, ptsCount, points, edgeCount, partitions );
			partitionStart = 0;
			for ( k = 0; k < partitionCount && k < 2; ++k )
			{
				partitionSize = partitions[k] - partitionStart;
#line 699
				assert( partitionSize > 0 );
				if ( partitionSize == 1 )
				{
					ptsCount = Remove( pts, ptsCount, points[partitionStart] );
					break;
				}
				if ( partitionSize > 2 )
				{
					removeIndex = ChooseEdgeToRemove( basePlane, planeList[j], pts, ptsCount, &points[partitionStart] );
					ptsCount = Remove( pts, ptsCount, points[partitionStart + removeIndex] );
					break;
				}
				partitionStart = partitions[k];
			}
			if ( k == 2 )
			{
#line 720
				assert( partitions[0] == 2 );
				assert( partitions[1] == 4 );
				isCycle[0] = FindCycleBFS( basePlane, pts, ptsCount, points[0], points[1], planeList[j], cycle[0], &cycleCount[0] );
				isCycle[1] = FindCycleBFS( basePlane, pts, ptsCount, points[2], points[3], planeList[j], cycle[1], &cycleCount[1] );
#line 725
				assert( isCycle[0] && isCycle[1] );
				perimeter[0] = CyclePerimiter( cycle[0], cycleCount[0] );
				perimeter[1] = CyclePerimiter( cycle[1], cycleCount[1] );
				isConvex[0] = TestConvexWithoutNearPoints( cycle[0], cycleCount[0] );
				isConvex[1] = TestConvexWithoutNearPoints( cycle[1], cycleCount[1] );
				if ( CycleLess( isConvex[0], isConvex[1], perimeter[0], perimeter[1], cycleCount[0], cycleCount[1] ) )
				{
					ptsCount = Remove( pts, ptsCount, points[0] );
					ptsCount = Remove( pts, ptsCount, points[1] );
				}
				else
				{
					ptsCount = Remove( pts, ptsCount, points[2] );
					ptsCount = Remove( pts, ptsCount, points[3] );
				}
			}
			if ( ptsCount < 3 )
				return ptsCount;
		}
	}
	return ptsCount;
}

static int NumberOfUniquePoints( const SimplePlaneIntersection **pts, int ptsCount )
{
	const SimplePlaneIntersection *uniquePoints[1024];
	int uniquePointCount;
	int uniqueIndex;
	int pointIndex;

#line 763
	assert( pts );
	assert( ptsCount > 2 );
	uniquePointCount = 0;
	for ( pointIndex = 0; pointIndex < ptsCount; ++pointIndex )
	{
		for ( uniqueIndex = 0; uniqueIndex < uniquePointCount; ++uniqueIndex )
		{
			if ( Vec3CompareCustomEpsilon( pts[pointIndex]->xyz, uniquePoints[uniqueIndex]->xyz, 0.01f ) )
				break;
		}
		if ( uniqueIndex == uniquePointCount )
			uniquePoints[uniquePointCount++] = pts[pointIndex];
	}
	return uniquePointCount;
}

adjacencyWinding_t *BuildBrushdAdjacencyWindingForSide(
	const float *sideNormal,
	int basePlaneIndex,
	const SimplePlaneIntersection *InPts,
	int InPtCount,
	adjacencyWinding_t *optionalOutWinding,
	int optionalOutWindingCount )
{
	adjacencyWinding_t *winding;
	int i2;
	float perimeter1;
	float plane[4];
	int ptsCount;
	float windingPoints[1024][3];
	const SimplePlaneIntersection *xyz[1024];
	const SimplePlaneIntersection *cycle[2][1024];
	int i0;
	bool isConvex[2];
	int cycleIndex;
	int cycleCount[2];
	int i1;
	float perimeter2;
	int planeIndex;

	ptsCount = GetPointListAllowDupes( basePlaneIndex, InPts, InPtCount, xyz, 1024 );
	if ( ptsCount < 3 )
		return NULL;
	if ( NumberOfUniquePoints( xyz, ptsCount ) < 3 )
		return NULL;
	ptsCount = ReduceToACycle( basePlaneIndex, xyz, ptsCount );
	if ( ptsCount < 3 )
		return NULL;
	cycleIndex = 0;
	while ( ptsCount )
	{
		--ptsCount;
		cycle[cycleIndex][0] = xyz[ptsCount];
		cycleCount[cycleIndex] = 1;
		planeIndex = SecondPlane( cycle[cycleIndex][0], basePlaneIndex );
		while ( ptsCount )
		{
			const SimplePlaneIntersection *nextPoint = RemoveNextPointFormedByThisPlane( planeIndex, xyz, &xyz[ptsCount] );
			cycle[cycleIndex][cycleCount[cycleIndex]] = nextPoint;
			if ( !nextPoint )
				break;
			planeIndex = ThirdPlane( nextPoint, basePlaneIndex, planeIndex );
			--ptsCount;
			++cycleCount[cycleIndex];
		}
#line 832
		sanityCheck( IsPtFormedByThisPlane( planeIndex, cycle[cycleIndex][0] ) );

		if ( cycleIndex > 0 )
		{
			perimeter1 = CyclePerimiter( cycle[0], cycleCount[0] );
			perimeter2 = CyclePerimiter( cycle[1], cycleCount[1] );
			isConvex[0] = TestConvexWithoutNearPoints( cycle[0], cycleCount[0] );
			isConvex[1] = TestConvexWithoutNearPoints( cycle[1], cycleCount[1] );
			if ( CycleLess( isConvex[0], isConvex[1], perimeter1, perimeter2, cycleCount[0], cycleCount[1] ) )
			{
				memcpy( cycle[0], cycle[1], sizeof( cycle[0][0] ) * cycleCount[1] );
				cycleCount[0] = cycleCount[1];
			}
		}
		else
		{
			cycleIndex = 1;
		}
	}

#line 850
	sanityCheck( cycleCount[0] > 2 );
	winding = NULL;
	if ( optionalOutWinding )
	{
		winding = optionalOutWinding;
		if ( optionalOutWindingCount < cycleCount[0] )
		{
			Com_PrintError( 1, "Brush face has too many edges" );
			return NULL;
		}
	}
	else
	{
		winding = AllocAdjacencyWinding( cycleCount[0] );
	}
#line 873
	assert( winding );
	bool rv = PlaneInCommonExcluding( cycle[0][0], cycle[0][cycleCount[0] - 1], basePlaneIndex, winding->sides );
	sanityCheck( rv );

	Vec3Copy( cycle[0][0]->xyz, windingPoints[0] );

	for ( winding->numsides = 1; winding->numsides < cycleCount[0]; ++winding->numsides )
	{
		winding->sides[winding->numsides] = ThirdPlane( cycle[0][winding->numsides - 1], basePlaneIndex, winding->sides[winding->numsides - 1] );
		Vec3Copy( cycle[0][winding->numsides]->xyz, windingPoints[winding->numsides] );
	}
	sanityCheck( winding->sides[0] == ThirdPlane( cycle[0][cycleCount[0]-1], basePlaneIndex, winding->sides[winding->numsides-1] ) );

	if ( RepresentativeTriangleFromWinding( windingPoints, winding->numsides, sideNormal, &i0, &i1, &i2 ) < 0.001f )
	{
		if ( !optionalOutWinding )
			FreeWinding( winding );
		return NULL;
	}
	PlaneFromPoints( plane, windingPoints[i0], windingPoints[i1], windingPoints[i2] );
	if ( Vec3Dot( plane, sideNormal ) < 0.0 )
		ReverseAdjacencyWinding( winding );
	return winding;
}
