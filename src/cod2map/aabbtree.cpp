extern "C" {
#include "../common/cmdlib.h"
#include "../common/mathlib.h"
}
#include "../src/universal/com_math.h"
#include "../common/q_round.h"
#include "../src/universal/assertive.h"
#include "aabbtree.h"
#include <float.h>
#include <limits.h>

// Generic AABB tree builder.

static int		aabbTreeCount;
static float	*g_aabbSplitMins;
static float	*g_aabbSplitMaxs;
static float	*g_aabbSplitPoints;

static int compare_floats( const void *a, const void *b );
static int PickAabbSplitPlane( float ( *mins )[3], float ( *maxs )[3], int *indices, int count, int *splitAxis, float *splitDistance );
static float AddedVolume( const float addedmins[3], const float addedmaxs[3], const float mins[3], const float maxs[3] );
static int SplitAabbTree( int count, const GenericAabbTreeOptions *options, int *remap, int *midStart, int *lastStart );
static GenericAabbTree *AllocAabbTreeNode( const GenericAabbTreeOptions *options );
static void CreateAabbSubTrees( GenericAabbTree *parent, const GenericAabbTreeOptions *options, int *indices, int first, int count );
static void BuildAabbTree_r( GenericAabbTree *tree, const GenericAabbTreeOptions *options, int *indices );

/*
=============
compare_floats
=============
*/
static int compare_floats( const void *a, const void *b )
{
	float	delta;

	delta = *(const float *)a - *(const float *)b;
	if ( delta < 0 )
		return -1;
	if ( delta > 0 )
		return 1;
	return 0;
}

/*
=============
PickAabbSplitPlane
=============
*/
#line 62 "C:\\trees\\cod3\\cod3src\\src\\universal\\aabbtree.cpp"
static int PickAabbSplitPlane( float ( *mins )[3], float ( *maxs )[3], int *indices, int count, int *splitAxis, float *splitDistance )
{
	float	totalMin[3];
	float	totalMax[3];
	int		axisWeights[3];
	int		item;
	int		shortest;
	int		axis;
	int		bestScore;
	int		limitCount;
	int		pointCount;
	int		sideBackCount;
	int		sideFrontCount;
	int		sideSplitCount;
	int		sideOnCount;
	int		minIndex;
	int		maxIndex;
	int		pointIndex;
	int		entering;
	int		oldOn;
	float	next;
	float	distance;
	int		score;

	ClearBounds( totalMin, totalMax );
	for ( item = 0; item < count; item++ )
		ExpandBounds( mins[indices[item]], maxs[indices[item]], totalMin, totalMax );
	shortest = 0;
	if ( totalMax[1] - totalMin[1] < totalMax[0] - totalMin[0] )
		shortest = 1;
	if ( totalMax[2] - totalMin[2] < totalMax[shortest] - totalMin[shortest] )
		shortest = 2;
	for ( axis = 0; axis < 3; axis++ )
		axisWeights[axis] = CeilToInt( ( totalMax[axis] - totalMin[axis] + 1.0f ) * 10.0f / ( totalMax[shortest] - totalMin[shortest] + 1.0f ) );
	bestScore = INT_MIN;
	for ( axis = 0; axis < 3; axis++ )
	{
		limitCount = 0;
		pointCount = 0;
		for ( item = 0; item < count; item++ )
		{
			if ( mins[indices[item]][axis] == maxs[indices[item]][axis] )
			{
				g_aabbSplitPoints[pointCount++] = mins[indices[item]][axis];
			}
			else
			{
				g_aabbSplitMins[limitCount] = mins[indices[item]][axis];
				g_aabbSplitMaxs[limitCount] = maxs[indices[item]][axis];
				limitCount++;
			}
		}
		qsort( g_aabbSplitMins, limitCount, sizeof( float ), compare_floats );
		qsort( g_aabbSplitMaxs, limitCount, sizeof( float ), compare_floats );
		qsort( g_aabbSplitPoints, pointCount, sizeof( float ), compare_floats );
		sideFrontCount = 0;
		sideBackCount = count;
		sideSplitCount = 0;
		sideOnCount = 0;
		minIndex = 0;
		maxIndex = 0;
		pointIndex = 0;
		entering = 0;
		oldOn = 0;
		next = I_fmin( g_aabbSplitMins[0], g_aabbSplitPoints[0] );
		while ( next < FLT_MAX )
		{
			distance = next;
			next = FLT_MAX;
			sideSplitCount += entering;
			sideBackCount -= entering;
			entering = 0;
			while ( minIndex < limitCount && g_aabbSplitMins[minIndex] == distance )
			{
				entering++;
				minIndex++;
			}
			if ( minIndex < limitCount && g_aabbSplitMins[minIndex] < next )
				next = g_aabbSplitMins[minIndex];
			while ( maxIndex < limitCount && g_aabbSplitMaxs[maxIndex] == distance )
			{
				sideFrontCount++;
				sideSplitCount--;
				maxIndex++;
			}
			if ( maxIndex < limitCount && g_aabbSplitMaxs[maxIndex] < next )
				next = g_aabbSplitMaxs[maxIndex];
			sideFrontCount += oldOn;
			sideOnCount -= oldOn;
			oldOn = 0;
			while ( pointIndex < pointCount && g_aabbSplitPoints[pointIndex] == distance )
			{
				oldOn++;
				pointIndex++;
			}
			sideOnCount += oldOn;
			sideBackCount -= oldOn;
			if ( pointIndex < pointCount && g_aabbSplitPoints[pointIndex] < next )
				next = g_aabbSplitPoints[pointIndex];
			assert( sideFrontCount + sideBackCount + sideSplitCount + sideOnCount == count );
			assert( sideFrontCount >= 0 );
			assert( sideBackCount >= 0 );
			assert( sideSplitCount >= 0 );
			assert( sideOnCount >= 0 );
			if ( sideFrontCount > 1 && sideBackCount > 1 )
			{
				score = axisWeights[axis] - 4 * sideSplitCount - sideOnCount + count - abs( sideFrontCount - sideBackCount );
				if ( sideOnCount == 0 && sideSplitCount == 0 && entering == 0 )
					score += FastRound( next - distance );
				if ( score > bestScore )
				{
					bestScore = score;
					*splitAxis = axis;
					if ( sideOnCount == 0 && sideSplitCount == 0 && entering == 0 )
						*splitDistance = ( distance + next ) * 0.5f;
					else
						*splitDistance = distance;
				}
			}
		}
	}
	return bestScore != INT_MIN;
}

/*
=============
AddedVolume
=============
*/
static float AddedVolume( const float addedmins[3], const float addedmaxs[3], const float mins[3], const float maxs[3] )
{
	float	expandedMins[3];
	float	expandedMaxs[3];
	float	expandedVolume;
	float	baseVolume;

	Vec3Copy( mins, expandedMins );
	Vec3Copy( maxs, expandedMaxs );
	ExpandBounds( addedmins, addedmaxs, expandedMins, expandedMaxs );
	expandedVolume = ( expandedMaxs[0] - expandedMins[0] ) * ( expandedMaxs[1] - expandedMins[1] ) * ( expandedMaxs[2] - expandedMins[2] );
	baseVolume = ( maxs[0] - mins[0] ) * ( maxs[1] - mins[1] ) * ( maxs[2] - mins[2] );
	return expandedVolume - baseVolume;
}

/*
=============
SplitAabbTree
=============
*/
static int SplitAabbTree( int count, const GenericAabbTreeOptions *options, int *remap, int *midStart, int *lastStart )
{
	float	( *mins )[3];
	float	( *maxs )[3];
	int		splitAxis;
	float	splitDist;
	float	bounds[2][2][3];
	int		bot, top, mid;
	int		swapCache;

	mins = options->mins;
	maxs = options->maxs;
	if ( !PickAabbSplitPlane( mins, maxs, remap, count, &splitAxis, &splitDist ) )
		return 0;

	ClearBounds( bounds[0][0], bounds[0][1] );
	ClearBounds( bounds[1][0], bounds[1][1] );

	bot = 0;
	top = count - 1;
	while ( bot <= top )
	{
		while ( bot <= top && maxs[remap[bot]][splitAxis] <= splitDist && mins[remap[bot]][splitAxis] < splitDist )
		{
			ExpandBounds( mins[remap[bot]], maxs[remap[bot]], bounds[0][0], bounds[0][1] );
			bot++;
		}
		while ( bot <= top && mins[remap[top]][splitAxis] >= splitDist && maxs[remap[top]][splitAxis] > splitDist )
		{
			ExpandBounds( mins[remap[top]], maxs[remap[top]], bounds[1][0], bounds[1][1] );
			top--;
		}
		if ( bot > top )
			break;
		if ( ( mins[remap[bot]][splitAxis] >= splitDist && maxs[remap[bot]][splitAxis] > splitDist )
			|| ( maxs[remap[top]][splitAxis] <= splitDist && mins[remap[top]][splitAxis] < splitDist ) )
		{
			swapCache = remap[bot];
			remap[bot] = remap[top];
			remap[top] = swapCache;
			continue;
		}
		for ( mid = bot; mid < top; mid++ )
		{
			if ( mins[remap[mid]][splitAxis] >= splitDist && maxs[remap[mid]][splitAxis] > splitDist )
			{
				swapCache = remap[mid];
				remap[mid] = remap[top];
				remap[top] = swapCache;
				break;
			}
			else if ( maxs[remap[mid]][splitAxis] <= splitDist && mins[remap[mid]][splitAxis] < splitDist )
			{
				swapCache = remap[mid];
				remap[mid] = remap[bot];
				remap[bot] = swapCache;
				break;
			}
		}
		if ( mid == top )
			break;
	}

	if ( bot <= top )
	{
		if ( bot < options->minItemsPerLeaf || top - bot + 1 < options->minItemsPerLeaf || count - top - 1 < options->minItemsPerLeaf )
		{
			while ( bot <= top )
			{
				while ( bot <= top
					&& AddedVolume( mins[remap[bot]], maxs[remap[bot]], bounds[0][0], bounds[0][1] )
						<= AddedVolume( mins[remap[bot]], maxs[remap[bot]], bounds[1][0], bounds[1][1] ) )
				{
					ExpandBounds( mins[remap[bot]], maxs[remap[bot]], bounds[0][0], bounds[0][1] );
					bot++;
				}
				while ( bot <= top
					&& AddedVolume( mins[remap[top]], maxs[remap[top]], bounds[1][0], bounds[1][1] )
						<= AddedVolume( mins[remap[top]], maxs[remap[top]], bounds[0][0], bounds[0][1] ) )
				{
					ExpandBounds( mins[remap[top]], maxs[remap[top]], bounds[1][0], bounds[1][1] );
					top--;
				}
				if ( bot < top )
				{
					swapCache = remap[bot];
					remap[bot] = remap[top];
					remap[top] = swapCache;
					bot++;
					top--;
				}
				else if ( bot == top )
				{
					if ( bot + bot < count )
						bot++;
					else
						top--;
				}
			}
		}
	}

	if ( !bot || bot == count )
		return 0;

	*midStart = bot;
	*lastStart = top + 1;
	return 1;
}

/*
=============
AllocAabbTreeNode
=============
*/
static GenericAabbTree *AllocAabbTreeNode( const GenericAabbTreeOptions *options )
{
	if ( aabbTreeCount == options->maxNodes )
		Error( "More than %i AABB nodes needed\n", options->maxNodes );
	aabbTreeCount++;
	return &options->nodes[aabbTreeCount - 1];
}

/*
=============
CreateAabbSubTrees
=============
*/
static void CreateAabbSubTrees( GenericAabbTree *parent, const GenericAabbTreeOptions *options, int *indices, int first, int count )
{
	int				midStart;
	int				lastStart;
	GenericAabbTree	*child;

	if ( count > options->maxLeafItems && SplitAabbTree( count, options, indices + first, &midStart, &lastStart ) )
	{
		child = AllocAabbTreeNode( options );
		child->firstItem = parent->firstItem + first;
		child->itemCount = midStart;
		if ( midStart < lastStart )
		{
			child = AllocAabbTreeNode( options );
			child->firstItem = parent->firstItem + first + midStart;
			child->itemCount = lastStart - midStart;
		}
		child = AllocAabbTreeNode( options );
		child->firstItem = parent->firstItem + first + lastStart;
		child->itemCount = count - lastStart;
	}
	else
	{
		child = AllocAabbTreeNode( options );
		child->firstItem = parent->firstItem + first;
		child->itemCount = count;
	}
}

/*
=============
BuildAabbTree_r
=============
*/
#line 385 "C:\\trees\\cod3\\cod3src\\src\\universal\\aabbtree.cpp"
static void BuildAabbTree_r( GenericAabbTree *tree, const GenericAabbTreeOptions *options, int *indices )
{
	int				left, right;
	GenericAabbTree	*children;
	int				child;

	assert( tree->itemCount );

	tree->firstChild = aabbTreeCount;
	tree->childCount = 0;

	if ( tree->itemCount <= options->maxLeafItems )
		return;

	if ( !SplitAabbTree( tree->itemCount, options, indices, &left, &right ) )
		return;

	children = &options->nodes[aabbTreeCount];
	sanityCheck( tree->firstChild == aabbTreeCount );
	CreateAabbSubTrees( tree, options, indices, 0, left );
	if ( left < right )
		CreateAabbSubTrees( tree, options, indices, left, right - left );
	CreateAabbSubTrees( tree, options, indices, right, tree->itemCount - right );
	tree->childCount = aabbTreeCount - tree->firstChild;
	for ( child = 0; child < tree->childCount; child++ )
		BuildAabbTree_r( &children[child], options, indices + children[child].firstItem - tree->firstItem );
}

/*
=============
BuildAabbTree
=============
*/
int BuildAabbTree( const GenericAabbTreeOptions *options )
{
	struct
	{
		int		indices[0x1000];
		float	minLimits[0x1000];
		float	maxLimits[0x1000];
		float	pointLimits[0x1000];
	} scratch;
	int		*indices;
	int		item;
	unsigned char	*items;
	float	( *bounds )[3];

	if ( (unsigned)options->itemCount <= ARRAY_COUNT( scratch.indices ) )
	{
		indices = scratch.indices;
		g_aabbSplitMins = scratch.minLimits;
		g_aabbSplitMaxs = scratch.maxLimits;
		g_aabbSplitPoints = scratch.pointLimits;
	}
	else
	{
		indices = new int[options->itemCount];
		g_aabbSplitMins = new float[options->itemCount];
		g_aabbSplitMaxs = new float[options->itemCount];
		g_aabbSplitPoints = new float[options->itemCount];
	}
	for ( item = 0; item < options->itemCount; item++ )
		indices[item] = item;
	options->nodes[0].firstItem = 0;
	options->nodes[0].itemCount = options->itemCount;
	aabbTreeCount = 1;
	BuildAabbTree_r( options->nodes, options, indices );
	items = new unsigned char[options->itemSize * options->itemCount];
	memcpy( items, options->items, options->itemSize * options->itemCount );
	for ( item = 0; item < options->itemCount; item++ )
		memcpy( (unsigned char *)options->items + item * options->itemSize, items + indices[item] * options->itemSize, options->itemSize );
	delete[] items;
	if ( options->reorderBounds )
	{
		bounds = new float[options->itemCount][3];
		memcpy( bounds, options->mins, options->itemCount * sizeof( *bounds ) );
		for ( item = 0; item < options->itemCount; item++ )
			Vec3Copy( bounds[indices[item]], options->mins[item] );
		memcpy( bounds, options->maxs, options->itemCount * sizeof( *bounds ) );
		for ( item = 0; item < options->itemCount; item++ )
			Vec3Copy( bounds[indices[item]], options->maxs[item] );
		delete[] bounds;
	}
	if ( indices != scratch.indices )
	{
		delete[] indices;
		delete[] g_aabbSplitMins;
		delete[] g_aabbSplitMaxs;
		delete[] g_aabbSplitPoints;
	}
	return aabbTreeCount;
}
