/* Shared lightmap state. */
#ifndef LIGHTING_GLOBALS_H
#define LIGHTING_GLOBALS_H

#include "lighting_public.h"
#include "threads.h"

struct LightingSampleMap
{
    LightingSample samples[LMAP_HEIGHT_MIN][LMAP_WIDTH_MIN];
};

struct LightingGlobals
{
    void (*usefulSampleCallback)( LightingSample *, int );
    void (*sampleCoordCallback)( int, int, int, int );
    void (*wholeLightmapCallback)( LightingSample *, int, int );
    int numPointLightsPlusTwo;
    int lmapCount;
    LightingSampleMap *lmapDefs;
    int totalSampleCount;
    int usefulSampleCount;
    LightingSampleVars *sampleVars;
    float *skyInfluenceArray;
    unsigned int basisDirCount;
    float (*basisDirs)[3];
    int threadLastSuppressed[MAX_QUANTUM_THREADS];
    int suppressedRangeCount;
    SuppressedSampleRange *suppressedRanges;
};

extern LightingGlobals lightingGlob;

#endif
