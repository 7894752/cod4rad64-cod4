#line 1 "c:\\trees\\cod3\\cod3src\\src\\universal\\com_math.h"
/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - shared math (universal/com_math).
Inline vector helpers and C-linkage math functions.
===========================================================================
*/

#ifndef __COM_MATH_H__
#define __COM_MATH_H__

#include "../../common/cmdlib.h"
#include "../../common/mathlib.h"

typedef struct cplane_s
{
	vec3_t normal;
	float dist;
	byte type;
	byte signbits;
	byte pad[2];
} cplane_t;

__inline int IS_NAN(float x)
{
	union
	{
		float fValue;
		int iValue;
	} u;
	u.fValue = x;
	return (u.iValue & 0x7f800000) == 0x7f800000;
}
#define assertVec3NotNaN( v ) assert( !IS_NAN((v)[0]) && !IS_NAN((v)[1]) && !IS_NAN((v)[2]) )
#define assertVec4NotNaN( v ) assert( !IS_NAN((v)[0]) && !IS_NAN((v)[1]) && !IS_NAN((v)[2]) && !IS_NAN((v)[3]) )

__inline float I_fsel( float test, float a, float b )
{
	return test >= 0 ? a : b;
}

/*
Dead-code reconstruction (not original source).
Returns +1.0f for f >= 0 and -1.0f otherwise, preserving I_fsel NaN behavior.
*/
__inline float SIGN( float f )
{
	return I_fsel( f, 1.0f, -1.0f );
}

__inline int I_sel( int test, int a, int b )
{
	return test >= 0 ? a : b;
}

__inline float I_fmin( float a, float b )
{
	return I_fsel( b - a, a, b );
}

__inline float I_fmax( float a, float b )
{
	return I_fsel( a - b, a, b );
}

__inline int I_max( int a, int b )
{
	return I_sel( a - b, a, b );
}

__inline float I_fclamp( float val, float min, float max )
{
	return I_fsel( min - val, min, I_fmin( max, val ) );
}

__inline float I_fabs( float x )
{
	return (float)fabs( x );
}

__inline float I_sqrt( float x )
{
	return (float)sqrt( x );
}

__inline long ftol( float f )
{
#ifdef _WIN64
	return (long)floor( f + 0.5f );
#else
	long i;
	double bias = 1.0 / (1 << 30);

	__asm
	{
		fld f
		fadd bias
		fistp i
	}
	return i;
#endif
}

__inline int FloatAsInt( const float *f )
{
	return *(const int *)f;
}

__inline float SQR( float x )
{
	return x * x;
}

#ifdef __cplusplus
void UniformPointsInCircle( unsigned int pointCount, void *points, unsigned int stride );
float DistanceFromConeToPoint( const float coneOrg[3], const float coneDir[3], float cosHalfFov, const float point[3] );

extern "C" unsigned char _BitScanReverse( unsigned long *index, unsigned long mask );

inline unsigned int CountLeadingZeros(int value)
{
#ifdef _WIN64
	unsigned int val = (unsigned int)value;
	unsigned int bit = 0;
	unsigned int shift;

	shift = ((val & 0xFFFF0000u) == 0) << 4;
	val <<= shift;
	bit += shift;

	shift = ((val & 0xFF000000u) == 0) << 3;
	val <<= shift;
	bit += shift;

	shift = ((val & 0xF0000000u) == 0) << 2;
	val <<= shift;
	bit += shift;

	shift = ((val & 0xC0000000u) == 0) << 1;
	val <<= shift;
	bit += shift;

	shift = ~(val >> 31) & 1;
	val <<= shift;
	bit += shift;

	shift = ~(val >> 31) & 1;
	bit += shift;
	return bit;
#else
	static const int notFound = 63;
	__asm
	{
		bsr eax, value
		cmovz eax, notFound
		xor eax, 31
	}
#endif
}
#line 128
#endif

#include "com_vector.h"

void PointOnSphereFromUniformDeviates( float zDeviate, float yawDeviate, vec3_t point );
void UniformPointsOnHemisphere( unsigned int pointCount, void *points, unsigned int stride );
void UniformPointsOnSphere( unsigned int pointCount, void *points, unsigned int stride );
int Vec3MajorAxis( const vec3_t dir );
float Vec2Normalize( float v[2] );
float Vec3NormalizeTo( const vec3_t v, vec3_t out );
void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );
void MatrixInverse( const float in[3][3], float out[3][3] );
void ClearBounds2D( vec2_t mins, vec2_t maxs );
void AddPointToBounds( const vec3_t v, vec3_t mins, vec3_t maxs );
void AddPointToBounds2D( const vec2_t v, vec2_t mins, vec2_t maxs );
int PointInBounds( const vec3_t v, const vec3_t mins, const vec3_t maxs );
void ExpandBounds( const vec3_t mins, const vec3_t maxs, vec3_t outMins, vec3_t outMaxs );
void AnglesToAxis( const vec3_t angles, vec3_t axis[3] );
#ifdef __cplusplus
extern "C" {
#endif

extern const vec2_t vec2_origin;
extern const vec4_t vec4_origin;

int VecNCompareCustomEpsilon( const float *v0, const float *v1, float epsilon, int coordCount );
float Vec3Distance( const vec3_t p1, const vec3_t p2 );
float Vec3DistanceSq( const vec3_t p1, const vec3_t p2 );
float Vec3DistanceSqToSegment( const vec3_t point, const vec3_t start, const vec3_t dir, float length );
void Vec3ProjectionCoords( const vec3_t dir, int *xCoord, int *yCoord );
void MakeNormalVectors( const vec3_t forward, vec3_t right, vec3_t up );
void PerpendicularVector( const vec3_t src, vec3_t dst );
void ProjectPointOntoVector( const vec3_t point, const vec3_t vStart, const vec3_t vEnd, vec3_t vProj );
float PointToLineDistSq( const vec3_t point, const vec3_t start, const vec3_t end );
float PointToBoxDistSq( const vec3_t point, const vec3_t mins, const vec3_t maxs );
void MatrixIdentity33( float out[3][3] );
void MatrixIdentity44( float out[4][4] );
void MatrixSet44( float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale );
void MatrixMultiply( float in1[3][3], float in2[3][3], float out[3][3] );
void MatrixMultiplyEquals( const float left[3][3], float inout[3][3] );
void MatrixMultiply34( const float in1[3][4], const float in2[3][4], float out[3][4] );
void MatrixMultiply43( const float in1[4][3], const float in2[4][3], float out[4][3] );
void MatrixMultiply44( const float in1[4][4], const float in2[4][4], float out[4][4] );
void MatrixTranspose( const float in[3][3], float out[3][3] );
void MatrixTranspose44( const float in[4][4], float out[4][4] );
void MatrixInverse44( const float *mat, float *dst );
void MatrixInverseOrthogonal43( const float in[4][3], float out[4][3] );

void MatrixTransformVector44( const vec4_t vec, const float mat[4][4], vec4_t out );
void InfinitePerspectiveMatrix( float mtx[4][4], float tanHalfFovX, float tanHalfFovY, float zNear );
void OrthographicMatrix( float mtx[4][4], float width, float height, float depth );
void MatrixForViewer( float mtx[4][4], const vec3_t origin, const vec3_t axis[3] );
void ClearBounds( vec3_t mins, vec3_t maxs );
int PointInBounds2D( const vec2_t v, const vec2_t mins, const vec2_t maxs );
int BoundsOverlap( const vec3_t mins0, const vec3_t maxs0, const vec3_t mins1, const vec3_t maxs1 );
int BoundsOverlap2D( const vec2_t mins0, const vec2_t maxs0, const vec2_t mins1, const vec2_t maxs1 );
int BoundsOverlapEpsilon( const vec3_t mins0, const vec3_t maxs0, const vec3_t mins1, const vec3_t maxs1, float epsilon );
int BoundsOverlapEpsilon2D( const vec2_t mins0, const vec2_t maxs0, const vec2_t mins1, const vec2_t maxs1, float epsilon );
void ExpandBounds2D( const vec2_t mins, const vec2_t maxs, vec2_t outMins, vec2_t outMaxs );
void GetRotatedBounds( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t outBounds[2] );
void ExpandRotatedBounds( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t outBounds[2] );
void AxisCopy( const vec3_t in[3], vec3_t out[3] );
void AxisTranspose( const vec3_t in[3], vec3_t out[3] );
void AxisTransformVector( const vec3_t axis[3], float x, float y, float z, vec3_t out );
void YawToAxis( float yaw, vec3_t axis[3] );
void AxisToAngles( const vec3_t axis[3], vec3_t angles );
void AxisToSignedAngles( const vec3_t axis[3], vec3_t angles );
int IntersectPlanes( const float *plane[3], vec3_t xyz );
void SnapPointToIntersectingPlanes( const float *planes[3], vec3_t xyz, float snapGrid, float snapEpsilon );
void SnapPointToPlanes( const float (*planes)[4], int planeCount, vec3_t xyz, float snapGrid, float snapEpsilon );
qboolean PlaneFromPoints( vec4_t plane, const vec3_t a, const vec3_t b, const vec3_t c );
void SetPlaneSignbits( struct cplane_s *out );
int BoxOnPlaneSide( vec3_t emins, vec3_t emaxs, struct cplane_s *p );
vec_t Q_rint( vec_t in );
void SinCosDeg( float angle, float *s, float *c );
float FudgeFloat( float value, int fudge, int bits );
float SnapFloat( float value, float granularity, float epsilon );

#ifdef __cplusplus
}

#endif

__inline int Vec2CompareCustomEpsilon( const vec2_t v0, const vec2_t v1, float epsilon )
{
	return VecNCompareCustomEpsilon( v0, v1, epsilon, 2 );
}

#ifdef __cplusplus
// C++ overload; C files use the int version in q_shared.h
__inline const int Vec3CompareEpsilon( const vec3_t v0, const vec3_t v1 )
{
	return VecNCompareCustomEpsilon( v0, v1, 0.001f, 3 );
}
#endif

#include "assertive.h"

#line 395
__inline float ClampFloat( const float value, const float min, const float max )
{
#line 533
	assert( min < max );
#line 398
	if ( value < min )
		return min;
	if ( value > max )
		return max;
	return value;
}

__inline void Vec3Mad( const vec3_t start, float scale, const vec3_t dir, vec3_t result )
{
	result[0] = start[0] + scale * dir[0];
	result[1] = start[1] + scale * dir[1];
	result[2] = start[2] + scale * dir[2];
}


#ifdef __cplusplus
extern "C++" {
__inline void MatrixTransformVector( const vec3_t in1, const float in2[3][3], vec3_t out )
{
#line 716 "c:\\trees\\cod3\\cod3src\\src\\universal\\com_math.h"
	assert( in1 != out );
	out[0] = in1[0] * in2[0][0] + in1[1] * in2[1][0] + in1[2] * in2[2][0];
	out[1] = in1[0] * in2[0][1] + in1[1] * in2[1][1] + in1[2] * in2[2][1];
	out[2] = in1[0] * in2[0][2] + in1[1] * in2[1][2] + in1[2] * in2[2][2];
}

#line 731 "c:\\trees\\cod3\\cod3src\\src\\universal\\com_math.h"
__inline void QuatMultiply( const float *in1, const float *in2, float *out )
{
#line 732 "c:\\trees\\cod3\\cod3src\\src\\universal\\com_math.h"
	assert( in1 != out );
	assert( in2 != out );
	out[0] = in1[0] * in2[3] + in1[3] * in2[0] + in1[2] * in2[1] - in1[1] * in2[2];
	out[1] = in1[1] * in2[3] - in1[2] * in2[0] + in1[3] * in2[1] + in1[0] * in2[2];
	out[2] = in1[2] * in2[3] + in1[1] * in2[0] - in1[0] * in2[1] + in1[3] * in2[2];
	out[3] = in1[3] * in2[3] - in1[0] * in2[0] - in1[1] * in2[1] - in1[2] * in2[2];
}

__inline void Vec3MadMad(
	const float *start,
	float scale0,
	const float *dir0,
	float scale1,
	const float *dir1,
	float *result)
{
	result[0] = scale0 * dir0[0] + start[0] + scale1 * dir1[0];
	result[1] = scale0 * dir0[1] + start[1] + scale1 * dir1[1];
	result[2] = scale0 * dir0[2] + start[2] + scale1 * dir1[2];
}

__inline void Vec3ScaleMad( float scale0, const float dir0[3], float scale1, const float dir1[3], float result[3] )
{
	result[0] = scale0 * dir0[0] + scale1 * dir1[0];
	result[1] = scale0 * dir0[1] + scale1 * dir1[1];
	result[2] = scale0 * dir0[2] + scale1 * dir1[2];
}
}
#endif

#endif
