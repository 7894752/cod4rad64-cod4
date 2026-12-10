/* Light grid sampling interfaces. */
#ifndef LIGHTGRID_H
#define LIGHTGRID_H
void AddStaticModelLightGridSample( const float origin[3] );
bool IsWorldSpacePointInLightGrid( const float point[3] );
void CalculateLightGrid( int threads );
#endif
