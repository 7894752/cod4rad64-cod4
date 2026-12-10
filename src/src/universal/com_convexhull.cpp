#line 1 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_convexhull.cpp"
#include <math.h>
#include <string.h>
#include "../../common/q_shared.h"
#include "assertive.h"
#include "com_math.h"
#include "com_convexhull.h"


static void Com_SwapHullPoints( unsigned int *pointOrder, unsigned int pointIndex0, unsigned int pointIndex1 )
{
	unsigned int swapCache;

	swapCache = pointOrder[pointIndex0];
	pointOrder[pointIndex0] = pointOrder[pointIndex1];
	pointOrder[pointIndex1] = swapCache;
}

static void Com_InitialHull( const float (*points)[2], unsigned int *pointOrder, unsigned int pointCount, unsigned int *hullOrder )
{
	unsigned int minIndex;
	unsigned int maxIndex;
	unsigned int pointIndex;

	maxIndex = minIndex = 0;
	pointOrder[0] = 0;
	for ( pointIndex = 1; pointIndex < pointCount; ++pointIndex )
	{
		pointOrder[pointIndex] = pointIndex;
		if ( points[maxIndex][1] <= points[pointIndex][1] )
			maxIndex = pointIndex;
		else if ( points[minIndex][1] > points[pointIndex][1] )
			minIndex = pointIndex;
	}
#line 36
	sanityCheck( minIndex != maxIndex );
	hullOrder[0] = minIndex;
	hullOrder[1] = maxIndex;
	if ( minIndex > maxIndex )
	{
		Com_SwapHullPoints( pointOrder, minIndex, pointCount - 1 );
		Com_SwapHullPoints( pointOrder, maxIndex, pointCount - 2 );
	}
	else
	{
		Com_SwapHullPoints( pointOrder, maxIndex, pointCount - 1 );
		Com_SwapHullPoints( pointOrder, minIndex, pointCount - 2 );
	}
}

static unsigned int Com_AddPointToHull( const unsigned int pointIndex, unsigned int newIndex, unsigned int *hullOrder, unsigned int hullPointCount )
{
#line 59
	rangeassert( newIndex, 0, hullPointCount );
	memmove( &hullOrder[newIndex + 1], &hullOrder[newIndex], sizeof( hullOrder[0] ) * (hullPointCount - newIndex) );
	hullOrder[newIndex] = pointIndex;
	return hullPointCount + 1;
}

static unsigned int Com_RecursivelyGrowHull( const float (*points)[2], unsigned int *pointOrder, unsigned int pointCount, unsigned int firstIndex, unsigned int secondIndex, unsigned int *hullOrder, unsigned int hullPointCount )
{
	float edgeEq[3];
	float dist;
	int topIndex;
	int botIndex;
	int frontIndex;
	float frontDist;

#line 77
	assert( pointCount > 0 );
	assert( secondIndex == firstIndex + 1 || (firstIndex == hullPointCount - 1 && secondIndex == 0) );
	edgeEq[0] = points[hullOrder[firstIndex]][1] - points[hullOrder[secondIndex]][1];
	edgeEq[1] = points[hullOrder[secondIndex]][0] - points[hullOrder[firstIndex]][0];
	Vec2Normalize( edgeEq );
	edgeEq[2] = Vec2Dot( edgeEq, points[hullOrder[firstIndex]] );

	botIndex = 0;
	topIndex = pointCount - 1;
	frontIndex = -1;
	frontDist = EQUAL_EPSILON;
	while ( botIndex <= topIndex )
	{
		while ( 1 )
		{
			dist = Vec2Dot( edgeEq, points[pointOrder[botIndex]] ) - edgeEq[2];
			if ( dist <= 0.0f )
				break;
			if ( dist > frontDist )
			{
				frontDist = dist;
				frontIndex = botIndex;
			}
			if ( ++botIndex > topIndex )
				goto done_splitting;
		}
#line 104
		sanityCheck( botIndex <= topIndex );
		while ( 1 )
		{
			dist = Vec2Dot( edgeEq, points[pointOrder[topIndex]] ) - edgeEq[2];
			if ( dist > 0.0f )
			{
				if ( dist > frontDist )
				{
					frontDist = dist;
					frontIndex = botIndex;
				}
				break;
			}
			if ( botIndex > --topIndex )
				goto done_splitting;
		}
#line 122
		sanityCheck( botIndex < topIndex );
		Com_SwapHullPoints( pointOrder, botIndex, topIndex );
		++botIndex;
		--topIndex;
	}
done_splitting:
#line 130
	sanityCheck( topIndex == botIndex - 1 );
	sanityCheck( frontIndex <= topIndex );
	if ( frontIndex < 0 )
		return hullPointCount;

	Com_SwapHullPoints( pointOrder, frontIndex, topIndex );
	hullPointCount = Com_AddPointToHull( pointOrder[topIndex], firstIndex + 1, hullOrder, hullPointCount );
	if ( !topIndex )
		return hullPointCount;
	if ( secondIndex )
		secondIndex = firstIndex + 2;
	hullPointCount = Com_RecursivelyGrowHull( points, pointOrder, topIndex, firstIndex + 1, secondIndex, hullOrder, hullPointCount );
	hullPointCount = Com_RecursivelyGrowHull( points, pointOrder, topIndex, firstIndex, firstIndex + 1, hullOrder, hullPointCount );
	return hullPointCount;
}

static unsigned int Com_GrowInitialHull( const float (*points)[2], unsigned int *pointOrder, unsigned int pointCount, unsigned int *hullOrder )
{
	float edgeEq[3];
	float dist;
	int botIndex;
	int topIndex;
	int frontIndex;
	float backDist;
	int backIndex;
	float frontDist;
	unsigned int hullPointCount;

#line 168
	assert( pointCount >= 1 );
	edgeEq[0] = points[hullOrder[1]][1] - points[hullOrder[0]][1];
	edgeEq[1] = points[hullOrder[0]][0] - points[hullOrder[1]][0];
	Vec2Normalize( edgeEq );
	edgeEq[2] = Vec2Dot( edgeEq, points[hullOrder[0]] );

	botIndex = 0;
	topIndex = pointCount - 1;
	frontDist = EQUAL_EPSILON;
	frontIndex = -1;
	backDist = -EQUAL_EPSILON;
	backIndex = -1;
	while ( botIndex <= topIndex )
	{
		while ( 1 )
		{
			dist = Vec2Dot( edgeEq, points[pointOrder[botIndex]] ) - edgeEq[2];
			if ( dist < 0.0f )
			{
				if ( dist < backDist )
				{
					backDist = dist;
					backIndex = botIndex;
				}
				break;
			}
			if ( dist > frontDist )
			{
				frontDist = dist;
				frontIndex = botIndex;
			}
			if ( ++botIndex > topIndex )
				goto done_splitting;
		}
#line 204
		sanityCheck( botIndex <= topIndex );
		while ( 1 )
		{
			dist = Vec2Dot( edgeEq, points[pointOrder[topIndex]] ) - edgeEq[2];
			if ( dist > 0.0f )
			{
				if ( dist > frontDist )
				{
					frontDist = dist;
					frontIndex = botIndex;
				}
				break;
			}
			if ( dist < backDist )
			{
				backDist = dist;
				backIndex = topIndex;
			}
			if ( botIndex > --topIndex )
				goto done_splitting;
		}
#line 227
		sanityCheck( botIndex < topIndex );
		Com_SwapHullPoints( pointOrder, botIndex, topIndex );
		if ( backIndex == botIndex )
			backIndex = topIndex;
		++botIndex;
		--topIndex;
	}
done_splitting:
#line 237
	sanityCheck( topIndex == botIndex - 1 );
	if ( frontIndex < 0 && backIndex < 0 )
		return 0;

	hullPointCount = 2;
	if ( frontIndex >= 0 )
	{
#line 245
		sanityCheck( frontIndex <= topIndex );
		Com_SwapHullPoints( pointOrder, frontIndex, topIndex );
		hullPointCount = Com_AddPointToHull( pointOrder[topIndex], 2, hullOrder, hullPointCount );
		if ( topIndex > 0 )
		{
			hullPointCount = Com_RecursivelyGrowHull( points, pointOrder, topIndex, 2, 0, hullOrder, hullPointCount );
			hullPointCount = Com_RecursivelyGrowHull( points, pointOrder, topIndex, 1, 2, hullOrder, hullPointCount );
		}
	}
	if ( backIndex >= 0 )
	{
#line 259
		sanityCheck( backIndex >= botIndex );
		Com_SwapHullPoints( pointOrder, backIndex, botIndex );
		hullPointCount = Com_AddPointToHull( pointOrder[botIndex], 1, hullOrder, hullPointCount );
		if ( pointCount - (botIndex + 1) )
		{
			hullPointCount = Com_RecursivelyGrowHull( points, &pointOrder[botIndex + 1], pointCount - (botIndex + 1), 1, 2, hullOrder, hullPointCount );
			hullPointCount = Com_RecursivelyGrowHull( points, &pointOrder[botIndex + 1], pointCount - (botIndex + 1), 0, 1, hullOrder, hullPointCount );
		}
	}
	return hullPointCount;
}

static void Com_TranslatePoints( float (*points)[2], unsigned int pointCount, float *offset )
{
	unsigned int pointIdx;

	for ( pointIdx = 0; pointIdx < pointCount; ++pointIdx )
	{
		points[pointIdx][0] += offset[0];
		points[pointIdx][1] += offset[1];
	}
}

unsigned int Com_ConvexHull( float (*points)[2], unsigned int pointCount, float (*hull)[2] )
{
	unsigned int hullOrder[64];
	float offset[2];
	unsigned int pointOrder[64];
	unsigned int hullPointIndex;
	unsigned int hullPointCount;

#line 296
	rangeassert( pointCount, 3, ARRAY_COUNT( pointOrder ) );
#line 298
	assert( hull != points );
	assert( hull >= points + pointCount || points >= hull + pointCount );
	offset[0] = -points[0][0];
	offset[1] = -points[0][1];
	Com_TranslatePoints( points, pointCount, offset );
	Com_InitialHull( points, pointOrder, pointCount, hullOrder );
	hullPointCount = Com_GrowInitialHull( points, pointOrder, pointCount - 2, hullOrder );
	for ( hullPointIndex = 0; hullPointIndex < hullPointCount; ++hullPointIndex )
		Vec2Sub( points[hullOrder[hullPointIndex]], offset, hull[hullPointIndex] );
	return hullPointCount;
}

unsigned int Com_ConvexHullOrder( float (*points)[2], unsigned int *pointOrder, unsigned int pointCount, unsigned int *hullOrder )
{
	float offset[2];

	offset[0] = -ceilf( points[0][0] );
	offset[1] = -ceilf( points[0][1] );
	Com_TranslatePoints( points, pointCount, offset );
	Com_InitialHull( points, pointOrder, pointCount, hullOrder );
	return Com_GrowInitialHull( points, pointOrder, pointCount - 2, hullOrder );
}
