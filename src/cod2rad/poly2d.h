/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - 2d polygon area walking.
===========================================================================
*/
#ifndef POLY2D_H
#define POLY2D_H

#define MAX_VERTS_PER_POLY	10

typedef void (*AreaCallback)( float area, const float centroid[2], const float coords[][2], int count, void *user, int areaIndex );

float AreaX2AndCentroidFor2dPoly( const vec2_t points[], int count, vec2_t centroid );
void Split2dPolyAlongAxis( const vec2_t coords[], int vertCount, int axis, float split,
						   vec2_t coordsFront[], int *frontCountOut, vec2_t coordsBack[], int *backCountOut );
void ForEach2dArea( vec2_t buffers[][MAX_VERTS_PER_POLY + 4], int count, int columns, int rows,
					float startX, float startY, float stepX, float stepY, AreaCallback callback, void *user );

#endif
