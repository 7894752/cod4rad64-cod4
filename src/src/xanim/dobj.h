/* Original CoD4 DObj storage and skeletal interfaces. */
#ifndef DOBJ_H
#define DOBJ_H
#include "xmodel.h"
#define HIGH_BIT 0x80000000
enum { DOBJ_MAX_SUBMODELS = 32, DOBJ_MAX_SURFS = 64 };
struct XAnimTree_s;
struct DObjModel_s
{
    XModel *model;
    unsigned short boneName;
    bool ignoreCollision;
};
struct DObj_s
{
    XAnimTree_s *tree;
    unsigned short duplicateParts;
    unsigned short entnum;
    byte duplicatePartsSize;
    byte numModels;
    byte numBones;
    unsigned int ignoreCollision;
    volatile unsigned int locked;
    DSkel skel;
    float radius;
    unsigned int hidePartBits[4];
    XModel **models;
};
void DObjCreate(DObjModel_s *, unsigned int, XAnimTree_s *, char *, unsigned int);
void DObjFree(DObj_s *);
void DObjCreateSkel(const DObj_s *, char *, int);
void DObjCalcAnim(const DObj_s *, int partBits[4]);
void DObjCalcSkel(const DObj_s *, int partBits[4]);
void DObjSetTree(DObj_s *, XAnimTree_s *);
void DObjInit();
void DObjShutdown();
const char *DObjGetBoneName(const DObj_s *, int);
XSurface *DObjGetSurface(const DObj_s *, int, int, int);
const char *DObjGetSurfaceName(DObj_s *, int, int, int);
void DObjDumpInfo(const DObj_s *);
int DObjGetSurfaces(const DObj_s *, int partBits[4], const char lods[DOBJ_MAX_SUBMODELS]);
int DObjGetBoneIndex(const DObj_s *, unsigned int name, byte *index);
int DObjHasContents(DObj_s *, int contentmask);
int DObjGetContents(const DObj_s *);
void DObjSetHidePartBits(DObj_s *, const unsigned int partBits[4]);
bool DObjIgnoreCollision(const DObj_s *, int modelIndex);
int DObjSkelExistsConst(const DObj_s *, int timeStamp);
void DObjSkelClear(const DObj_s *);
int DObjGetModelBoneIndex(const DObj_s *, const char *modelName, unsigned int name, byte *index);

struct DObjSkelMat
{
	float axis[3][4];
	float origin[4];
};

inline void LocalConvertQuatToSkelMat(const DObjAnimMat *mat, DObjSkelMat *skelMat)
{
	vec3_t scaledQuat;
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;

#line 475 "c:\\trees\\cod3\\cod3src\\src\\xanim\\xanim_public.h"
	assertVec4NotNaN(mat->quat);
	iassert(!IS_NAN(mat->transWeight));
	Vec3Scale(mat->quat, mat->transWeight, scaledQuat);
	xx = scaledQuat[0] * mat->quat[0];
	xy = scaledQuat[0] * mat->quat[1];
	xz = scaledQuat[0] * mat->quat[2];
	xw = scaledQuat[0] * mat->quat[3];
	yy = scaledQuat[1] * mat->quat[1];
	yz = scaledQuat[1] * mat->quat[2];
	yw = scaledQuat[1] * mat->quat[3];
	zz = scaledQuat[2] * mat->quat[2];
	zw = scaledQuat[2] * mat->quat[3];
	skelMat->axis[0][0] = 1.0f - (yy + zz);
	skelMat->axis[0][1] = xy + zw;
	skelMat->axis[0][2] = xz - yw;
	skelMat->axis[0][3] = 0.0f;
	skelMat->axis[1][0] = xy - zw;
	skelMat->axis[1][1] = 1.0f - (xx + zz);
	skelMat->axis[1][2] = yz + xw;
	skelMat->axis[1][3] = 0.0f;
	skelMat->axis[2][0] = xz + yw;
	skelMat->axis[2][1] = yz - xw;
	skelMat->axis[2][2] = 1.0f - (xx + yy);
	skelMat->axis[2][3] = 0.0f;
	Vec3Copy(mat->trans, skelMat->origin);
	skelMat->origin[3] = 1.0f;
}

inline void LocalMatrixTransformVectorQuatTrans(const float in[3], const DObjAnimMat *mat, float out[3])
{
    float axis[3][3];
    LocalConvertQuatToMat(mat, axis);
    out[0] = in[0] * axis[0][0] + in[1] * axis[1][0] + in[2] * axis[2][0] + mat->trans[0];
    out[1] = in[0] * axis[0][1] + in[1] * axis[1][1] + in[2] * axis[2][1] + mat->trans[1];
    out[2] = in[0] * axis[0][2] + in[1] * axis[1][2] + in[2] * axis[2][2] + mat->trans[2];
}
#endif
