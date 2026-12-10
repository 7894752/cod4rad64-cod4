/* Original CoD4 skeletal animation matrices and transforms. */
#ifndef __XANIM_PUBLIC_H__
#define __XANIM_PUBLIC_H__
#include "../../common/q_shared.h"
#include "../universal/com_math.h"
#include "../universal/assertive.h"

#define DOBJ_MAX_PART_BITS 4
struct XAnim_s;
struct XAnimTree_s
{
    XAnim_s *anims;
    int info_usage;
    volatile long calcRefCount;
    volatile long modifyRefCount;
    unsigned short children;
};
struct DObjAnimMat
{
    float quat[4];
    float trans[3];
    float transWeight;
};
struct DSkelPartBits
{
    int anim[DOBJ_MAX_PART_BITS];
    int control[DOBJ_MAX_PART_BITS];
    int skel[DOBJ_MAX_PART_BITS];
};
struct DSkel
{
    DSkelPartBits partBits;
    int timeStamp;
    DObjAnimMat *mat;
};

inline void LocalConvertQuatToMat(const DObjAnimMat *mat, float axis[3][3])
{
    float scaledQuat[3];
    float xx, xy, xz, xw, yy, yz, yw, zz, zw;
#line 434 "c:\\trees\\cod3\\cod3src\\src\\xanim\\xanim_public.h"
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
    axis[0][0] = 1.0f - (yy + zz);
    axis[0][1] = xy + zw;
    axis[0][2] = xz - yw;
    axis[1][0] = xy - zw;
    axis[1][1] = 1.0f - (xx + zz);
    axis[1][2] = yz + xw;
    axis[2][0] = xz + yw;
    axis[2][1] = yz - xw;
    axis[2][2] = 1.0f - (xx + yy);
}
#endif
