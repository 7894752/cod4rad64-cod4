/* Trace inputs and supersampled geometry hits. */
#ifndef TRACE_H
#define TRACE_H

#include "../src/qcommon/cm_tracebox.h"

struct LitTriangle;

enum TraceHitGeoType
{
    TRACE_HIT_WORLD_GEO,
    TRACE_HIT_MODEL_GEO
};

union TraceHitGeo
{
    const LitTriangle *world;
    bool modelFlipped;
};

struct TraceHit
{
    TraceHitGeoType geoType;
    TraceHitGeo geometry;
    float barycentric[2];
    float fraction;
    unsigned int sampleMask;
};

struct TraceOutput
{
    float fraction;
    unsigned int uniqueHitCount;
    TraceHit hits[31];
};

struct TraceInput : TraceExtents
{
    float delta[3];
    bool supersampleAlpha;
    float sampleCross0[3];
    float sampleCross1[3];
};

struct TraceWork
{
    TraceInput input;
    TraceOutput out;
};

enum TraceHitResult
{
    TRACE_NO_SAMPLE,
    TRACE_BACKFACE_UNDERGROUND,
    TRACE_BACKFACE_OTHER,
    TRACE_SKY,
    TRACE_LIGHTING_SAMPLES
};

void TraceSetup( const float start[3], const float end[3], const float tangent[3], const float binormal[3], TraceWork *work );
void TraceWorld( TraceWork *work );
void TracePointThroughWorld( const float start[3], const float end[3], TraceWork *work );
float GetTraceVisibility( const TraceOutput *output );
float GetHitWeightFromSampleMask( unsigned int sampleMask );

#endif
