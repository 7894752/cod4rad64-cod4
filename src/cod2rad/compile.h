/*
===========================================================================
cod2rad (Call of Duty 4 tools, 2007) - sample light transport.
===========================================================================
*/
#ifndef COMPILE_H
#define COMPILE_H

#include "lighting.h"
#include "geometry.h"

void AddLightingForBasisDirs( const LightingSampleVars *sampleVars, float lighting[][3] );
void ApplySkyLightingToSampleVars( LightingSampleVars *sampleVars );
void Compile( int threads );
TraceHitResult FindLightingSamplesAndNormalFromPointInDirWithLength( const float point[3], const float direction[3], float length,
																  bool nearest, WeightedSample *samples, int *sampleCount, float hitPoint[3], float normal[3] );
bool FindLightingTransfers( int thread, int primaryLightIndex, const float point[3], const float tangent[3], const float binormal[3],
							const float basis[3][3], float area, float subArea, LightingSubSample *subSample );

#endif
