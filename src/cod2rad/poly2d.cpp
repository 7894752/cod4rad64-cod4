/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - 2d polygon area walking.
===========================================================================
*/
#include "cmdline.h"
#include "../src/universal/com_math.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/assertive.h"
#include "poly2d.h"

/*
=============
SwapInt
=============
*/
/* Dead-code reconstruction (not original source): SwapInt. The shipped binary contains an unreferenced
   copy of this function; its original name is not known. */
#line 17
static void SwapInt( int *a, int *b )
{
	int swap;

	swap = *a;
	*a = *b;
	*b = swap;
}

/*
=============
AreaX2AndCentroidFor2dPoly
=============
*/
float AreaX2AndCentroidFor2dPoly( const vec2_t points[], int count, vec2_t centroid )
{
	int i;
	double area;
	double area0;
	double area1;
	double moment[2];
	double deltaArea;
	double deltaMoment0;

	i = count - 1;
	area0 = (double)points[0][0] * ( (double)points[i][1] - points[1][1] );
	area1 = (double)points[i][0] * ( (double)points[i - 1][1] - points[0][1] );
	area = area0 + area1;
	moment[0] = (double)points[0][1] * ( (double)points[1][0] - points[i][0] ) * ( (double)points[1][0] + points[0][0] + points[i][0] );
	moment[0] += (double)points[i][1] * ( (double)points[0][0] - points[i - 1][0] ) * ( (double)points[0][0] + points[i][0] + points[i - 1][0] );
	moment[1] = (double)points[i][0] * ( (double)points[i - 1][1] - points[0][1] ) * ( (double)points[i][1] + points[0][1] + points[i - 1][1] );
	moment[1] += (double)points[0][0] * ( (double)points[i][1] - points[1][1] ) * ( (double)points[1][1] + points[0][1] + points[i][1] );
	for ( i = 1; i < count - 1; i++ )
	{
		deltaArea = (double)points[i][0] * ( (double)points[i - 1][1] - points[i + 1][1] );
		area += deltaArea;
		deltaMoment0 = ( (double)points[i][1] * ( (double)points[i + 1][0] - points[i - 1][0] ) ) * ( ( (double)points[i + 1][0] + points[i][0] ) + points[i - 1][0] );
		moment[0] += deltaMoment0;
		moment[1] += (double)points[i][0] * ( (double)points[i - 1][1] - points[i + 1][1] ) * ( (double)points[i + 1][1] + points[i][1] + points[i - 1][1] );
	}
	centroid[0] = (float)( moment[0] / ( area * 3.0 ) );
	centroid[1] = (float)( moment[1] / ( area * 3.0 ) );
	return (float)area;
}

#line 59 "C:\\trees\\cod3\\cod3src\\common\\poly2d.cpp"
/*
=============
Split2dPolyAlongAxis
=============
*/
void Split2dPolyAlongAxis( const vec2_t coords[], int vertCount, int axis, float split,
						   vec2_t coordsFront[], int *frontCountOut, vec2_t coordsBack[], int *backCountOut )
{
	int i;
	int j;
	int sides[MAX_VERTS_PER_POLY];
	int numFrontVertices;
	int numBackVertices;
	float frontDist;
	float backDist;
	float fraction;
	vec2_t mid;

	iassert( coords );
	iassert( vertCount >= 3 && vertCount <= MAX_VERTS_PER_POLY );
	iassert( axis == 0 || axis == 1 );
	iassert( coordsFront );
	iassert( frontCountOut );
	iassert( coordsBack );
	iassert( backCountOut );

	iassert( coords != coordsFront );
	iassert( coords != coordsBack );
	iassert( coordsFront != coordsBack );

	*frontCountOut = 0;
	*backCountOut = 0;
	numFrontVertices = 0;
	numBackVertices = 0;
	frontDist = split + EQUAL_EPSILON;
	backDist = split - EQUAL_EPSILON;
	for ( i = 0; i < vertCount; i++ )
	{
		sides[i] = SIDE_ON;
		if ( coords[i][axis] > frontDist )
		{
			sides[i] = SIDE_FRONT;
			numFrontVertices++;
		}
		else if ( coords[i][axis] < backDist )
		{
			sides[i] = SIDE_BACK;
			numBackVertices++;
		}
	}

	if ( !numBackVertices )
	{
		memcpy( coordsFront, coords, vertCount * sizeof( vec2_t ) );
		*frontCountOut = vertCount;
		return;
	}
	if ( !numFrontVertices )
	{
		memcpy( coordsBack, coords, vertCount * sizeof( vec2_t ) );
		*backCountOut = vertCount;
		return;
	}

	i = vertCount - 1;
	for ( j = 0; j < vertCount; i = j, j++ )
	{
		if ( sides[i] == SIDE_ON )
		{
			Vec2Copy( coords[i], coordsFront[*frontCountOut] );
			( *frontCountOut )++;
			Vec2Copy( coords[i], coordsBack[*backCountOut] );
			( *backCountOut )++;
			continue;
		}
		if ( sides[i] == SIDE_FRONT )
		{
			Vec2Copy( coords[i], coordsFront[*frontCountOut] );
			( *frontCountOut )++;
		}
		else if ( sides[i] == SIDE_BACK )
		{
			Vec2Copy( coords[i], coordsBack[*backCountOut] );
			( *backCountOut )++;
		}
		if ( sides[j] == SIDE_ON || sides[j] == sides[i] )
			continue;
		fraction = ( coords[i][axis] - split ) / ( coords[i][axis] - coords[j][axis] );
		mid[1 - axis] = coords[i][1 - axis] + fraction * ( coords[j][1 - axis] - coords[i][1 - axis] );
		mid[axis] = split;
		Vec2Copy( mid, coordsFront[*frontCountOut] );
		( *frontCountOut )++;
		Vec2Copy( mid, coordsBack[*backCountOut] );
		( *backCountOut )++;
	}

	if ( *frontCountOut > MAX_VERTS_PER_POLY || *backCountOut > MAX_VERTS_PER_POLY )
		Error( "MAX_VERTS_PER_POLY exceeded on 2d poly\n" );
}

/*
=============
ForEach2dArea
=============
*/
void ForEach2dArea( vec2_t buffers[][MAX_VERTS_PER_POLY + 4], int count, int columns, int rows,
					float startX, float startY, float stepX, float stepY, AreaCallback callback, void *user )
{
	float minimumArea;
	float minimumCentroidArea;
	int src;
	int areaIndex;
	int remainingVertices;
	int rowPolygon;
	int cellIndex;
	int swapIndex;
	int row;
	int column;
	int rowCount;
	int remainderCount;
	int cellCount;
	int vertex;
	float xCoord;
	float yCoord;
	float area;
	double inverseCount;
	vec2_t centroid;

	minimumArea = 2.0f * EQUAL_EPSILON * EQUAL_EPSILON * stepX * stepY;
	minimumCentroidArea = 0.5f * stepX * stepY;
	src = 0;
	remainingVertices = count;
	rowPolygon = 1;
	cellIndex = 2;
	swapIndex = 3;
	areaIndex = 0;
	yCoord = startY;
	for ( row = 0; row < rows && remainingVertices; row++ )
	{
		if ( row == rows - 1 )
		{
			rowPolygon = src;
			rowCount = remainingVertices;
		}
		else
		{
			yCoord += stepY;
			Split2dPolyAlongAxis( buffers[src], remainingVertices, 1, yCoord,
								  buffers[swapIndex], &remainderCount, buffers[rowPolygon], &rowCount );
			SwapInt( &src, &swapIndex );
			remainingVertices = remainderCount;
		}
		xCoord = startX;
		for ( column = 0; column < columns && rowCount; column++ )
		{
			if ( column == columns - 1 )
			{
				SwapInt( &rowPolygon, &cellIndex );
				cellCount = rowCount;
			}
			else
			{
				xCoord += stepX;
				Split2dPolyAlongAxis( buffers[rowPolygon], rowCount, 0, xCoord,
									  buffers[swapIndex], &remainderCount, buffers[cellIndex], &cellCount );
				SwapInt( &rowPolygon, &swapIndex );
				rowCount = remainderCount;
			}
			if ( cellCount < 3 )
				continue;
			area = (float)fabs( AreaX2AndCentroidFor2dPoly( buffers[cellIndex], cellCount, centroid ) );
			if ( area < minimumArea )
				continue;
			if ( area < minimumCentroidArea )
			{
				centroid[0] = 0.0f;
				centroid[1] = 0.0f;
				for ( vertex = 0; vertex < cellCount; vertex++ )
				{
					Vec2Add( centroid, buffers[cellIndex][vertex], centroid );
				}
				inverseCount = 1.0f / cellCount;
				Vec2Scale( centroid, inverseCount, centroid );
			}
			callback( area, centroid, buffers[cellIndex], cellCount, user, areaIndex );
			++areaIndex;
		}
	}
}
