#ifndef __BRUSH_EDGES_H__
#define __BRUSH_EDGES_H__

struct adjacencyWinding_t
{
	int numsides;
	int sides[12];
};

struct SimplePlaneIntersection
{
	float xyz[3];
	int planeIndex[3];
};

void FreeWinding( adjacencyWinding_t *w );
adjacencyWinding_t *ReallocAdjacencyWinding( adjacencyWinding_t *w );
adjacencyWinding_t *BuildBrushdAdjacencyWindingForSide(
	const float *sideNormal,
	int basePlaneIndex,
	const SimplePlaneIntersection *InPts,
	int InPtCount,
	adjacencyWinding_t *optionalOutWinding,
	int optionalOutWindingCount );

#endif
