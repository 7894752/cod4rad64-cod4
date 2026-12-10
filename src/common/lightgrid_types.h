#ifndef LIGHTGRID_TYPES_H
#define LIGHTGRID_TYPES_H

enum GfxLightType
{
    GFX_LIGHT_TYPE_NONE = 0,
    GFX_LIGHT_TYPE_DIR = 1,
    GFX_LIGHT_TYPE_SPOT = 2,
    GFX_LIGHT_TYPE_OMNI = 3,
    GFX_LIGHT_TYPE_COUNT = 4,
    GFX_LIGHT_TYPE_DIR_SHADOWMAP = 4,
    GFX_LIGHT_TYPE_SPOT_SHADOWMAP = 5,
    GFX_LIGHT_TYPE_OMNI_SHADOWMAP = 6,
    GFX_LIGHT_TYPE_COUNT_WITH_SHADOWMAP_VERSIONS = 7
};

struct DiskPrimaryLight
{
    unsigned char type, canUseShadowMap, unused[2];
    float color[3], dir[3], origin[3];
    float radius, cosHalfFovOuter, cosHalfFovInner;
    unsigned int exponent;
    float rotationLimit, translationLimit;
    char defName[64];
};

struct LightGridHeader
{
    unsigned short mins[3], maxs[3];
    unsigned int rowAxis, colAxis;
    unsigned short rowDataStart[8192];
};

struct GfxLightGridEntry
{
    unsigned short colorsIndex;
    unsigned char primaryLightIndex, needsTrace;
};

struct GfxLightGridColors
{
    unsigned char rgb[56][3];
};

struct DiskLightRegionHull
{
    float midpoint[9], halfSize[9];
    unsigned int axisCount;
};

struct DiskLightRegionAxis
{
    float dir[3], midpoint, halfSize;
};

#endif
