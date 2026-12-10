#ifndef COD2MAP_MATERIALS_H
#define COD2MAP_MATERIALS_H

#define MATERIAL_TOOLFLAG_ALPHA_TEST_MASK 0x70
#define MATERIAL_TOOLFLAG_ALPHA_TEST_DISABLE 0x10
#define MATERIAL_TOOLFLAG_ALPHA_TEST_GT_0 0x30
#define MATERIAL_TOOLFLAG_ALPHA_TEST_GE_128 0x40
#define MATERIAL_TOOLFLAG_ALPHA_TEST_LT_128 0x50

struct MaterialInfoRaw
{
    int nameOffset;
    int refImageNameOffset;
    unsigned char gameFlags;
    unsigned char sortKey;
    unsigned char textureAtlasRowCount;
    unsigned char textureAtlasColumnCount;
    float maxDeformMove;
    unsigned char deformFlags;
    unsigned char usage;
    unsigned short toolFlags;
    unsigned int locale;
    unsigned short autoTexScaleWidth;
    unsigned short autoTexScaleHeight;
    float tessSize;
    int surfaceFlags;
    int contents;
};

struct MaterialRaw
{
    MaterialInfoRaw info;
    unsigned int refStateBits[2];
    unsigned short textureCount;
    unsigned short constantCount;
    int techniqueSetNameOffset;
    unsigned int textureTableOffset;
    unsigned int constantTableOffset;
};

struct LoadedTechSet
{
    const char *name;
    unsigned int platform;
    bool hasShadowMap;
    bool hasLit;
    bool hasEmissiveTechnique;
    unsigned int defaultPrepassType;
    const char *pixelShaderName;
    const char *vertexShaderName;
};

struct LoadedMaterial
{
    MaterialRaw *material;
    const LoadedTechSet *techSet;
    unsigned int platform;
};

const LoadedMaterial *MtlRaw_Register( const char *name, unsigned int platform );
void MtlRaw_Sort( void );

#endif
