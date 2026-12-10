/* Lightmap samples, directional lighting, and their transport interfaces. */
#ifndef LIGHTING_H
#define LIGHTING_H

#define LIGHTMAP_NONE           31
#define LMAP_WIDTH_SECONDARY    512
#define LMAP_HEIGHT_SECONDARY   512
#define LMAP_WIDTH_PRIMARY      1024
#define LMAP_HEIGHT_PRIMARY     1024
#define LMAP_WIDTH_MIN          ((LMAP_WIDTH_PRIMARY < LMAP_WIDTH_SECONDARY) ? LMAP_WIDTH_PRIMARY : LMAP_WIDTH_SECONDARY)
#define LMAP_HEIGHT_MIN          ((LMAP_HEIGHT_PRIMARY < LMAP_HEIGHT_SECONDARY) ? LMAP_HEIGHT_PRIMARY : LMAP_HEIGHT_SECONDARY)
#define LMAP_WIDTH_MAX          ((LMAP_WIDTH_PRIMARY > LMAP_WIDTH_SECONDARY) ? LMAP_WIDTH_PRIMARY : LMAP_WIDTH_SECONDARY)
#define LMAP_HEIGHT_MAX          ((LMAP_HEIGHT_PRIMARY > LMAP_HEIGHT_SECONDARY) ? LMAP_HEIGHT_PRIMARY : LMAP_HEIGHT_SECONDARY)
#define LIGHTING_NO_BASE_INDEX  (-1)
#define LIGHTING_BASIS_COUNT_MIN 16
#define LIGHTING_BASIS_COUNT_MAX 256
#define MAX_LIGHTMAPS           31

#include "lighting_public.h"
#include "lighting_globals.h"
#include "trace.h"

TraceHitResult FindLightingSamplesAndNormalFromPointInDirWithLength( const float point[3], const float direction[3],
    float length, bool nearest, WeightedSample *samples, int *sampleCount, float hitPoint[3], float normal[3] );
bool FindLightingTransfers( int thread, int primaryLightIndex, const float point[3], const float tangent[3],
    const float binormal[3], const float basis[3][3], float area, float subArea, LightingSubSample *subSample );

void RegisterLightmap( int lmapIndex );
void InitLightingSamples();
LightingSample *GetLightingSample( int lmapIndex, int s, int t );
LightingSampleVars *GetLightingSampleVarsForIndex( LightingSampleIndex index );
void GetLightingSubSample( int lmapIndex, float sScaledByMax, float tScaledByMax, LightingSubSample *subSample );
void ForEachUsefulLightingSample( void (*callback)( LightingSample *, int ), int threads );
void ForEachLightmap( void (*callback)( LightingSample *, int, int ), int threads );
void LightingSampleAreasFinished();
void LightingSampleColorsFinished();
void InitBasisDirs();

float Degamma( float color );
void DegammaColor( float color[3] );
float GammaCorrect( float color );
void GammaCorrectColor( float color[3] );
unsigned char EncodeFloatInByte( float value );
unsigned char EncodeGammaCorrectedFloatInByte( float value );
void WeightedTraceProduct( const LightingSampleVars *sampleVars, float color[3] );
void GatherSurfaceIncidentEnergyForLightFromDir( const float energy[3], const float direction[3], float out[][3] );
void AddLightingForBasisDirs( const LightingSampleVars *vars, float colors[][3] );
void ApplySkyLightingToSampleVars( LightingSampleVars *vars );
void ReadLightmapSample_Secondary( int lightmap, int s, int t, const float normal[3], float color[3] );
float ReadLightmapSample_Primary( int lightmap, int s, int t );
void AdjustLightingContrast( int sampleCount, int baseIndex, float colors[][3] );

void NormalizeLightTransfers( int threads );
void InitBleeding();
void FindBleeding( int threads );
void ApplySkyLighting( int threads );
void BuildFinalLightmaps( int threads );
void SaveForRelight();
bool LoadForRelight();
bool WasSuppressedLightingSubSample( int triangleIndex, int sampleIndex );
void RememberSuppressedLightingSubSample( int thread, int triangleIndex, int sampleIndex );

#endif
