/* CoD4 model storage and native tool load interfaces. */
#ifndef XMODEL_H
#define XMODEL_H
#include "xanim_public.h"
#define DOBJ_MAX_PARTS 128
#define MAX_LODS 4

struct Material;
struct PhysPreset;
struct PhysGeomList;
struct XModelHighMipBounds;
struct XSurface;
struct XBoneInfo
{
    float bounds[2][3];
    float offset[3];
    float radiusSquared;
};
struct XModelPartsLoad
{
    unsigned char numBones;
    unsigned char numRootBones;
    unsigned short *boneNames;
    unsigned char *parentList;
    short *quats;
    float *trans;
    unsigned char *partClassification;
    DObjAnimMat *baseMat;
};
struct XModelSurfs
{
    XSurface *surfs;
    int partBits[4];
};
struct XModelLodInfo
{
    float dist;
    unsigned short numsurfs;
    unsigned short surfIndex;
    unsigned int partBits[4];
};
enum XModelLodRampType
{
    XMODEL_LOD_RAMP_RIGID,
    XMODEL_LOD_RAMP_SKINNED,
    XMODEL_LOD_RAMP_COUNT
};
struct XModelStreamInfo
{
    unsigned int highMipBounds;
};
struct XModelCollTri_s
{
    float plane[4], svec[4], tvec[4];
};
struct XModelCollSurf_s
{
    XModelCollTri_s *collTris;
    int numCollTris;
    float mins[3], maxs[3];
    int boneIdx, contents, surfFlags;
};
struct XModel
{
    const char *name;
    unsigned char numBones;
    unsigned char numRootBones;
    unsigned char numsurfs;
    unsigned char lodRampType;
    unsigned short *boneNames;
    unsigned char *parentList;
    short *quats;
    float *trans;
    unsigned char *partClassification;
    DObjAnimMat *baseMat;
    XSurface *surfs;
    Material **materialHandles;
    XModelLodInfo lodInfo[MAX_LODS];
    XModelCollSurf_s *collSurfs;
    int numCollSurfs;
    int contents;
    XBoneInfo *boneInfo;
    float radius;
    float mins[3], maxs[3];
    short numLods;
    short collLod;
    XModelStreamInfo streamInfo;
    int memUsage;
    unsigned char flags;
    bool bad;
    PhysPreset *physPreset;
    PhysGeomList *physGeoms;
};
struct XModelConfigEntry
{
    char filename[1024];
    float dist;
};
struct XModelConfig
{
    XModelConfigEntry entries[MAX_LODS];
    float mins[3], maxs[3];
    int collLod;
    byte flags;
    char physicsPresetFilename[1024];
};

int XModelBad(const XModel *model);
XModel *XModelPrecache(const char *name, void *(*alloc)(int), void *(*allocColl)(int));
XModel *XModelLoad(const char *name, void *(*alloc)(int), void *(*allocColl)(int));
XModelPartsLoad *XModelPartsFindData(const char *);
void XModelPartsSetData(const char *, XModelPartsLoad *, void *(*)(int));
XModelSurfs *XModelSurfsFindData(const char *);
void XModelSurfsSetData(const char *, XModelSurfs *, void *(*)(int));
int XModelGetLodForDist(const XModel *model, float dist);
int XModelGetSurfaces(const XModel *model, XSurface **surfaces, int lod);
unsigned int XModelGetSurfCount(const XModel *model, int lod);
const char *XModelGetName(const XModel *model);
const DObjAnimMat *XModelGetBasePose(const XModel *model);
unsigned short *XModelBoneNames(XModel *model);
int XModelNumBones(const XModel *model);
int XModelGetBoneIndex(const XModel *model, unsigned int name, unsigned int offset, unsigned char *index);
float XModelGetRadius(const XModel *model);
void XModelGetBounds(const XModel *model, float mins[3], float maxs[3]);
void R_GetXModelBounds(XModel *model, const float axis[3][3], float mins[3], float maxs[3]);
unsigned int R_GetXModelSamplePoints(const XModel *model, float samples[][3], unsigned int maxSamples);
int XModelGetContents(const XModel *model);
#endif
