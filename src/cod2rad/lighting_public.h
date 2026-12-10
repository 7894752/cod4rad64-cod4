/* Lightmap sample storage and transport indices. */
#ifndef LIGHTING_PUBLIC_H
#define LIGHTING_PUBLIC_H

union LightingSampleIndex
{
    unsigned int packed;
    struct
    {
        unsigned int s : 9;
        unsigned int t : 9;
        unsigned int lightmapIndex : 5;
        unsigned int directionIndex : 9;
    } fields;
};

struct LightTransfer
{
    LightingSampleIndex sampleIndex;
    float weight;
};

struct DirectLightTransport
{
    float energy[3];
    float direction[3];
};

struct LightingSampleVars
{
    float *skyInfluences;
    float primaryVisibility[2][2];
    float color[3];
    float incidentLight[3];
    float unscatteredIncidentLight[2][3];
    float coincidentLight[3];
    unsigned char validSubsamples;
    unsigned short directTransportCount;
    DirectLightTransport *directTransport;
    unsigned int bouncedTransportCount;
    LightTransfer *bouncedTransport;
};

struct LightingSample
{
    LightingSampleVars *vars;
    float areaX2;
    float subarea[2][2];
};

struct LightingSubSample
{
    LightingSample *sample;
    int x;
    int y;
};

struct WeightedSample
{
    int lightmapIndex;
    int primaryLightIndex;
    int s;
    int t;
    float weight;
    LightingSample *sample;
};

struct SuppressedSampleRange
{
    unsigned __int64 key;
    int count;
};

struct LightmapPixel
{
    unsigned char b, g, r, a;
};

#endif
