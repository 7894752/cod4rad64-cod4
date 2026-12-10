#ifndef __COM_CONVEXHULL_H__
#define __COM_CONVEXHULL_H__

unsigned int Com_ConvexHull( float (*points)[2], unsigned int pointCount, float (*hull)[2] );
unsigned int Com_ConvexHullOrder( float (*points)[2], unsigned int *pointOrder, unsigned int pointCount, unsigned int *hullOrder );

#endif
