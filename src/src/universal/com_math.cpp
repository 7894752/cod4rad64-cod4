#line 1 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#include "com_math.h"
#include "assertive.h"
#include "../xanim/dobj.h"
#line 5
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
#define COM_DEG2RAD( a ) ( (a) * (M_PI / 180.0f) )


inline float AngleNormalize180( float angle ) {
	float scale = angle * (1.0f / 360.0f);
	return (scale - floorf( scale + 0.5f )) * 360.0f;
}

/*
=============
Vec4IsNormalized
=============
*/
inline int Vec4IsNormalized( const float *v )
{
	return I_fabs( Vec4LengthSq( v ) - 1.0f ) < 0.002f;
}

#define NUMVERTEXNORMALS 162

vec3_t bytedirs[NUMVERTEXNORMALS] =
{
	{  -0.525731f,   0.000000f,   0.850651f }, {  -0.442863f,   0.238856f,   0.864188f },
	{  -0.295242f,   0.000000f,   0.955423f }, {  -0.309017f,   0.500000f,   0.809017f },
	{  -0.162460f,   0.262866f,   0.951056f }, {   0.000000f,   0.000000f,   1.000000f },
	{   0.000000f,   0.850651f,   0.525731f }, {  -0.147621f,   0.716567f,   0.681718f },
	{   0.147621f,   0.716567f,   0.681718f }, {   0.000000f,   0.525731f,   0.850651f },
	{   0.309017f,   0.500000f,   0.809017f }, {   0.525731f,   0.000000f,   0.850651f },
	{   0.295242f,   0.000000f,   0.955423f }, {   0.442863f,   0.238856f,   0.864188f },
	{   0.162460f,   0.262866f,   0.951056f }, {  -0.681718f,   0.147621f,   0.716567f },
	{  -0.809017f,   0.309017f,   0.500000f }, {  -0.587785f,   0.425325f,   0.688191f },
	{  -0.850651f,   0.525731f,   0.000000f }, {  -0.864188f,   0.442863f,   0.238856f },
	{  -0.716567f,   0.681718f,   0.147621f }, {  -0.688191f,   0.587785f,   0.425325f },
	{  -0.500000f,   0.809017f,   0.309017f }, {  -0.238856f,   0.864188f,   0.442863f },
	{  -0.425325f,   0.688191f,   0.587785f }, {  -0.716567f,   0.681718f,  -0.147621f },
	{  -0.500000f,   0.809017f,  -0.309017f }, {  -0.525731f,   0.850651f,   0.000000f },
	{   0.000000f,   0.850651f,  -0.525731f }, {  -0.238856f,   0.864188f,  -0.442863f },
	{   0.000000f,   0.955423f,  -0.295242f }, {  -0.262866f,   0.951056f,  -0.162460f },
	{   0.000000f,   1.000000f,   0.000000f }, {   0.000000f,   0.955423f,   0.295242f },
	{  -0.262866f,   0.951056f,   0.162460f }, {   0.238856f,   0.864188f,   0.442863f },
	{   0.262866f,   0.951056f,   0.162460f }, {   0.500000f,   0.809017f,   0.309017f },
	{   0.238856f,   0.864188f,  -0.442863f }, {   0.262866f,   0.951056f,  -0.162460f },
	{   0.500000f,   0.809017f,  -0.309017f }, {   0.850651f,   0.525731f,   0.000000f },
	{   0.716567f,   0.681718f,   0.147621f }, {   0.716567f,   0.681718f,  -0.147621f },
	{   0.525731f,   0.850651f,   0.000000f }, {   0.425325f,   0.688191f,   0.587785f },
	{   0.864188f,   0.442863f,   0.238856f }, {   0.688191f,   0.587785f,   0.425325f },
	{   0.809017f,   0.309017f,   0.500000f }, {   0.681718f,   0.147621f,   0.716567f },
	{   0.587785f,   0.425325f,   0.688191f }, {   0.955423f,   0.295242f,   0.000000f },
	{   1.000000f,   0.000000f,   0.000000f }, {   0.951056f,   0.162460f,   0.262866f },
	{   0.850651f,  -0.525731f,   0.000000f }, {   0.955423f,  -0.295242f,   0.000000f },
	{   0.864188f,  -0.442863f,   0.238856f }, {   0.951056f,  -0.162460f,   0.262866f },
	{   0.809017f,  -0.309017f,   0.500000f }, {   0.681718f,  -0.147621f,   0.716567f },
	{   0.850651f,   0.000000f,   0.525731f }, {   0.864188f,   0.442863f,  -0.238856f },
	{   0.809017f,   0.309017f,  -0.500000f }, {   0.951056f,   0.162460f,  -0.262866f },
	{   0.525731f,   0.000000f,  -0.850651f }, {   0.681718f,   0.147621f,  -0.716567f },
	{   0.681718f,  -0.147621f,  -0.716567f }, {   0.850651f,   0.000000f,  -0.525731f },
	{   0.809017f,  -0.309017f,  -0.500000f }, {   0.864188f,  -0.442863f,  -0.238856f },
	{   0.951056f,  -0.162460f,  -0.262866f }, {   0.147621f,   0.716567f,  -0.681718f },
	{   0.309017f,   0.500000f,  -0.809017f }, {   0.425325f,   0.688191f,  -0.587785f },
	{   0.442863f,   0.238856f,  -0.864188f }, {   0.587785f,   0.425325f,  -0.688191f },
	{   0.688191f,   0.587785f,  -0.425325f }, {  -0.147621f,   0.716567f,  -0.681718f },
	{  -0.309017f,   0.500000f,  -0.809017f }, {   0.000000f,   0.525731f,  -0.850651f },
	{  -0.525731f,   0.000000f,  -0.850651f }, {  -0.442863f,   0.238856f,  -0.864188f },
	{  -0.295242f,   0.000000f,  -0.955423f }, {  -0.162460f,   0.262866f,  -0.951056f },
	{   0.000000f,   0.000000f,  -1.000000f }, {   0.295242f,   0.000000f,  -0.955423f },
	{   0.162460f,   0.262866f,  -0.951056f }, {  -0.442863f,  -0.238856f,  -0.864188f },
	{  -0.309017f,  -0.500000f,  -0.809017f }, {  -0.162460f,  -0.262866f,  -0.951056f },
	{   0.000000f,  -0.850651f,  -0.525731f }, {  -0.147621f,  -0.716567f,  -0.681718f },
	{   0.147621f,  -0.716567f,  -0.681718f }, {   0.000000f,  -0.525731f,  -0.850651f },
	{   0.309017f,  -0.500000f,  -0.809017f }, {   0.442863f,  -0.238856f,  -0.864188f },
	{   0.162460f,  -0.262866f,  -0.951056f }, {   0.238856f,  -0.864188f,  -0.442863f },
	{   0.500000f,  -0.809017f,  -0.309017f }, {   0.425325f,  -0.688191f,  -0.587785f },
	{   0.716567f,  -0.681718f,  -0.147621f }, {   0.688191f,  -0.587785f,  -0.425325f },
	{   0.587785f,  -0.425325f,  -0.688191f }, {   0.000000f,  -0.955423f,  -0.295242f },
	{   0.000000f,  -1.000000f,   0.000000f }, {   0.262866f,  -0.951056f,  -0.162460f },
	{   0.000000f,  -0.850651f,   0.525731f }, {   0.000000f,  -0.955423f,   0.295242f },
	{   0.238856f,  -0.864188f,   0.442863f }, {   0.262866f,  -0.951056f,   0.162460f },
	{   0.500000f,  -0.809017f,   0.309017f }, {   0.716567f,  -0.681718f,   0.147621f },
	{   0.525731f,  -0.850651f,   0.000000f }, {  -0.238856f,  -0.864188f,  -0.442863f },
	{  -0.500000f,  -0.809017f,  -0.309017f }, {  -0.262866f,  -0.951056f,  -0.162460f },
	{  -0.850651f,  -0.525731f,   0.000000f }, {  -0.716567f,  -0.681718f,  -0.147621f },
	{  -0.716567f,  -0.681718f,   0.147621f }, {  -0.525731f,  -0.850651f,   0.000000f },
	{  -0.500000f,  -0.809017f,   0.309017f }, {  -0.238856f,  -0.864188f,   0.442863f },
	{  -0.262866f,  -0.951056f,   0.162460f }, {  -0.864188f,  -0.442863f,   0.238856f },
	{  -0.809017f,  -0.309017f,   0.500000f }, {  -0.688191f,  -0.587785f,   0.425325f },
	{  -0.681718f,  -0.147621f,   0.716567f }, {  -0.442863f,  -0.238856f,   0.864188f },
	{  -0.587785f,  -0.425325f,   0.688191f }, {  -0.309017f,  -0.500000f,   0.809017f },
	{  -0.147621f,  -0.716567f,   0.681718f }, {  -0.425325f,  -0.688191f,   0.587785f },
	{  -0.162460f,  -0.262866f,   0.951056f }, {   0.442863f,  -0.238856f,   0.864188f },
	{   0.162460f,  -0.262866f,   0.951056f }, {   0.309017f,  -0.500000f,   0.809017f },
	{   0.147621f,  -0.716567f,   0.681718f }, {   0.000000f,  -0.525731f,   0.850651f },
	{   0.425325f,  -0.688191f,   0.587785f }, {   0.587785f,  -0.425325f,   0.688191f },
	{   0.688191f,  -0.587785f,   0.425325f }, {  -0.955423f,   0.295242f,   0.000000f },
	{  -0.951056f,   0.162460f,   0.262866f }, {  -1.000000f,   0.000000f,   0.000000f },
	{  -0.850651f,   0.000000f,   0.525731f }, {  -0.955423f,  -0.295242f,   0.000000f },
	{  -0.951056f,  -0.162460f,   0.262866f }, {  -0.864188f,   0.442863f,  -0.238856f },
	{  -0.951056f,   0.162460f,  -0.262866f }, {  -0.809017f,   0.309017f,  -0.500000f },
	{  -0.864188f,  -0.442863f,  -0.238856f }, {  -0.951056f,  -0.162460f,  -0.262866f },
	{  -0.809017f,  -0.309017f,  -0.500000f }, {  -0.681718f,   0.147621f,  -0.716567f },
	{  -0.681718f,  -0.147621f,  -0.716567f }, {  -0.850651f,   0.000000f,  -0.525731f },
	{  -0.688191f,   0.587785f,  -0.425325f }, {  -0.587785f,   0.425325f,  -0.688191f },
	{  -0.425325f,   0.688191f,  -0.587785f }, {  -0.425325f,  -0.688191f,  -0.587785f },
	{  -0.587785f,  -0.425325f,  -0.688191f }, {  -0.688191f,  -0.587785f,  -0.425325f }
};

int com_randSeed = 0x89ABCDEF;

void RotatePointAroundVector( vec3_t dst, const vec3_t dir, const vec3_t point, float degrees );

/*
=============
FastSinCosDouble
=============
*/
__inline void FastSinCosDouble( double radians, double *sinOut, double *cosOut ) {
#ifdef _WIN64
	*sinOut = sin( radians );
	*cosOut = cos( radians );
#else
	__asm {
		push eax
		push ecx
		fld radians
		fsincos
		mov ecx, cosOut
		mov eax, sinOut
		fstp qword ptr [ecx]
		fstp qword ptr [eax]
		pop ecx
		pop eax
	}
#endif
}

#include "com_math_trig.h"
#line 154 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"

/*
=============
random
=============
*/
float random( void )
{
	return (float)rand() / 32768.0f;
}

/*
=============
crandom
=============
*/
float crandom( void )
{
	return 2.0f * random() - 1.0f;
}

/*
=============
GaussianRandom
=============
*/
void GaussianRandom( float *f0, float *f1 )
{
	float x, y;
	float w;

#line 167 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( f0 );
#line 186 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 168 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( f1 );
#line 187 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	do
	{
		x = crandom();
		y = crandom();
		w = x * x + y * y;
	}
	while ( w > 1.0f );
	w = I_sqrt( -2.0f * log( w ) / w );
	*f0 = x * w;
	*f1 = y * w;
}

/*
=============
PointInCircleFromUniformDeviates
=============
*/
int RandWithSeed(int *seed)
{
	*seed = 1103515245 * *seed + 12345;
	return (*seed / 65536) & 32767;
}

void PointInCircleFromUniformDeviates( float radiusDeviate, float yawDeviate, vec2_t point )
{
	float radius;
	float s, c;

	radius = I_sqrt( radiusDeviate );
	FastSinCos( yawDeviate * (2.0f * M_PI), &s, &c );
	point[0] = radius * c;
	point[1] = radius * s;
}

/*
=============
PointOnSphereFromUniformDeviates
=============
*/
void PointOnSphereFromUniformDeviates( float zDeviate, float yawDeviate, vec3_t point )
{
	float z;
	float radius;
	float s, c;

	z = 2.0f * zDeviate - 1.0f;
	radius = I_sqrt( 1.0f - z * z );
	FastSinCos( yawDeviate * (2.0f * M_PI), &s, &c );
	point[0] = radius * c;
	point[1] = radius * s;
	point[2] = z;
}

/*
=============
PointOnHemisphereFromUniformDeviates
=============
*/
void PointOnHemisphereFromUniformDeviates( float zDeviate, float yawDeviate, vec3_t point )
{
	float radius;
	float s, c;

	radius = I_sqrt( 1.0f - zDeviate * zDeviate );
	FastSinCos( yawDeviate * (2.0f * M_PI), &s, &c );
	point[0] = radius * c;
	point[1] = radius * s;
	point[2] = zDeviate;
}

/*
=============
UniformPointsInCircle
=============
*/
#line 237
void UniformPointsInCircle( unsigned int pointCount, void *points, unsigned int stride )
{
	float deltaDeviate;
	float radiusDeviate;
	float radius;
	float c, s, oldS;
	float *point;
	unsigned int pointIndex;

#line 257 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( points );
#line 258 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( stride >= sizeof( vec2_t ) );
	deltaDeviate = 1.0f / pointCount;
	radiusDeviate = deltaDeviate * 0.5f;
	s = 0.32556814f;
	c = 0.94551855f;
	for ( pointIndex = 0; pointIndex < pointCount; pointIndex++ )
	{
		radius = I_sqrt( radiusDeviate );
		point = (float *)points;
		point[0] = radius * c;
		point[1] = radius * s;
		points = (byte *)points + stride;
		radiusDeviate += deltaDeviate;
		oldS = s;
		s = s * -0.73736888f - c * 0.67549032f;
		c = c * -0.73736888f - oldS * -0.67549032f;
	}
}

#line 270
/*
=============
UniformPointsOnHemisphere
=============
*/
void UniformPointsOnHemisphere( unsigned int pointCount, void *points, unsigned int stride )
{
	float deltaDeviate;
	float zDeviate;
	float radius;
	float c, s, oldS;
	float *point;
	int pointIndex;

#line 295
	assert( points );
	assert( stride >= sizeof( vec3_t ) );
#line 286
	deltaDeviate = 1.0f / pointCount;
	zDeviate = deltaDeviate * 0.5f;
	s = 0.0f;
	c = 1.0f;
	for ( pointIndex = 0; pointIndex < pointCount; pointIndex++ )
	{
		radius = I_sqrt( 1.0f - zDeviate * zDeviate );
		point = (float *)points;
		point[0] = radius * c;
		point[1] = radius * s;
		point[2] = zDeviate;
		points = (byte *)points + stride;
		zDeviate += deltaDeviate;
		oldS = s;
		s = s * -0.73736888f - c * 0.67549032f;
		c = c * -0.73736888f - oldS * -0.67549032f;
	}
}

#line 309
/*
=============
UniformPointsOnSphere
=============
*/
void UniformPointsOnSphere( unsigned int pointCount, void *points, unsigned int stride )
{
	float deltaDeviate;
	float zDeviate;
	float z;
	float radius;
	float c, s, oldS;
	float *point;
	int pointIndex;

#line 335
	assert( points );
	assert( stride >= sizeof( vec3_t ) );
#line 326
	deltaDeviate = 1.0f / pointCount;
	zDeviate = deltaDeviate * 0.5f;
	s = 0.0f;
	c = 1.0f;
	for ( pointIndex = 0; pointIndex < pointCount; pointIndex++ )
	{
		z = 2.0f * zDeviate - 1.0f;
		radius = I_sqrt( 1.0f - z * z );
		point = (float *)points;
		point[0] = radius * c;
		point[1] = radius * s;
		point[2] = z;
		points = (byte *)points + stride;
		zDeviate += deltaDeviate;
		oldS = s;
		s = s * -0.73736888f - c * 0.67549032f;
		c = c * -0.73736888f - oldS * -0.67549032f;
	}
}

/*
=============
LinearTrack
=============
*/
float LinearTrack( float tgt, float cur, float rate, float deltaTime )
{
	float err;
	float step;

	err = tgt - cur;
	if ( err > 0 )
		step = rate * deltaTime;
	else
		step = -rate * deltaTime;
	if ( I_fabs( err ) > 0.001f )
	{
		if ( I_fabs( err ) < I_fabs( step ) )
			return tgt;
		return cur + step;
	}
	return tgt;
}

/*
=============
DiffTrack
=============
*/
/*
=============
LinearTrackAngle
=============
*/
float LinearTrackAngle( float tgt, float cur, float rate, float deltaTime )
{
	float angle;

	while ( tgt - cur > 180.0f )
		tgt -= 360.0f;
	while ( tgt - cur < -180.0f )
		tgt += 360.0f;
	angle = LinearTrack( tgt, cur, rate, deltaTime ) * (1.0f / 360.0f);
	return (angle - floorf( angle + 0.5f )) * 360.0f;
}

float DiffTrack( float tgt, float cur, float rate, float deltaTime )
{
	float err;
	float step;

	err = tgt - cur;
	step = err * rate * deltaTime;
	if ( I_fabs( err ) > 0.001f )
	{
		if ( I_fabs( err ) < I_fabs( step ) )
			return tgt;
		return cur + step;
	}
	return tgt;
}

/*
=============
GraphGetValueFromFraction
=============
*/
#line 447
/*
=============
DiffTrackAngle
=============
*/
float DiffTrackAngle( float tgt, float cur, float rate, float deltaTime )
{
	float angle;

	while ( tgt - cur > 180.0f )
		tgt -= 360.0f;
	while ( tgt - cur < -180.0f )
		tgt += 360.0f;
	angle = DiffTrack( tgt, cur, rate, deltaTime ) * (1.0f / 360.0f);
	return (angle - floorf( angle + 0.5f )) * 360.0f;
}

float GraphGetValueFromFraction( int knotCount, const float (*knots)[2], float fraction )
{
	int knotIndex;
	float adjustedFrac;
	float result;

	result = -1.0f;
#line 460 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( knots );
#line 461 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assertWithInt( knotCount >= 2, knotCount );
#line 462 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assertWithFloat( fraction >= 0.0f && fraction <= 1.0f, fraction );
#line 463 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assertWithFloat( knots[knotCount - 1][0] == 1.0f, knots[knotCount - 1][0] );

	for ( knotIndex = 1; knotIndex < knotCount; ++knotIndex )
	{
		if ( fraction <= knots[knotIndex][0] )
		{
			adjustedFrac = (fraction - knots[knotIndex - 1][0]) / (knots[knotIndex][0] - knots[knotIndex - 1][0]);

#line 471 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
			assertWithFloat( adjustedFrac >= 0.0f && adjustedFrac <= 1.0f, adjustedFrac );
#line 472 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
			assertWithFloat( knots[knotIndex - 1][1] >= 0.0f && knots[knotIndex - 1][1] <= 1.0f, knots[knotIndex - 1][1] );
#line 473 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
			assertWithFloat( knots[knotIndex][1] >= 0.0f && knots[knotIndex][1] <= 1.0f, knots[knotIndex][1] );

			result = knots[knotIndex - 1][1] + adjustedFrac * (knots[knotIndex][1] - knots[knotIndex - 1][1]);
			break;
		}
	}

#line 480 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assertWithFloat( result >= 0.0f && result <= 1.0f, result );
	return result;
}

/*
=============
Q_log2
=============
*/
int Q_log2( int val ) {
	int answer;

	answer = 0;
	while ( ( val >>= 1 ) != 0 ) {
		answer++;
	}
	return answer;
}

/*
=============
Q_acos
=============
*/
float Q_acos( float c ) {
	float angle;

	angle = acos( c );
	if ( angle > M_PI ) {
		return M_PI;
	}
	if ( angle < -M_PI ) {
		return M_PI;
	}
	return angle;
}

/*
=============
ClampChar
=============
*/
signed char ClampChar( int i ) {
	if ( i < -128 ) {
		return -128;
	}
	if ( i > 127 ) {
		return 127;
	}
	return i;
}

/*
=============
ClampShort
=============
*/
signed short ClampShort( int i ) {
	if ( i < -32768 ) {
		return -32768;
	}
	if ( i > 32767 ) {
		return 32767;
	}
	return i;
}

/*
=============
DirToByte
=============
*/
byte DirToByte( const vec3_t dir ) {
	byte i, best;
	float d, bestd;

	if ( !dir ) {
		return 0;
	}

	bestd = 0;
	best = 0;
	for ( i = 0 ; i < NUMVERTEXNORMALS ; i++ ) {
		d = Vec3Dot( dir, bytedirs[i] );
		if ( d > bestd ) {
			bestd = d;
			best = i;
		}
	}

	return best;
}

/*
=============
ByteToDir
=============
*/
void ByteToDir( int b, vec3_t dir ) {
	if ( b < 0 || b >= NUMVERTEXNORMALS ) {
		const vec3_t zero = { 0.0f, 0.0f, 0.0f }; Vec3Copy( zero, dir );
		return;
	}
	Vec3Copy( bytedirs[b], dir );
}

/*
=============
VecNCompareCustomEpsilon
=============
*/
int VecNCompareCustomEpsilon( const float *v0, const float *v1, float epsilon, int coordCount )
{
	int i;

	for ( i = 0; i < coordCount; i++ )
	{
		if ( (v0[i] - v1[i]) * (v0[i] - v1[i]) > epsilon * epsilon )
			return 0;
	}
	return 1;
}

/*
=============
Vec3Distance
=============
*/
/*
=============
Vec3DistanceSq
=============
*/
float Vec3DistanceSq( const vec3_t p1, const vec3_t p2 ) {
	vec3_t delta;

	Vec3Sub( p2, p1, delta );
	return delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2];
}

/*
=============
Vec3DistanceSqToSegment
=============
*/
float Vec3DistanceSqToSegment( const vec3_t point, const vec3_t start, const vec3_t dir, float length )
{
	vec3_t delta;
	vec3_t closest;
	float dot;
	float distSq;

	Vec3Sub( point, start, delta );
	dot = Vec3Dot( delta, dir );
	dot = I_fclamp( dot, 0.0f, length );
	Vec3Mad( start, dot, dir, closest );
	distSq = Vec3DistanceSq( point, closest );
	return distSq;
}

/*
=============
Vec2Distance
=============
*/
float Vec2Distance( const vec3_t p1, const vec3_t p2 ) {
	float delta[2];

	Vec2Sub( p2, p1, delta );
	return Vec2Length( delta );
}

/*
=============
Vec2DistanceSq
=============
*/
float Vec2DistanceSq( const vec3_t p1, const vec3_t p2 ) {
	float delta[2];

	delta[0] = p2[0] - p1[0];
	delta[1] = p2[1] - p1[1];
	return delta[1] * delta[1] + delta[0] * delta[0];
}

/*
=============
Vec3MajorAxis
=============
*/
#line 719
int Vec3MajorAxis( const vec3_t dir )
{
	vec3_t sq;
	int axis;

#line 704 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( dir );
#line 725 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	sq[0] = dir[0] * dir[0];
	sq[1] = dir[1] * dir[1];
	sq[2] = dir[2] * dir[2];
	if ( sq[1] > sq[0] )
		axis = 1;
	else
		axis = 0;
	if ( sq[2] > sq[axis] )
		axis = 2;
	return axis;
}

/*
=============
Vec3ProjectionCoords
=============
*/
void Vec3ProjectionCoords( const vec3_t dir, int *xCoord, int *yCoord )
{
	vec3_t sq;

	sq[0] = dir[0] * dir[0];
	sq[1] = dir[1] * dir[1];
	sq[2] = dir[2] * dir[2];
	if ( sq[2] >= sq[0] && sq[2] >= sq[1] )
	{
		if ( dir[2] > 0.0f )
		{
			*xCoord = 0;
			*yCoord = 1;
		}
		else
		{
			*xCoord = 1;
			*yCoord = 0;
		}
	}
	else if ( sq[1] >= sq[0] && sq[1] >= sq[2] )
	{
		if ( dir[1] > 0.0f )
		{
			*xCoord = 2;
			*yCoord = 0;
		}
		else
		{
			*xCoord = 0;
			*yCoord = 2;
		}
	}
	else
	{
		if ( dir[0] > 0.0f )
		{
			*xCoord = 1;
			*yCoord = 2;
		}
		else
		{
			*xCoord = 2;
			*yCoord = 1;
		}
	}
}

/*
=============
Vec2Normalize
=============
*/
float Vec2Normalize( float v[2] ) {
	float length, ilength;

	length = Vec2Length( v );
	ilength = 1.0f / I_fsel( -length, 1.0f, length );
	v[0] *= ilength;
	v[1] *= ilength;
	return length;
#line 806 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
}

#line 827 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"

/*
=============
Vec3NormalizeTo
=============
*/
float Vec3NormalizeTo( const vec3_t v, vec3_t out ) {
	float length, ilength;

	length = Vec3Length( v );
	ilength = 1.0f / I_fsel( -length, 1.0f, length );
	Vec3Scale( v, ilength, out );
	return length;
#line 845 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
}

/*
=============
Vec2NormalizeTo
=============
*/
float Vec2NormalizeTo( const vec2_t v, vec2_t out )
{
	float length;
	float ilength;

	length = Vec2Length( v );
	ilength = 1.0f / I_fsel( -length, 1.0f, length );
	out[0] = v[0] * ilength;
	out[1] = v[1] * ilength;
	return length;
#line 869 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
}

/*
=============
Vec3PackNormalized
=============
*/
/*
=============
Vec3UnpackNormalized
=============
*/
/*
=============
Vec3Max
=============
*/
float Vec3Max(const float value[3])
{
	const float first = I_fsel(value[0] - value[1], value[0], value[1]);
	return I_fsel(first - value[2], first, value[2]);
}

/*
=============
Vec3Rotate
=============
*/
#line 955
void Vec3Rotate( const vec3_t in, const float matrix[3][3], vec3_t out )
{
#line 842 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in != out );
#line 958
	out[0] = in[0] * matrix[0][0] + in[1] * matrix[0][1] + in[2] * matrix[0][2];
	out[1] = in[0] * matrix[1][0] + in[1] * matrix[1][1] + in[2] * matrix[1][2];
	out[2] = in[0] * matrix[2][0] + in[1] * matrix[2][1] + in[2] * matrix[2][2];
}

/*
=============
Vec3RotateTranspose
=============
*/
void Vec3RotateTranspose( const vec3_t in, const float matrix[3][3], vec3_t out )
{
#line 851 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in != out );
#line 971
	out[0] = in[0] * matrix[0][0] + in[1] * matrix[1][0] + in[2] * matrix[2][0];
	out[1] = in[0] * matrix[0][1] + in[1] * matrix[1][1] + in[2] * matrix[2][1];
	out[2] = in[0] * matrix[0][2] + in[1] * matrix[1][2] + in[2] * matrix[2][2];
}

#line 979
/*
=============
RotatePointAroundVector
=============
*/
void RotatePointAroundVector( vec3_t dst, const vec3_t dir, const vec3_t point, float degrees )
{
	float m[3][3];
	float im[3][3];
	float zrot[3][3];
	float tmpmat[3][3];
	float rot[3][3];
	int i;
	vec3_t vr, vup, vf;
	float rad;

#line 876 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( dir[0] || dir[1] || dir[2] );
#line 996 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"

	vf[0] = dir[0];
	vf[1] = dir[1];
	vf[2] = dir[2];

	PerpendicularVector( dir, vr );
	Vec3Cross( vr, vf, vup );

	m[0][0] = vr[0];
	m[1][0] = vr[1];
	m[2][0] = vr[2];

	m[0][1] = vup[0];
	m[1][1] = vup[1];
	m[2][1] = vup[2];

	m[0][2] = vf[0];
	m[1][2] = vf[1];
	m[2][2] = vf[2];

	memcpy( im, m, sizeof( im ) );

	im[0][1] = m[1][0];
	im[0][2] = m[2][0];
	im[1][0] = m[0][1];
	im[1][2] = m[2][1];
	im[2][0] = m[0][2];
	im[2][1] = m[1][2];

	memset( zrot, 0, sizeof( zrot ) );
	zrot[0][0] = zrot[1][1] = zrot[2][2] = 1.0f;

	rad = COM_DEG2RAD( degrees );

#line 911 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( !IS_NAN(rad) );
#line 1031 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	FastSinCos( rad, &zrot[0][1], &zrot[0][0] );

#line 1034
#line 915 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( !IS_NAN(zrot[0][1]) );
#line 1035 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 916 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( !IS_NAN(zrot[0][0]) );
#line 1036 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	zrot[1][0] = -zrot[0][1];
	zrot[1][1] = zrot[0][0];

	MatrixMultiply( m, zrot, tmpmat );
	MatrixMultiply( tmpmat, im, rot );

	for ( i = 0; i < 3; i++ )
	{
		dst[i] = Vec3Dot( rot[i], point );
	}
}

/*
=============
RotateAroundDirection
=============
*/
void RotateAroundDirection( vec3_t axis[3], float yaw ) {
	PerpendicularVector( axis[0], axis[1] );

	if ( yaw ) {
		vec3_t temp;

		Vec3Copy( axis[1], temp );
		RotatePointAroundVector( axis[1], axis[0], temp, yaw );
	}

	Vec3Cross( axis[0], axis[1], axis[2] );
}

/*
=============
MakeNormalVectors
=============
*/
/*
=============
vectoyaw
=============
*/
float vectoyaw( const vec3_t vec ) {
	float yaw;

	if ( vec[1] == 0.0f && vec[0] == 0.0f ) {
		yaw = 0.0f;
	} else {
		yaw = atan2( vec[1], vec[0] ) * 180.0f / M_PI;
		yaw += yaw >= 0.0f ? 0.0f : 360.0f;
	}
	return yaw;
}

/*
=============
vectosignedyaw
=============
*/
#line 1125
float vectosignedyaw( const vec3_t vec )
{
	float yaw;

	if ( vec[1] == 0.0f && vec[0] == 0.0f )
		yaw = 0.0f;
	else
		yaw = atan2( vec[1], vec[0] ) * 180.0f / M_PI;

#line 1007 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( yaw >= -180 );
#line 1135 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 1008 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( yaw <= 180 );
#line 1136 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	return yaw;
}

/*
=============
vectopitch
=============
*/
float vectopitch( const vec3_t vec ) {
	float forward, pitch;

	if ( vec[1] == 0.0f && vec[0] == 0.0f ) {
		if ( -vec[2] >= 0.0f ) {
			pitch = 90.0f;
		} else {
			pitch = 270.0f;
		}
	} else {
		forward = (float)sqrt( vec[0] * vec[0] + vec[1] * vec[1] );
		pitch = atan2( vec[2], forward ) * -180.0f / M_PI;
		pitch += pitch >= 0.0f ? 0.0f : 360.0f;
	}
	return pitch;
}

/*
=============
vectosignedpitch
=============
*/
float vectosignedpitch( const vec3_t vec ) {
	float forward, pitch;

	if ( vec[1] == 0.0f && vec[0] == 0.0f ) {
		if ( -vec[2] >= 0.0f ) {
			pitch = 90.0f;
		} else {
			pitch = -90.0f;
		}
	} else {
		forward = (float)sqrt( vec[0] * vec[0] + vec[1] * vec[1] );
		pitch = atan2( vec[2], forward ) * -180.0f / M_PI;
	}
	return pitch;
}

/*
=============
vectoangles
=============
*/
void vectoangles( const vec3_t value, vec3_t angles ) {
	float forward, yaw, pitch;

	if ( value[1] == 0.0f && value[0] == 0.0f ) {
		yaw = 0.0f;
		pitch = ( -value[2] >= 0.0f ) ? 90.0f : 270.0f;
	} else {
		yaw = atan2( value[1], value[0] ) * 180.0f / M_PI;
		yaw += yaw >= 0.0f ? 0.0f : 360.0f;
		forward = (float)sqrt( value[0] * value[0] + value[1] * value[1] );
		pitch = atan2( value[2], forward ) * -180.0f / M_PI;
		pitch += pitch >= 0.0f ? 0.0f : 360.0f;
	}
	angles[0] = pitch;
	angles[1] = yaw;
	angles[2] = 0.0f;
}

/*
=============
vectosignedangles
=============
*/
void vectosignedangles( const vec3_t value, vec3_t angles ) {
	float forward, yaw, pitch;

	if ( value[1] == 0.0f && value[0] == 0.0f ) {
		yaw = 0.0f;
		pitch = ( -value[2] >= 0.0f ) ? 90.0f : -90.0f;
	} else {
		yaw = atan2( value[1], value[0] ) * 180.0f / M_PI;
		forward = (float)sqrt( value[0] * value[0] + value[1] * value[1] );
		pitch = atan2( value[2], forward ) * -180.0f / M_PI;
	}
	angles[0] = pitch;
	angles[1] = yaw;
	angles[2] = 0.0f;
}

#line 1272 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"

/*
=============
YawVectors
=============
*/
void YawVectors( float yaw, vec3_t forward, vec3_t right ) {
	float angle, s, c;
	angle = yaw * ( M_PI * 2 / 360 );
	FastSinCos( angle, &s, &c );
	if ( forward ) {
		forward[0] = c;
		forward[1] = s;
		forward[2] = 0;
	}
	if ( right ) {
		right[0] = s;
		right[1] = -c;
		right[2] = 0;
	}
}

void YawVectors2D( const float yaw, vec2_t forward, vec2_t right ) {
	float angle, s, c;
	angle = yaw * ( M_PI * 2 / 360 );
	FastSinCos( angle, &s, &c );
	if ( forward ) {
		forward[0] = c;
		forward[1] = s;
	}
	if ( right ) {
		right[0] = s;
		right[1] = -c;
	}
}

void PerpendicularVector( const vec3_t src, vec3_t dst );
void Vec3Basis_LeftHanded(const vec3_t forward, vec3_t right, vec3_t up)
{
	PerpendicularVector(forward, up);
	Vec3Cross(forward, up, right);
}

void Vec3Basis_RightHanded(const vec3_t forward, vec3_t left, vec3_t up)
{
	PerpendicularVector(forward, up);
	Vec3Cross(up, forward, left);
}


/*
=============
PerpendicularVector
=============
*/
#line 1348
void PerpendicularVector( const vec3_t src, vec3_t dst )
{
	vec3_t srcSq;
	int axis;
	float scale;

#line 1198 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assertMsg( Vec3IsNormalized( src ), va( "(%g %g %g) len %g", src[0], src[1], src[2], Vec3Length( src ) ) );
#line 1355

	srcSq[0] = src[0] * src[0];
	srcSq[1] = src[1] * src[1];
	srcSq[2] = src[2] * src[2];
	axis = srcSq[1] < srcSq[0];
	if ( srcSq[2] < srcSq[axis] )
		axis = 2;

	scale = -src[axis];
	Vec3Scale( src, scale, dst );
	dst[axis] += 1.0f;
	Vec3Normalize( dst );
}

void GetPerpendicularViewVector( const vec3_t a, const vec3_t origin,
						 const vec3_t b, vec3_t normal ) {
	vec3_t v1, v2;

	Vec3Sub( a, origin, v1 );
	Vec3Normalize( v1 );
	Vec3Sub( a, b, v2 );
	Vec3Normalize( v2 );
	Vec3Cross( v1, v2, normal );
	Vec3Normalize( normal );
}

/*
=============
ProjectPointOntoVector
=============
*/
void ProjectPointOntoVector( const vec3_t point, const vec3_t vStart, const vec3_t vEnd, vec3_t vProj )
{
	vec3_t pVec, vec;
	float dot;
	float lengthSq;

	Vec3Sub( vEnd, vStart, vec );
	Vec3Sub( point, vStart, pVec );
	dot = Vec3Dot( pVec, vec );
	lengthSq = Vec3LengthSq( vec );
	if ( lengthSq == 0.0f )
	{
		Vec3Copy( vStart, vProj );
	}
	else
	{
		Vec3Mad( vStart, dot / lengthSq, vec, vProj );
	}
}

/*
=============
PointToLineDistSq
=============
*/
#line 1441
float PointToLineDistSq( const vec3_t point, const vec3_t start, const vec3_t end )
{
	vec3_t dir, pVec, proj;
	float dot;
	float segDot;

	Vec3Sub( end, start, dir );
	Vec3Sub( point, start, pVec );
	dot = Vec3Dot( dir, pVec );
	segDot = Vec3LengthSq( dir );
#line 1295 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( segDot );
	Vec3Mad( pVec, -(dot / segDot), dir, proj );
	return Vec3LengthSq( proj );
}

/*
=============
PointToBoxDistSq
=============
*/
float PointToBoxDistSq( const vec3_t point, const vec3_t mins, const vec3_t maxs )
{
	float distSq;
	float delta;
	int axis;

	distSq = 0.0f;
	for ( axis = 0; axis < 3; axis++ )
	{
		delta = mins[axis] - point[axis];
		if ( delta > 0.0f )
		{
			distSq += delta * delta;
			continue;
		}
		delta = point[axis] - maxs[axis];
		if ( delta > 0.0f )
			distSq += delta * delta;
	}
	return distSq;
}

float PointToLineDistSq2D( const vec2_t point, const vec2_t start, const vec2_t end )
{
	vec2_t dir, pVec, proj;
	float dot;
	float segDot;

	Vec2Sub( end, start, dir );
	Vec2Sub( point, start, pVec );
	dot = Vec2Dot( pVec, dir );
	segDot = Vec2LengthSq( dir );
#line 1347 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( segDot );
	Vec2Mad( pVec, -(dot / segDot), dir, proj );
	return Vec2LengthSq( proj );
}

float PointToLineDistSqUsingDir(const vec3_t pt, const vec3_t start, const vec3_t dir)
{
	vec3_t delta;
	float dot;
#line 1358 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( Vec3IsNormalized( dir ) );
	Vec3Sub(pt, start, delta);
	dot = -Vec3Dot(delta, dir);
	Vec3Mad(delta, dot, dir, delta);
	return Vec3LengthSq(delta);
}

void PointOnLineClosestToPoint(const vec3_t pt, const vec3_t start, const vec3_t dir, vec3_t result)
{
	vec3_t delta;
	float dot;
#line 1371
	assert( Vec3IsNormalized( dir ) );
	Vec3Sub(pt, start, delta);
	dot = Vec3Dot(delta, dir);
	Vec3Mad(start, dot, dir, result);
}


void ClosestApproachOfTwoLines(const vec3_t p1, const vec3_t dir1, const vec3_t p2, const vec3_t dir2, float *s, float *t)
{
	vec3_t delta;
	float dir1LenSq, dir2LenSq, negDirDot, deltaDot1, deltaDot2, det, invDet, detEpsilon;
	Vec3Sub(p1, p2, delta);
	dir1LenSq = Vec3LengthSq(dir1);
	dir2LenSq = Vec3LengthSq(dir2);
	negDirDot = -Vec3Dot(dir1, dir2);
	deltaDot1 = Vec3Dot(dir1, delta);
	det = dir1LenSq * dir2LenSq - negDirDot * negDirDot;
	detEpsilon = 0.0001f * I_fabs(dir1LenSq * negDirDot);
	if (det * det > detEpsilon)
	{
		deltaDot2 = -Vec3Dot(dir2, delta);
		invDet = 1.0f / det;
		*s = (negDirDot * deltaDot2 - dir2LenSq * deltaDot1) * invDet;
		*t = (negDirDot * deltaDot1 - dir1LenSq * deltaDot2) * invDet;
	}
	else
	{
#line 1413 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
		assert( dir1LenSq > 0.00001f );
		*s = -deltaDot1 / dir1LenSq;
		*t = 0.0f;
	}
}


const float identityMatrix44[4][4] =
{
	{ 1, 0, 0, 0 },
	{ 0, 1, 0, 0 },
	{ 0, 0, 1, 0 },
	{ 0, 0, 0, 1 }
};

#line 1494
/*
=============
MatrixIdentity33
=============
*/
void MatrixIdentity33( float out[3][3] )
{
#line 1433 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( out );
#line 1502 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	memset( out, 0, sizeof( float[3][3] ) );
	out[0][0] = 1.0f;
	out[1][1] = 1.0f;
	out[2][2] = 1.0f;
}


void MatrixIdentity44( float out[4][4] )
{
#line 1443 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( out );
#line 1512 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	memcpy( out, identityMatrix44, sizeof( identityMatrix44 ) );
}

void MatrixSet44( float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale )
{
	out[0][0] = scale * axis[0][0];
	out[0][1] = scale * axis[0][1];
	out[0][2] = scale * axis[0][2];
	out[0][3] = 0.0f;
	out[1][0] = scale * axis[1][0];
	out[1][1] = scale * axis[1][1];
	out[1][2] = scale * axis[1][2];
	out[1][3] = 0.0f;
	out[2][0] = scale * axis[2][0];
	out[2][1] = scale * axis[2][1];
	out[2][2] = scale * axis[2][2];
	out[2][3] = 0.0f;
	out[3][0] = origin[0];
	out[3][1] = origin[1];
	out[3][2] = origin[2];
	out[3][3] = 1.0f;
}

void MatrixMultiply(float in1[3][3], float in2[3][3], float out[3][3]) {
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] +
				in1[0][2] * in2[2][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] +
				in1[0][2] * in2[2][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] +
				in1[0][2] * in2[2][2];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] +
				in1[1][2] * in2[2][0];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] +
				in1[1][2] * in2[2][1];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] +
				in1[1][2] * in2[2][2];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] +
				in1[2][2] * in2[2][0];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] +
				in1[2][2] * in2[2][1];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] +
				in1[2][2] * in2[2][2];
}

void MatrixMultiplyEquals( const float left[3][3], float inout[3][3] ) {
	vec3_t rows[2];

	rows[0][0] = left[0][0] * inout[0][0] + left[0][1] * inout[1][0] +
		left[0][2] * inout[2][0];
	rows[0][1] = left[0][0] * inout[0][1] + left[0][1] * inout[1][1] +
		left[0][2] * inout[2][1];
	rows[0][2] = left[0][0] * inout[0][2] + left[0][1] * inout[1][2] +
		left[0][2] * inout[2][2];
	rows[1][0] = left[1][0] * inout[0][0] + left[1][1] * inout[1][0] +
		left[1][2] * inout[2][0];
	rows[1][1] = left[1][0] * inout[0][1] + left[1][1] * inout[1][1] +
		left[1][2] * inout[2][1];
	rows[1][2] = left[1][0] * inout[0][2] + left[1][1] * inout[1][2] +
		left[1][2] * inout[2][2];
	inout[2][0] = left[2][0] * inout[0][0] + left[2][1] * inout[1][0] +
		left[2][2] * inout[2][0];
	inout[2][1] = left[2][0] * inout[0][1] + left[2][1] * inout[1][1] +
		left[2][2] * inout[2][1];
	inout[2][2] = left[2][0] * inout[0][2] + left[2][1] * inout[1][2] +
		left[2][2] * inout[2][2];
	Vec3Copy( rows[0], inout[0] );
	Vec3Copy( rows[1], inout[1] );
}

#line 1598
void MatrixMultiply34( const float in1[3][4], const float in2[3][4], float out[3][4] )
{
#line 1532 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in1 != out );
#line 1601 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 1533 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in2 != out );
#line 1602 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2];
	out[0][3] = in1[0][0] * in2[0][3] + in1[0][1] * in2[1][3] + in1[0][2] * in2[2][3] + in1[0][3];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2];
	out[1][3] = in1[1][0] * in2[0][3] + in1[1][1] * in2[1][3] + in1[1][2] * in2[2][3] + in1[1][3];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2];
	out[2][3] = in1[2][0] * in2[0][3] + in1[2][1] * in2[1][3] + in1[2][2] * in2[2][3] + in1[2][3];
}

#line 1625
void MatrixMultiply43( const float in1[4][3], const float in2[4][3], float out[4][3] )
{
#line 1559 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in1 != out );
#line 1628 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 1560 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in2 != out );
#line 1629 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2];
	out[3][0] = in1[3][0] * in2[0][0] + in1[3][1] * in2[1][0] + in1[3][2] * in2[2][0] + in2[3][0];
	out[3][1] = in1[3][0] * in2[0][1] + in1[3][1] * in2[1][1] + in1[3][2] * in2[2][1] + in2[3][1];
	out[3][2] = in1[3][0] * in2[0][2] + in1[3][1] * in2[1][2] + in1[3][2] * in2[2][2] + in2[3][2];
}

#line 1653
void MatrixMultiply44( const float in1[4][4], const float in2[4][4], float out[4][4] )
{
#line 1587 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in1 != out );
#line 1656 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 1588 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in2 != out );
#line 1657 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	out[0][0] = in1[0][0] * in2[0][0] + in1[0][1] * in2[1][0] + in1[0][2] * in2[2][0] + in1[0][3] * in2[3][0];
	out[0][1] = in1[0][0] * in2[0][1] + in1[0][1] * in2[1][1] + in1[0][2] * in2[2][1] + in1[0][3] * in2[3][1];
	out[0][2] = in1[0][0] * in2[0][2] + in1[0][1] * in2[1][2] + in1[0][2] * in2[2][2] + in1[0][3] * in2[3][2];
	out[0][3] = in1[0][0] * in2[0][3] + in1[0][1] * in2[1][3] + in1[0][2] * in2[2][3] + in1[0][3] * in2[3][3];
	out[1][0] = in1[1][0] * in2[0][0] + in1[1][1] * in2[1][0] + in1[1][2] * in2[2][0] + in1[1][3] * in2[3][0];
	out[1][1] = in1[1][0] * in2[0][1] + in1[1][1] * in2[1][1] + in1[1][2] * in2[2][1] + in1[1][3] * in2[3][1];
	out[1][2] = in1[1][0] * in2[0][2] + in1[1][1] * in2[1][2] + in1[1][2] * in2[2][2] + in1[1][3] * in2[3][2];
	out[1][3] = in1[1][0] * in2[0][3] + in1[1][1] * in2[1][3] + in1[1][2] * in2[2][3] + in1[1][3] * in2[3][3];
	out[2][0] = in1[2][0] * in2[0][0] + in1[2][1] * in2[1][0] + in1[2][2] * in2[2][0] + in1[2][3] * in2[3][0];
	out[2][1] = in1[2][0] * in2[0][1] + in1[2][1] * in2[1][1] + in1[2][2] * in2[2][1] + in1[2][3] * in2[3][1];
	out[2][2] = in1[2][0] * in2[0][2] + in1[2][1] * in2[1][2] + in1[2][2] * in2[2][2] + in1[2][3] * in2[3][2];
	out[2][3] = in1[2][0] * in2[0][3] + in1[2][1] * in2[1][3] + in1[2][2] * in2[2][3] + in1[2][3] * in2[3][3];
	out[3][0] = in1[3][0] * in2[0][0] + in1[3][1] * in2[1][0] + in1[3][2] * in2[2][0] + in1[3][3] * in2[3][0];
	out[3][1] = in1[3][0] * in2[0][1] + in1[3][1] * in2[1][1] + in1[3][2] * in2[2][1] + in1[3][3] * in2[3][1];
	out[3][2] = in1[3][0] * in2[0][2] + in1[3][1] * in2[1][2] + in1[3][2] * in2[2][2] + in1[3][3] * in2[3][2];
	out[3][3] = in1[3][0] * in2[0][3] + in1[3][1] * in2[1][3] + in1[3][2] * in2[2][3] + in1[3][3] * in2[3][3];
}

#line 1685
void MatrixTranspose( const float in[3][3], float out[3][3] )
{
#line 1619 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in != out );
#line 1688
	out[0][0] = in[0][0];
	out[0][1] = in[1][0];
	out[0][2] = in[2][0];
	out[1][0] = in[0][1];
	out[1][1] = in[1][1];
	out[1][2] = in[2][1];
	out[2][0] = in[0][2];
	out[2][1] = in[1][2];
	out[2][2] = in[2][2];
}

#line 1701
void MatrixTranspose44( const float in[4][4], float out[4][4] )
{
#line 1635 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in != out );
#line 1704 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	out[0][0] = in[0][0];
	out[0][1] = in[1][0];
	out[0][2] = in[2][0];
	out[0][3] = in[3][0];
	out[1][0] = in[0][1];
	out[1][1] = in[1][1];
	out[1][2] = in[2][1];
	out[1][3] = in[3][1];
	out[2][0] = in[0][2];
	out[2][1] = in[1][2];
	out[2][2] = in[2][2];
	out[2][3] = in[3][2];
	out[3][0] = in[0][3];
	out[3][1] = in[1][3];
	out[3][2] = in[2][3];
	out[3][3] = in[3][3];
}


void MatrixInverse( const float in[3][3], float out[3][3] )
{
	float det;
	float invDet;

#line 1665 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in != out );
	det = in[0][0] * (in[1][1] * in[2][2] - in[1][2] * in[2][1])
		- in[1][0] * (in[0][1] * in[2][2] - in[0][2] * in[2][1])
		+ in[2][0] * (in[0][1] * in[1][2] - in[0][2] * in[1][1]);
#line 1669 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( det );
	invDet = 1.0f / det;
	out[0][0] = (in[1][1] * in[2][2] - in[1][2] * in[2][1]) * invDet;
	out[0][1] = -(in[0][1] * in[2][2] - in[0][2] * in[2][1]) * invDet;
	out[0][2] = (in[0][1] * in[1][2] - in[0][2] * in[1][1]) * invDet;
	out[1][0] = -(in[1][0] * in[2][2] - in[1][2] * in[2][0]) * invDet;
	out[1][1] = (in[0][0] * in[2][2] - in[0][2] * in[2][0]) * invDet;
	out[1][2] = -(in[0][0] * in[1][2] - in[0][2] * in[1][0]) * invDet;
	out[2][0] = (in[1][0] * in[2][1] - in[1][1] * in[2][0]) * invDet;
	out[2][1] = -(in[0][0] * in[2][1] - in[0][1] * in[2][0]) * invDet;
	out[2][2] = (in[0][0] * in[1][1] - in[0][1] * in[1][0]) * invDet;
}

void MatrixInverseOrthogonal43( const float in[4][3], float out[4][3] )
{
	vec3_t origin;

	MatrixTranspose( in, out );
	const vec3_t zero = { 0.0f, 0.0f, 0.0f }; Vec3Sub( zero, in[3], origin );
	MatrixTransformVector( origin, out, out[3] );
}

#line 1772
void MatrixInverse44( const float *mat, float *dst )
{
	float tmp[12];
	float src[16];
	float det;
	int i;

#line 1716 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( mat != dst );
#line 1780 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"

	// transpose matrix
	for ( i = 0; i < 4; i++ )
	{
		src[i] = mat[i * 4];
		src[i + 4] = mat[i * 4 + 1];
		src[i + 8] = mat[i * 4 + 2];
		src[i + 12] = mat[i * 4 + 3];
	}
	// calculate pairs for first 8 elements (cofactors)
	tmp[0] = src[10] * src[15];
	tmp[1] = src[11] * src[14];
	tmp[2] = src[9] * src[15];
	tmp[3] = src[11] * src[13];
	tmp[4] = src[9] * src[14];
	tmp[5] = src[10] * src[13];
	tmp[6] = src[8] * src[15];
	tmp[7] = src[11] * src[12];
	tmp[8] = src[8] * src[14];
	tmp[9] = src[10] * src[12];
	tmp[10] = src[8] * src[13];
	tmp[11] = src[9] * src[12];
	// calculate first 8 elements (cofactors)
	dst[0] = tmp[0] * src[5] + tmp[3] * src[6] + tmp[4] * src[7];
	dst[0] -= tmp[1] * src[5] + tmp[2] * src[6] + tmp[5] * src[7];
	dst[1] = tmp[1] * src[4] + tmp[6] * src[6] + tmp[9] * src[7];
	dst[1] -= tmp[0] * src[4] + tmp[7] * src[6] + tmp[8] * src[7];
	dst[2] = tmp[2] * src[4] + tmp[7] * src[5] + tmp[10] * src[7];
	dst[2] -= tmp[3] * src[4] + tmp[6] * src[5] + tmp[11] * src[7];
	dst[3] = tmp[5] * src[4] + tmp[8] * src[5] + tmp[11] * src[6];
	dst[3] -= tmp[4] * src[4] + tmp[9] * src[5] + tmp[10] * src[6];
	dst[4] = tmp[1] * src[1] + tmp[2] * src[2] + tmp[5] * src[3];
	dst[4] -= tmp[0] * src[1] + tmp[3] * src[2] + tmp[4] * src[3];
	dst[5] = tmp[0] * src[0] + tmp[7] * src[2] + tmp[8] * src[3];
	dst[5] -= tmp[1] * src[0] + tmp[6] * src[2] + tmp[9] * src[3];
	dst[6] = tmp[3] * src[0] + tmp[6] * src[1] + tmp[11] * src[3];
	dst[6] -= tmp[2] * src[0] + tmp[7] * src[1] + tmp[10] * src[3];
	dst[7] = tmp[4] * src[0] + tmp[9] * src[1] + tmp[10] * src[2];
	dst[7] -= tmp[5] * src[0] + tmp[8] * src[1] + tmp[11] * src[2];
	// calculate pairs for second 8 elements (cofactors)
	tmp[0] = src[2] * src[7];
	tmp[1] = src[3] * src[6];
	tmp[2] = src[1] * src[7];
	tmp[3] = src[3] * src[5];
	tmp[4] = src[1] * src[6];
	tmp[5] = src[2] * src[5];
	tmp[6] = src[0] * src[7];
	tmp[7] = src[3] * src[4];
	tmp[8] = src[0] * src[6];
	tmp[9] = src[2] * src[4];
	tmp[10] = src[0] * src[5];
	tmp[11] = src[1] * src[4];
	// calculate second 8 elements (cofactors)
	dst[8] = tmp[0] * src[13] + tmp[3] * src[14] + tmp[4] * src[15];
	dst[8] -= tmp[1] * src[13] + tmp[2] * src[14] + tmp[5] * src[15];
	dst[9] = tmp[1] * src[12] + tmp[6] * src[14] + tmp[9] * src[15];
	dst[9] -= tmp[0] * src[12] + tmp[7] * src[14] + tmp[8] * src[15];
	dst[10] = tmp[2] * src[12] + tmp[7] * src[13] + tmp[10] * src[15];
	dst[10] -= tmp[3] * src[12] + tmp[6] * src[13] + tmp[11] * src[15];
	dst[11] = tmp[5] * src[12] + tmp[8] * src[13] + tmp[11] * src[14];
	dst[11] -= tmp[4] * src[12] + tmp[9] * src[13] + tmp[10] * src[14];
	dst[12] = tmp[2] * src[10] + tmp[5] * src[11] + tmp[1] * src[9];
	dst[12] -= tmp[4] * src[11] + tmp[0] * src[9] + tmp[3] * src[10];
	dst[13] = tmp[8] * src[11] + tmp[0] * src[8] + tmp[7] * src[10];
	dst[13] -= tmp[6] * src[10] + tmp[9] * src[11] + tmp[1] * src[8];
	dst[14] = tmp[6] * src[9] + tmp[11] * src[11] + tmp[3] * src[8];
	dst[14] -= tmp[10] * src[11] + tmp[2] * src[8] + tmp[7] * src[9];
	dst[15] = tmp[10] * src[10] + tmp[4] * src[8] + tmp[9] * src[9];
	dst[15] -= tmp[8] * src[9] + tmp[11] * src[10] + tmp[5] * src[8];

	// calculate determinant
	det = src[0] * dst[0] + src[1] * dst[1] + src[2] * dst[2] + src[3] * dst[3];
#line 1789 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( det );
#line 1853 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"

	// calculate matrix inverse
	det = 1.0f / det;
	for ( i = 0; i < ARRAY_COUNT( src ); i++ )
		dst[i] *= det;
}

#line 1864

#line 1867
/*
=============
MatrixTransformVector44
=============
*/
void MatrixTransformVector44( const vec4_t vec, const float mat[4][4], vec4_t out )
{
#line 1803 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( vec != out );
#line 1875 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	out[0] = vec[0] * mat[0][0] + vec[1] * mat[1][0] + vec[2] * mat[2][0] + vec[3] * mat[3][0];
	out[1] = vec[0] * mat[0][1] + vec[1] * mat[1][1] + vec[2] * mat[2][1] + vec[3] * mat[3][1];
	out[2] = vec[0] * mat[0][2] + vec[1] * mat[1][2] + vec[2] * mat[2][2] + vec[3] * mat[3][2];
	out[3] = vec[0] * mat[0][3] + vec[1] * mat[1][3] + vec[2] * mat[2][3] + vec[3] * mat[3][3];
}


/*
=============
MatrixTransposeTransformVector
=============
*/
void MatrixTransposeTransformVector( const vec3_t in1, const float in2[3][3], vec3_t out )
{
#line 1818 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in1 != out );
#line 1890
	out[0] = in1[0] * in2[0][0] + in1[1] * in2[0][1] + in1[2] * in2[0][2];
	out[1] = in1[0] * in2[1][0] + in1[1] * in2[1][1] + in1[2] * in2[1][2];
	out[2] = in1[0] * in2[2][0] + in1[1] * in2[2][1] + in1[2] * in2[2][2];
}


/*
=============
MatrixTransformVector43
=============
*/
void MatrixTransformVector43( const vec3_t in1, const float in2[4][3], vec3_t out )
{
#line 1832 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in1 != out );
#line 1904 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	out[0] = in1[0] * in2[0][0] + in1[1] * in2[1][0] + in1[2] * in2[2][0] + in2[3][0];
	out[1] = in1[0] * in2[0][1] + in1[1] * in2[1][1] + in1[2] * in2[2][1] + in2[3][1];
	out[2] = in1[0] * in2[0][2] + in1[1] * in2[1][2] + in1[2] * in2[2][2] + in2[3][2];
}


/*
=============
MatrixTransposeTransformVector43
=============
*/
void MatrixTransposeTransformVector43( const vec3_t in1, const float in2[4][3], vec3_t out )
{
	vec3_t temp;

#line 1848 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in1 != out );
#line 1920 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	Vec3Sub( in1, in2[3], temp );
	out[0] = temp[0] * in2[0][0] + temp[1] * in2[0][1] + temp[2] * in2[0][2];
	out[1] = temp[0] * in2[1][0] + temp[1] * in2[1][1] + temp[2] * in2[1][2];
	out[2] = temp[0] * in2[2][0] + temp[1] * in2[2][1] + temp[2] * in2[2][2];
}

/*
=============
MatrixTransformVector43Equals
=============
*/
void MatrixTransformVector43Equals( vec3_t v, const float matrix[4][3] ) {
	vec2_t transformed;

	transformed[0] = v[0] * matrix[0][0] + v[1] * matrix[1][0] +
		v[2] * matrix[2][0] + matrix[3][0];
	transformed[1] = v[0] * matrix[0][1] + v[1] * matrix[1][1] +
		v[2] * matrix[2][1] + matrix[3][1];
	v[2] = v[0] * matrix[0][2] + v[1] * matrix[1][2] +
		v[2] * matrix[2][2] + matrix[3][2];
	v[0] = transformed[0];
	v[1] = transformed[1];
}

/*
=============
VectorAngleMultiply
=============
*/
void VectorAngleMultiply( vec3_t v, float degrees ) {
	float angle, s, c, x;
	angle = degrees * ( M_PI * 2 / 360 );
	FastSinCos( angle, &s, &c );
	x = c * v[0] - s * v[1];
	v[1] = s * v[0] + c * v[1];
	v[0] = x;
}


#line 1969 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"

/*
=============
QuatInverse
=============
*/
void QuatInverse( const vec4_t in, vec4_t out ) {
	out[0] = -in[0];
	out[1] = -in[1];
	out[2] = -in[2];
	out[3] = in[3];
}

/*
=============
QuatToAxis
=============
*/
#line 2000
void QuatToAxis( const vec4_t quat, vec3_t axis[3] )
{
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;
	float ww;
	float magSqr;
	float scale;
	float scaledX, scaledY;

	xx = quat[0] * quat[0];
	yy = quat[1] * quat[1];
	zz = quat[2] * quat[2];
	ww = quat[3] * quat[3];
	magSqr = xx + yy + zz + ww;
#line 1924 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( magSqr > 0.0f );
	scale = 2.0f / magSqr;
	xx *= scale;
	yy *= scale;
	zz *= scale;
	scaledX = scale * quat[0];
	xy = scaledX * quat[1];
	xz = scaledX * quat[2];
	xw = scaledX * quat[3];
	scaledY = scale * quat[1];
	yz = scaledY * quat[2];
	yw = scaledY * quat[3];
	zw = scale * quat[2] * quat[3];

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

/*
=============
UnitQuatToAxis
=============
*/
void UnitQuatToAxis( const float *quat, float axis[3][3] )
{
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;
	float x2, y2, z2;

#line 1962 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assertMsg( Vec4IsNormalized( quat ), va( "%g %g %g %g", quat[0], quat[1], quat[2], quat[3] ) );
	x2 = quat[0] + quat[0];
	xx = x2 * quat[0];
	xy = x2 * quat[1];
	xz = x2 * quat[2];
	xw = x2 * quat[3];
	y2 = quat[1] + quat[1];
	yy = y2 * quat[1];
	yz = y2 * quat[2];
	yw = y2 * quat[3];
	z2 = quat[2] + quat[2];
	zw = z2 * quat[3];
	zz = z2 * quat[2];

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

/*
=============
UnitQuatToForward
=============
*/
void UnitQuatToForward( const float *quat, float *forward )
{
#line 1995 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assertMsg( Vec4IsNormalized( quat ), va( "%g %g %g %g", quat[0], quat[1], quat[2], quat[3] ) );
	forward[0] = 1.0f - 2.0f * (quat[1] * quat[1] + quat[2] * quat[2]);
	forward[1] = 2.0f * (quat[0] * quat[1] + quat[2] * quat[3]);
	forward[2] = 2.0f * (quat[0] * quat[2] - quat[1] * quat[3]);
}

/*
=============
QuatSlerp
=============
*/
void QuatSlerp( const float from[4], const float to[4], float frac, float result[4] )
{
	static const float MYLERPDOTLIMIT = 0.95f;
	float dot;
	bool dotWasNeg;
	float scaleFrom;
	float scaleTo;

	dot = from[0] * to[0] + from[1] * to[1] + from[2] * to[2] + from[3] * to[3];
	if ( dot < 0.0f )
	{
		dotWasNeg = true;
		dot *= -1.0f;
	}
	else
	{
		dotWasNeg = false;
	}
	if ( dot > MYLERPDOTLIMIT )
	{
		scaleFrom = 1.0f - frac;
		scaleTo = frac;
	}
	else
	{
		float theta = acosf( dot );
		float sinTheta = sinf( theta );
		scaleFrom = sinf( 1.0f - theta * frac ) / sinTheta;
		scaleTo = sinf( theta * frac ) / sinTheta;
	}
	if ( dotWasNeg )
	{
		result[0] = from[0] * scaleFrom + ((to[0] * scaleTo) * -1.0f);
		result[1] = from[1] * scaleFrom + ((to[1] * scaleTo) * -1.0f);
		result[2] = from[2] * scaleFrom + ((to[2] * scaleTo) * -1.0f);
		result[3] = from[3] * scaleFrom + ((to[3] * scaleTo) * -1.0f);
	}
	else
	{
		result[0] = from[0] * scaleFrom + to[0] * scaleTo;
		result[1] = from[1] * scaleFrom + to[1] * scaleTo;
		result[2] = from[2] * scaleFrom + to[2] * scaleTo;
		result[3] = from[3] * scaleFrom + to[3] * scaleTo;
	}
}

/*
=============
QuatEigenTrace
=============
*/
float QuatEigenTrace( float *q ) {
	float xx, yy, zz, lengthSquared;

	xx = q[0] * q[0];
	yy = q[1] * q[1];
	zz = q[2] * q[2];
	lengthSquared = xx + yy + zz + q[3] * q[3];
	if ( lengthSquared != 0.0f ) {
		lengthSquared = 1.0f / lengthSquared;
		xx *= lengthSquared;
		yy *= lengthSquared;
		zz *= lengthSquared;
		return xx + yy + zz;
	}
	return 0.0f;
}

/*
=============
AngleEigenTrace
=============
*/
float AngleEigenTrace( float degrees ) {
	double s = sin( degrees * ( M_PI / 180.0f ) );

	return (float)( s * s );
}

/*
=============
QuatRatioEigenTrace
=============
*/
float QuatRatioEigenTrace( float *a, float *b ) {
	vec4_t conj, delta;

	QuatInverse( b, conj );
	QuatMultiply( a, conj, delta );
	return QuatEigenTrace( delta );
}

/*
=============
RotationToYaw
=============
*/
#line 2117
float RotationToYaw( const vec2_t rot )
{
	float xx;
	float r;
	float zz;
	float y;

	xx = rot[0] * rot[0];
	r = rot[1] * rot[1] + xx;
#line 2134 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( r );
#line 2127 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	zz = 2.0f / r;
	y = rot[1] * rot[0] * zz;
	return atan2( y, 1.0f - zz * xx ) * (180.0f / M_PI);
}

/*
=============
PitchToQuat
=============
*/
/*
=============
YawToQuat
=============
*/
/*
=============
RollToQuat
=============
*/
/*
=============
AngleAxisToQuat
=============
*/
void AngleAxisToQuat( float angle, const vec3_t axis, vec4_t quat )
{
	float halfAngle;
	float s;

	halfAngle = angle * (M_PI / 360.0f);
	quat[3] = cosf( halfAngle );
	s = sinf( halfAngle );
	quat[0] = s * axis[0];
	quat[1] = s * axis[1];
	quat[2] = s * axis[2];
}

/*
=============
MatrixRotationX
=============
*/
void MatrixRotationX( float mat[3][3], float angle )
{
	float c, s;

	FastSinCos( angle * (M_PI / 180.0f), &s, &c );
	mat[0][0] = 1.0f;
	mat[0][1] = 0.0f;
	mat[0][2] = 0.0f;
	mat[1][0] = 0.0f;
	mat[1][1] = c;
	mat[1][2] = -s;
	mat[2][0] = 0.0f;
	mat[2][1] = s;
	mat[2][2] = c;
}

/*
=============
MatrixRotationY
=============
*/
void MatrixRotationY( float mat[3][3], float angle )
{
	float c, s;

	FastSinCos( angle * (M_PI / 180.0f), &s, &c );
	mat[0][0] = c;
	mat[0][1] = 0.0f;
	mat[0][2] = s;
	mat[1][0] = 0.0f;
	mat[1][1] = 1.0f;
	mat[1][2] = 0.0f;
	mat[2][0] = -s;
	mat[2][1] = 0.0f;
	mat[2][2] = c;
}

/*
=============
MatrixRotationZ
=============
*/
void MatrixRotationZ( float mat[3][3], float angle )
{
	float c, s;

	FastSinCos( angle * (M_PI / 180.0f), &s, &c );
	mat[0][0] = c;
	mat[0][1] = -s;
	mat[0][2] = 0.0f;
	mat[1][0] = s;
	mat[1][1] = c;
	mat[1][2] = 0.0f;
	mat[2][0] = 0.0f;
	mat[2][1] = 0.0f;
	mat[2][2] = 1.0f;
}

/*
=============
InfinitePerspectiveMatrix
=============
*/
#line 2264
void FinitePerspectiveMatrix( float mtx[4][4], float tanHalfFovX, float tanHalfFovY, float zNear, float zFar )
{
#line 2231 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( mtx );
	vassert( zNear > 0.0f, "%g, %g", zNear, 0.0f );
	vassert( zFar > zNear, "%g, %g", zFar, zNear );
	memset( mtx, 0, sizeof( float[4][4] ) );
	mtx[0][0] = 1.0f / tanHalfFovX;
	mtx[1][1] = 1.0f / tanHalfFovY;
	mtx[2][2] = -zFar / (zNear - zFar);
	mtx[2][3] = 1.0f;
	mtx[3][2] = zNear * zFar / (zNear - zFar);
}

void InfinitePerspectiveMatrix( float mtx[4][4], float tanHalfFovX, float tanHalfFovY, float zNear )
{
#line 2265 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( mtx );
	assert( zNear > 0 );
	memset( mtx, 0, sizeof( float[4][4] ) );
	mtx[0][0] = 0.99951171875f / tanHalfFovX;
	mtx[1][1] = 0.99951171875f / tanHalfFovY;
	mtx[2][2] = 0.99951171875f;
	mtx[2][3] = 1.0f;
	mtx[3][2] = -zNear * 0.99951171875f;
}


#line 2278
/*
=============
OrthographicMatrix
=============
*/
void OrthographicMatrix( float mtx[4][4], float width, float height, float depth )
{
#line 2295 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( mtx );
#line 2286 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2296 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( width != 0 );
#line 2287 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2297 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( height != 0 );
#line 2288 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2298 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( depth != 0 );
#line 2289 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	memset( mtx, 0, sizeof( float[4][4] ) );
	mtx[0][0] = 2.0f / width;
	mtx[1][1] = 2.0f / height;
	mtx[2][2] = 0.5f / depth;
	mtx[3][2] = 0.5f;
	mtx[3][3] = 1.0f;
}

/*
=============
MatrixForViewer
=============
*/
void MatrixForViewer( float mtx[4][4], const vec3_t origin, const vec3_t axis[3] )
{
#line 2316 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( mtx );
#line 2305 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2317 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( origin );
#line 2306 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2318 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( axis );
#line 2307 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	mtx[0][0] = -axis[1][0];
	mtx[1][0] = -axis[1][1];
	mtx[2][0] = -axis[1][2];
	mtx[3][0] = -(origin[0] * mtx[0][0] + origin[1] * mtx[1][0] + origin[2] * mtx[2][0]);
	mtx[0][1] = axis[2][0];
	mtx[1][1] = axis[2][1];
	mtx[2][1] = axis[2][2];
	mtx[3][1] = -(origin[0] * mtx[0][1] + origin[1] * mtx[1][1] + origin[2] * mtx[2][1]);
	mtx[0][2] = axis[0][0];
	mtx[1][2] = axis[0][1];
	mtx[2][2] = axis[0][2];
	mtx[3][2] = -(origin[0] * mtx[0][2] + origin[1] * mtx[1][2] + origin[2] * mtx[2][2]);
	mtx[0][3] = 0.0f;
	mtx[1][3] = 0.0f;
	mtx[2][3] = 0.0f;
	mtx[3][3] = 1.0f;
}

/*
=============
ColorBytes3
=============
*/
/*
=============
ColorBytes4
=============
*/
/*
=============
NormalizeColor
=============
*/
/*
=============
AngleMod
=============
*/
/*
=============
LerpAngle
=============
*/

float LerpAngle( float from, float to, float frac ) {
	return from + frac * AngleNormalize180( to - from );
}

/*
=============
AngleSubtract
=============
*/
inline float AngleSubtract( float a1, float a2 ) {
	return AngleNormalize180( a1 - a2 );
}

/*
=============
AnglesSubtract
=============
*/
void AnglesSubtract( const vec3_t v1, const vec3_t v2, vec3_t v3 ) {
	v3[0] = AngleSubtract( v1[0], v2[0] );
	v3[1] = AngleSubtract( v1[1], v2[1] );
	v3[2] = AngleSubtract( v1[2], v2[2] );
}

/*
=============
AngleNormalize360
=============
*/
float AngleNormalize360( float angle ) {
	float scale;
	float res;

	scale = angle * (1.0f / 360.0f);
	res = (scale - floorf( scale )) * 360.0f;
	return I_fsel( res - 360.0f, res - 360.0f, res );
}

/*
=============
AngleNormalize180
=============
*/


/*
=============
AngleNormalize360Accurate
=============
*/
/*
=============
AngleNormalize180Accurate
=============
*/
/*
=============
AngleDelta
=============
*/
float AngleDelta( float angle1, float angle2 ) {
	return AngleNormalize180( angle1 - angle2 );
}

void AxisToAngles( const vec3_t axis[3], vec3_t angles );
/*
=============
UnitQuatToAngles
=============
*/
void UnitQuatToAngles( const float *quat, float *angles )
{
	float axis[3][3];

	UnitQuatToAxis( quat, axis );
	AxisToAngles( axis, angles );
}


/*
=============
RadiusFromBounds
=============
*/
float RadiusFromBoundsSq( const vec3_t mins, const vec3_t maxs );
float RadiusFromBounds( const vec3_t mins, const vec3_t maxs ) {
	return sqrt( RadiusFromBoundsSq( mins, maxs ) );
}

float RadiusFromBoundsSq( const vec3_t mins, const vec3_t maxs ) {
	int i;
	vec3_t corner;
	float a, b;

	for ( i = 0; i < 3; i++ ) {
		a = fabs( mins[i] );
		b = fabs( maxs[i] );
		corner[i] = a > b ? a : b;
	}
	return Vec3LengthSq( corner );
}

/*
=============
RadiusFromBounds2D
=============
*/
float RadiusFromBounds2DSq( const vec2_t mins, const vec2_t maxs );
float RadiusFromBounds2D( const vec2_t mins, const vec2_t maxs )
{
	return sqrt( RadiusFromBounds2DSq( mins, maxs ) );
}

float RadiusFromBounds2DSq( const vec2_t mins, const vec2_t maxs )
{
	int i;
	vec2_t corner;
	float a, b;

	for ( i = 0; i < 2; i++ )
	{
		a = fabs( mins[i] );
		b = fabs( maxs[i] );
		corner[i] = a > b ? a : b;
	}
	return Vec2LengthSq( corner );
}

/*
=============
ExtendBounds
=============
*/
void ExtendBounds( vec3_t mins, vec3_t maxs, const vec3_t offset )
{
	if ( offset[0] > 0.0f )
		maxs[0] += offset[0];
	else
		mins[0] += offset[0];
	if ( offset[1] > 0.0f )
		maxs[1] += offset[1];
	else
		mins[1] += offset[1];
	if ( offset[2] > 0.0f )
		maxs[2] += offset[2];
	else
		mins[2] += offset[2];
}

/*
=============
ExpandBoundsToWidth
=============
*/
#line 2632
void ExpandBoundsToWidth( vec3_t mins, vec3_t maxs )
{
	vec3_t size;
	float width;
	float diff;

#line 2480 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( maxs[0] >= mins[0] );
#line 2639 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2481 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( maxs[1] >= mins[1] );
#line 2640 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2482 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( maxs[2] >= mins[2] );
#line 2641 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	Vec3Sub( maxs, mins, size );
	width = I_fmax( size[0], size[1] );
	if ( width > size[2] )
	{
		diff = (width - size[2]) * 0.5f;
		mins[2] -= diff;
		maxs[2] += diff;
	}
}

/*
=============
ShrinkBoundsToHeight
=============
*/
void ShrinkBoundsToHeight( vec3_t mins, vec3_t maxs )
{
	vec3_t size;
	float diff;

#line 2502 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	vassert( maxs[0] >= mins[0], "%g, %g", maxs[0], mins[0] );
#line 2503 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	vassert( maxs[1] >= mins[1], "%g, %g", maxs[1], mins[1] );
#line 2504 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	vassert( maxs[2] >= mins[2], "%g, %g", maxs[2], mins[2] );
	Vec3Sub( maxs, mins, size );
	if ( size[0] > size[2] )
	{
		diff = (size[0] - size[2]) * 0.5f;
		mins[0] += diff;
		maxs[0] -= diff;
	}
	if ( size[1] > size[2] )
	{
		diff = (size[1] - size[2]) * 0.5f;
		mins[1] += diff;
		maxs[1] -= diff;
	}
}

/*
=============
ClearBounds
=============
*/
void ClearBounds( vec3_t mins, vec3_t maxs )
{
	mins[0] = 131072.0f;
	mins[1] = 131072.0f;
	mins[2] = 131072.0f;
	maxs[0] = -131072.0f;
	maxs[1] = -131072.0f;
	maxs[2] = -131072.0f;
}

/*
=============
ClearBounds2D
=============
*/
bool IsClearedBounds(const float *mins, const float *maxs)
{
	if ( mins[0] == 131072.0f && mins[1] == 131072.0f && mins[2] == 131072.0f
	    && maxs[0] == -131072.0f && maxs[1] == -131072.0f && maxs[2] == -131072.0f )
		return true;
	return false;
}

void ClearBounds2D( vec2_t mins, vec2_t maxs )
{
	mins[0] = 131072.0f;
	mins[1] = 131072.0f;
	maxs[0] = -131072.0f;
	maxs[1] = -131072.0f;
}

/*
=============
AddPointToBounds
=============
*/
void AddPointToBounds( const vec3_t v, vec3_t mins, vec3_t maxs ) {
	if ( v[0] < mins[0] ) {
		mins[0] = v[0];
	}
	if ( v[0] > maxs[0] ) {
		maxs[0] = v[0];
	}
	if ( v[1] < mins[1] ) {
		mins[1] = v[1];
	}
	if ( v[1] > maxs[1] ) {
		maxs[1] = v[1];
	}
	if ( v[2] < mins[2] ) {
		mins[2] = v[2];
	}
	if ( v[2] > maxs[2] ) {
		maxs[2] = v[2];
	}
}

/*
=============
AddPointToBounds2D
=============
*/
void AddPointToBounds2D( const vec2_t v, vec2_t mins, vec2_t maxs )
{
	if ( v[0] < mins[0] )
		mins[0] = v[0];
	if ( v[0] > maxs[0] )
		maxs[0] = v[0];
	if ( v[1] < mins[1] )
		mins[1] = v[1];
	if ( v[1] > maxs[1] )
		maxs[1] = v[1];
}

/*
=============
PointInBounds
=============
*/
int PointInBounds( const vec3_t v, const vec3_t mins, const vec3_t maxs )
{
#line 2585 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( v );
#line 2758 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2586 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( mins );
#line 2759 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2587 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( maxs );
#line 2760 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	if ( v[0] < mins[0] || v[0] > maxs[0] )
		return 0;
	if ( v[1] < mins[1] || v[1] > maxs[1] )
		return 0;
	if ( v[2] < mins[2] || v[2] > maxs[2] )
		return 0;
	return 1;
}

/*
=============
PointInBounds2D
=============
*/
int PointInBounds2D( const vec2_t v, const vec2_t mins, const vec2_t maxs )
{
#line 2601 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( v );
#line 2777 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2602 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( mins );
#line 2778 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
#line 2603 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( maxs );
#line 2779 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	if ( v[0] < mins[0] || v[0] > maxs[0] )
		return 0;
	if ( v[1] < mins[1] || v[1] > maxs[1] )
		return 0;
	return 1;
}

/*
=============
BoundsOverlap
=============
*/
int BoundsOverlap( const vec3_t mins0, const vec3_t maxs0, const vec3_t mins1, const vec3_t maxs1 )
{
	if ( mins0[0] > maxs1[0] || mins1[0] > maxs0[0] )
		return 0;
	if ( mins0[1] > maxs1[1] || mins1[1] > maxs0[1] )
		return 0;
	if ( mins0[2] > maxs1[2] || mins1[2] > maxs0[2] )
		return 0;
	return 1;
}

/*
=============
BoundsOverlap2D
=============
*/
int BoundsOverlap2D( const vec2_t mins0, const vec2_t maxs0, const vec2_t mins1, const vec2_t maxs1 )
{
	if ( mins0[0] > maxs1[0] || mins1[0] > maxs0[0] )
		return 0;
	if ( mins0[1] > maxs1[1] || mins1[1] > maxs0[1] )
		return 0;
	return 1;
}

/*
=============
BoundsOverlapEpsilon
=============
*/
int BoundsOverlapEpsilon( const vec3_t mins0, const vec3_t maxs0, const vec3_t mins1, const vec3_t maxs1, float epsilon )
{
	if ( mins0[0] > maxs1[0] + epsilon || mins1[0] > maxs0[0] + epsilon )
		return 0;
	if ( mins0[1] > maxs1[1] + epsilon || mins1[1] > maxs0[1] + epsilon )
		return 0;
	if ( mins0[2] > maxs1[2] + epsilon || mins1[2] > maxs0[2] + epsilon )
		return 0;
	return 1;
}

/*
=============
BoundsOverlapEpsilon2D
=============
*/
int BoundsOverlapEpsilon2D( const vec2_t mins0, const vec2_t maxs0, const vec2_t mins1, const vec2_t maxs1, float epsilon )
{
	if ( mins0[0] > maxs1[0] + epsilon || mins1[0] > maxs0[0] + epsilon )
		return 0;
	if ( mins0[1] > maxs1[1] + epsilon || mins1[1] > maxs0[1] + epsilon )
		return 0;
	return 1;
}

/*
=============
ExpandBounds
=============
*/
void ExpandBounds( const vec3_t mins, const vec3_t maxs, vec3_t outMins, vec3_t outMaxs ) {
	int i;

	for ( i = 0; i < 3; i++ ) {
		if ( outMins[i] > mins[i] ) {
			outMins[i] = mins[i];
		}
		if ( outMaxs[i] < maxs[i] ) {
			outMaxs[i] = maxs[i];
		}
	}
}

/*
=============
ExpandBounds2D
=============
*/
void ExpandBounds2D( const vec2_t mins, const vec2_t maxs, vec2_t outMins, vec2_t outMaxs )
{
	if ( outMins[0] > mins[0] )
		outMins[0] = mins[0];
	if ( outMaxs[0] < maxs[0] )
		outMaxs[0] = maxs[0];
	if ( outMins[1] > mins[1] )
		outMins[1] = mins[1];
	if ( outMaxs[1] < maxs[1] )
		outMaxs[1] = maxs[1];
}

/*
=============
GetRotatedBounds
=============
*/
float BoundsVolume(const float *mins, const float *maxs)
{
	return (maxs[0] - mins[0]) * (maxs[1] - mins[1]) * (maxs[2] - mins[2]);
}

void GetRotatedBounds( const vec3_t baseBounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t rotatedBounds[2] )
{
	int axisIndex;
	int offset;

	for ( axisIndex = 0; axisIndex < 3; axisIndex++ )
	{
		rotatedBounds[0][axisIndex] = origin[axisIndex];
		rotatedBounds[1][axisIndex] = origin[axisIndex];

		offset = *(int *)&axis[0][axisIndex] < 0 ? sizeof( vec3_t ) : 0;
		rotatedBounds[0][axisIndex] += *(const float *)( (const char *)&baseBounds[0][0] + offset ) * axis[0][axisIndex];
		rotatedBounds[1][axisIndex] += *(const float *)( (const char *)&baseBounds[1][0] - offset ) * axis[0][axisIndex];

		offset = *(int *)&axis[1][axisIndex] < 0 ? sizeof( vec3_t ) : 0;
		rotatedBounds[0][axisIndex] += *(const float *)( (const char *)&baseBounds[0][1] + offset ) * axis[1][axisIndex];
		rotatedBounds[1][axisIndex] += *(const float *)( (const char *)&baseBounds[1][1] - offset ) * axis[1][axisIndex];

		offset = *(int *)&axis[2][axisIndex] < 0 ? sizeof( vec3_t ) : 0;
		rotatedBounds[0][axisIndex] += *(const float *)( (const char *)&baseBounds[0][2] + offset ) * axis[2][axisIndex];
		rotatedBounds[1][axisIndex] += *(const float *)( (const char *)&baseBounds[1][2] - offset ) * axis[2][axisIndex];
	}
}

/*
=============
ExpandRotatedBounds
=============
*/
/*
=============
AxisClear
=============
*/

void AxisClear( vec3_t axis[3] ) {
	axis[0][0] = 1;
	axis[0][1] = 0;
	axis[0][2] = 0;
	axis[1][0] = 0;
	axis[1][1] = 1;
	axis[1][2] = 0;
	axis[2][0] = 0;
	axis[2][1] = 0;
	axis[2][2] = 1;
}

#line 2934
/*
=============
AxisCopy
=============
*/
void AxisCopy( const vec3_t in[3], vec3_t out[3] ) {
	Vec3Copy( in[0], out[0] );
	Vec3Copy( in[1], out[1] );
	Vec3Copy( in[2], out[2] );
}


/*
=============
AxisTranspose
=============
*/
#line 2902
void AxisTranspose( const vec3_t in[3], vec3_t out[3] )
{
#line 2757 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assert( in != out );
#line 2905
	out[0][0] = in[0][0];
	out[0][1] = in[1][0];
	out[0][2] = in[2][0];
	out[1][0] = in[0][1];
	out[1][1] = in[1][1];
	out[1][2] = in[2][1];
	out[2][0] = in[0][2];
	out[2][1] = in[1][2];
	out[2][2] = in[2][2];
}

/*
=============
AxisTransformVector
=============
*/
void AxisTransformVector( const vec3_t axis[3], float x, float y, float z, vec3_t out )
{
	out[0] = x * axis[0][0] + y * axis[1][0] + z * axis[2][0];
	out[1] = x * axis[0][1] + y * axis[1][1] + z * axis[2][1];
	out[2] = x * axis[0][2] + y * axis[1][2] + z * axis[2][2];
}

void AxisTransformVec3(const float axes[3][3], const float vec[3], float out[3])
{
	out[0] = axes[0][0] * vec[0] + axes[1][0] * vec[1] + axes[2][0] * vec[2];
	out[1] = axes[0][1] * vec[0] + axes[1][1] * vec[1] + axes[2][1] * vec[2];
	out[2] = axes[0][2] * vec[0] + axes[1][2] * vec[1] + axes[2][2] * vec[2];
}

#line 2939 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"

/*
=============
YawToAxis
=============
*/
void YawToAxis( float yaw, vec3_t axis[3] ) {
	vec3_t right;

	YawVectors( yaw, axis[0], right );
	axis[2][0] = 0;
	axis[2][1] = 0;
	axis[2][2] = 1;
	const vec3_t zero = { 0.0f, 0.0f, 0.0f }; Vec3Sub( zero, right, axis[1] );
}

/*
=============
AxisToAngles
=============
*/
void AxisToAngles( const vec3_t axis[3], vec3_t angles ) {
	vec3_t right;
	float angle, s, c, t, roll;

	// first get the pitch and yaw from the forward vector
	vectoangles( axis[0], angles );

	// now get the roll from the right vector, reverse-rotated by yaw then pitch
	Vec3Copy( axis[1], right );

	angle = COM_DEG2RAD( -angles[1] );
	FastSinCos( angle, &s, &c );
	t        = c * right[0] - s * right[1];
	right[1] = c * right[1] + s * right[0];

	angle = COM_DEG2RAD( -angles[0] );
	FastSinCos( angle, &s, &c );
	right[0] = t * c + s * right[2];
	right[2] = c * right[2] - t * s;

	roll = vectosignedpitch( right );
	if ( right[1] < 0.0f ) {
		angles[2] = ( roll < 0.0f ? 180.0f : -180.0f ) + roll;
	} else {
		angles[2] = -roll;
	}
}

/*
=============
AxisToSignedAngles
=============
*/
void AxisToSignedAngles( const vec3_t axis[3], vec3_t angles ) {
	vec3_t right;
	float angle, s, c, t, roll;

	// first get the pitch and yaw from the forward vector
	vectosignedangles( axis[0], angles );

	// now get the roll from the right vector, reverse-rotated by yaw then pitch
	Vec3Copy( axis[1], right );

	angle = COM_DEG2RAD( -angles[1] );
	FastSinCos( angle, &s, &c );
	t        = c * right[0] - s * right[1];
	right[1] = c * right[1] + s * right[0];

	angle = COM_DEG2RAD( -angles[0] );
	FastSinCos( angle, &s, &c );
	right[0] = t * c + s * right[2];
	right[2] = c * right[2] - t * s;

	roll = vectosignedpitch( right );
	if ( right[1] < 0.0f ) {
		angles[2] = ( roll < 0.0f ? 180.0f : -180.0f ) + roll;
	} else {
		angles[2] = -roll;
	}
}

/*
=============
IntersectPlanes
=============
*/
int IntersectPlanes( const float *plane[3], vec3_t xyz )
{
	double determinantTerm[3];
	double determinant;
	double invDeterminant;

	determinantTerm[0] = (plane[2][2] * plane[1][1] - plane[2][1] * plane[1][2]) * plane[0][0];
	determinantTerm[1] = (plane[2][1] * plane[0][2] - plane[2][2] * plane[0][1]) * plane[1][0];
	determinantTerm[2] = (plane[1][2] * plane[0][1] - plane[1][1] * plane[0][2]) * plane[2][0];
	determinant = determinantTerm[0] + determinantTerm[1] + determinantTerm[2];
	if ( fabs( determinant ) < 0.001f )
		return 0;
	invDeterminant = 1.0 / determinant;

	determinantTerm[0] = (plane[2][2] * plane[1][1] - plane[2][1] * plane[1][2]) * plane[0][3];
	determinantTerm[1] = (plane[2][1] * plane[0][2] - plane[2][2] * plane[0][1]) * plane[1][3];
	determinantTerm[2] = (plane[1][2] * plane[0][1] - plane[1][1] * plane[0][2]) * plane[2][3];
	xyz[0] = (float)((determinantTerm[0] + determinantTerm[1] + determinantTerm[2]) * invDeterminant);

	determinantTerm[0] = (plane[1][2] * plane[2][0] - plane[2][2] * plane[1][0]) * plane[0][3];
	determinantTerm[1] = (plane[2][2] * plane[0][0] - plane[2][0] * plane[0][2]) * plane[1][3];
	determinantTerm[2] = (plane[1][0] * plane[0][2] - plane[0][0] * plane[1][2]) * plane[2][3];
	xyz[1] = (float)((determinantTerm[0] + determinantTerm[1] + determinantTerm[2]) * invDeterminant);

	determinantTerm[0] = (plane[2][1] * plane[1][0] - plane[2][0] * plane[1][1]) * plane[0][3];
	determinantTerm[1] = (plane[2][0] * plane[0][1] - plane[0][0] * plane[2][1]) * plane[1][3];
	determinantTerm[2] = (plane[0][0] * plane[1][1] - plane[0][1] * plane[1][0]) * plane[2][3];
	xyz[2] = (float)((determinantTerm[0] + determinantTerm[1] + determinantTerm[2]) * invDeterminant);
	return 1;
}

/*
=============
SnapPointToIntersectingPlanes
=============
*/
void SnapPointToIntersectingPlanes( const float *planes[3], vec3_t xyz, float snapGrid, float snapEpsilon )
{
	int axis;
	int planeIndex;
	vec3_t snapped;
	float baseError;
	float snapError;
	float maxBaseError;
	float maxSnapError;
	float rounded;

	for ( axis = 0; axis < 3; axis++ )
	{
		rounded = ftol( xyz[axis] / snapGrid ) * snapGrid;
		if ( I_fabs( rounded - xyz[axis] ) < snapEpsilon )
			snapped[axis] = rounded;
		else
			snapped[axis] = xyz[axis];
	}

	if ( Vec3Compare( snapped, xyz ) )
		return;

	maxSnapError = 0.0f;
	maxBaseError = snapEpsilon;
	for ( planeIndex = 0; planeIndex < 3; planeIndex++ )
	{
		snapError = I_fabs( Vec3Dot( planes[planeIndex], snapped ) - planes[planeIndex][3] );
		if ( maxSnapError < snapError )
			maxSnapError = snapError;
		baseError = I_fabs( Vec3Dot( planes[planeIndex], xyz ) - planes[planeIndex][3] );
		if ( maxBaseError < baseError )
			maxBaseError = baseError;
	}

	if ( maxSnapError < maxBaseError )
		Vec3Copy( snapped, xyz );
}

/*
=============
SnapPointToPlanes
=============
*/
void SnapPointToPlanes( const float (*planes)[4], int planeCount, vec3_t xyz, float snapGrid, float snapEpsilon )
{
	int axis;
	int planeIndex;
	vec3_t snapped;
	float dist;
	float baseError;
	float snapError;
	float maxBaseError;
	float maxSnapError;
	float rounded;

	for ( planeIndex = 0; planeIndex < planeCount; planeIndex++ )
	{
		dist = Vec3Dot( planes[planeIndex], xyz ) - planes[planeIndex][3];
		if ( dist <= snapEpsilon && -snapEpsilon <= dist )
			Vec3Mad( xyz, -dist, planes[planeIndex], xyz );
	}

	for ( axis = 0; axis < 3; axis++ )
	{
		rounded = ftol( xyz[axis] / snapGrid ) * snapGrid;
		if ( I_fabs( rounded - xyz[axis] ) < snapEpsilon )
			snapped[axis] = rounded;
		else
			snapped[axis] = xyz[axis];
	}

	if ( Vec3Compare( snapped, xyz ) )
		return;

	maxSnapError = 0.0f;
	maxBaseError = snapEpsilon;
	for ( planeIndex = 0; planeIndex < planeCount; planeIndex++ )
	{
		snapError = I_fabs( Vec3Dot( planes[planeIndex], snapped ) - planes[planeIndex][3] );
		if ( maxSnapError < snapError )
			maxSnapError = snapError;
		baseError = I_fabs( Vec3Dot( planes[planeIndex], snapped ) - planes[planeIndex][3] );
		if ( maxBaseError < baseError )
			maxBaseError = baseError;
	}

	if ( maxSnapError < maxBaseError )
		Vec3Copy( snapped, xyz );
}

/*
=============
WindingContainsCoplanarPoint
=============
*/
int ProjectedWindingContainsCoplanarPoint( const vec3_t *verts, int vertCount, int x, int y, const vec3_t point )
{
	int vertIndex;
	int vertIndexPrev;
	vec2_t edgeNormal;
	vec2_t pointDelta;
	float projectionDist;

	vertIndexPrev = vertCount - 1;
	for ( vertIndex = 0; vertIndex < vertCount; ++vertIndex )
	{
		edgeNormal[0] = verts[vertIndex][y] - verts[vertIndexPrev][y];
		edgeNormal[1] = verts[vertIndexPrev][x] - verts[vertIndex][x];
		pointDelta[0] = point[x] - verts[vertIndexPrev][x];
		pointDelta[1] = point[y] - verts[vertIndexPrev][y];
		projectionDist = Vec2Dot( pointDelta, edgeNormal );
		if ( projectionDist < 0.0f )
			return 0;
		vertIndexPrev = vertIndex;
	}
	return 1;
}

int ProjectedWindingContainsCoplanarPointEpsilon( const vec3_t *verts, int vertCount, int x, int y, const vec3_t point, float epsilon )
{
	int vertIndex;
	int vertIndexPrev;
	vec2_t edgeNormal;
	vec2_t pointDelta;
	float projectionDist;

	vertIndexPrev = vertCount - 1;
	for ( vertIndex = 0; vertIndex < vertCount; ++vertIndex )
	{
		edgeNormal[0] = verts[vertIndex][y] - verts[vertIndexPrev][y];
		edgeNormal[1] = verts[vertIndexPrev][x] - verts[vertIndex][x];
		pointDelta[0] = point[x] - verts[vertIndexPrev][x];
		pointDelta[1] = point[y] - verts[vertIndexPrev][y];
		projectionDist = Vec2Dot( pointDelta, edgeNormal );
		if ( projectionDist < 0.0f && projectionDist * projectionDist > Vec2LengthSq( edgeNormal ) * epsilon )
			return 0;
		vertIndexPrev = vertIndex;
	}
	return 1;
}

/*
=============
ProjectedWindingSegmentFractionToEdge
=============
*/
int ProjectedWindingSegmentFractionToEdge( const float (*verts)[3], int vertCount, int axisX, int axisY, const float *start, const float *end, float *outFrac )
{
	int vertIndex;
	int vertIndexPrev;
	float edgeNormal[2];
	float delta0[2];
	float delta1[2];
	float d0, d1;
	float bestFraction;
	int hit;

	bestFraction = 3.402823466e+38F;
	hit = 0;
	vertIndexPrev = vertCount - 1;
	for ( vertIndex = 0; vertIndex < vertCount; vertIndexPrev = vertIndex++ )
	{
		edgeNormal[0] = verts[vertIndex][axisY] - verts[vertIndexPrev][axisY];
		edgeNormal[1] = verts[vertIndexPrev][axisX] - verts[vertIndex][axisX];
		delta0[0] = start[axisX] - verts[vertIndexPrev][axisX];
		delta0[1] = start[axisY] - verts[vertIndexPrev][axisY];
		d0 = Vec2Dot( delta0, edgeNormal );
		if ( d0 < 0.0f )
		{
			delta1[0] = end[axisX] - verts[vertIndexPrev][axisX];
			delta1[1] = end[axisY] - verts[vertIndexPrev][axisY];
			d1 = Vec2Dot( delta1, edgeNormal );
			if ( !(d1 < 0.0f) )
			{
				float frac = d1 / (d1 - d0);
				bestFraction = I_fmin( frac, bestFraction );
				hit = 1;
			}
		}
	}
	*outFrac = bestFraction;
	return hit;
}

/*
=============
PlaneFromPoints
=============
*/
qboolean PlaneFromPoints( vec4_t plane, const vec3_t a, const vec3_t b, const vec3_t c )
{
	vec3_t d1, d2;
	float lenSq;
	float len;

	Vec3Sub( b, a, d1 );
	Vec3Sub( c, a, d2 );
	Vec3Cross( d2, d1, plane );
	lenSq = Vec3LengthSq( plane );
	if ( lenSq < 2.0f )
	{
		if ( lenSq == 0.0f )
			return qfalse;
		if ( lenSq <= Vec3LengthSq( d1 ) * Vec3LengthSq( d2 ) * (0.001f * 0.001f) )
		{
			Vec3Sub( c, b, d1 );
			Vec3Sub( a, b, d2 );
			Vec3Cross( d2, d1, plane );
			if ( lenSq <= Vec3LengthSq( d1 ) * Vec3LengthSq( d2 ) * (0.001f * 0.001f) )
				return qfalse;
		}
	}
	len = I_sqrt( lenSq );
	plane[0] /= len;
	plane[1] /= len;
	plane[2] /= len;
	plane[3] = Vec3Dot( a, plane );
	return qtrue;
}

/*
=============
ProjectPointOnPlane
=============
*/
#line 3233
void ProjectPointOnPlane( const vec3_t p, const vec3_t normal, vec3_t dst )
{
#line 3164 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	assertMsg( Vec3IsNormalized( normal ), va( "(%g %g %g) len %g", normal[0], normal[1], normal[2], Vec3Length( normal ) ) );
	Vec3Mad( p, -Vec3Dot( normal, p ), normal, dst );
}

/*
=============
SetPlaneSignbits
=============
*/
#pragma warning( disable: 4035 )
#ifndef _WIN64
#pragma optimize( "", off )
#line 3399
__declspec( naked ) int BoxOnPlaneSide( vec3_t emins, vec3_t emaxs, struct cplane_s *p )
{
	static int bops_initialized;
	static int Ljmptab[8];

	__asm {

		push ebx
			
		cmp bops_initialized, 1
		je  initialized
		mov bops_initialized, 1
		
		mov Ljmptab[0*4], offset Lcase0
		mov Ljmptab[1*4], offset Lcase1
		mov Ljmptab[2*4], offset Lcase2
		mov Ljmptab[3*4], offset Lcase3
		mov Ljmptab[4*4], offset Lcase4
		mov Ljmptab[5*4], offset Lcase5
		mov Ljmptab[6*4], offset Lcase6
		mov Ljmptab[7*4], offset Lcase7
			
initialized:

		mov edx,dword ptr[4+12+esp]
		mov ecx,dword ptr[4+4+esp]
		xor eax,eax
		mov ebx,dword ptr[4+8+esp]
		mov al,byte ptr[17+edx]
		cmp al,8
		jae Lerror
		fld dword ptr[0+edx]
		fld st(0)
		jmp dword ptr[Ljmptab+eax*4]
Lcase0:
		fmul dword ptr[ebx]
		fld dword ptr[0+4+edx]
		fxch st(2)
		fmul dword ptr[ecx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[4+ebx]
		fld dword ptr[0+8+edx]
		fxch st(2)
		fmul dword ptr[4+ecx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[8+ebx]
		fxch st(5)
		faddp st(3),st(0)
		fmul dword ptr[8+ecx]
		fxch st(1)
		faddp st(3),st(0)
		fxch st(3)
		faddp st(2),st(0)
		jmp LSetSides
Lcase1:
		fmul dword ptr[ecx]
		fld dword ptr[0+4+edx]
		fxch st(2)
		fmul dword ptr[ebx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[4+ebx]
		fld dword ptr[0+8+edx]
		fxch st(2)
		fmul dword ptr[4+ecx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[8+ebx]
		fxch st(5)
		faddp st(3),st(0)
		fmul dword ptr[8+ecx]
		fxch st(1)
		faddp st(3),st(0)
		fxch st(3)
		faddp st(2),st(0)
		jmp LSetSides
Lcase2:
		fmul dword ptr[ebx]
		fld dword ptr[0+4+edx]
		fxch st(2)
		fmul dword ptr[ecx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[4+ecx]
		fld dword ptr[0+8+edx]
		fxch st(2)
		fmul dword ptr[4+ebx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[8+ebx]
		fxch st(5)
		faddp st(3),st(0)
		fmul dword ptr[8+ecx]
		fxch st(1)
		faddp st(3),st(0)
		fxch st(3)
		faddp st(2),st(0)
		jmp LSetSides
Lcase3:
		fmul dword ptr[ecx]
		fld dword ptr[0+4+edx]
		fxch st(2)
		fmul dword ptr[ebx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[4+ecx]
		fld dword ptr[0+8+edx]
		fxch st(2)
		fmul dword ptr[4+ebx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[8+ebx]
		fxch st(5)
		faddp st(3),st(0)
		fmul dword ptr[8+ecx]
		fxch st(1)
		faddp st(3),st(0)
		fxch st(3)
		faddp st(2),st(0)
		jmp LSetSides
Lcase4:
		fmul dword ptr[ebx]
		fld dword ptr[0+4+edx]
		fxch st(2)
		fmul dword ptr[ecx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[4+ebx]
		fld dword ptr[0+8+edx]
		fxch st(2)
		fmul dword ptr[4+ecx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[8+ecx]
		fxch st(5)
		faddp st(3),st(0)
		fmul dword ptr[8+ebx]
		fxch st(1)
		faddp st(3),st(0)
		fxch st(3)
		faddp st(2),st(0)
		jmp LSetSides
Lcase5:
		fmul dword ptr[ecx]
		fld dword ptr[0+4+edx]
		fxch st(2)
		fmul dword ptr[ebx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[4+ebx]
		fld dword ptr[0+8+edx]
		fxch st(2)
		fmul dword ptr[4+ecx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[8+ecx]
		fxch st(5)
		faddp st(3),st(0)
		fmul dword ptr[8+ebx]
		fxch st(1)
		faddp st(3),st(0)
		fxch st(3)
		faddp st(2),st(0)
		jmp LSetSides
Lcase6:
		fmul dword ptr[ebx]
		fld dword ptr[0+4+edx]
		fxch st(2)
		fmul dword ptr[ecx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[4+ecx]
		fld dword ptr[0+8+edx]
		fxch st(2)
		fmul dword ptr[4+ebx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[8+ecx]
		fxch st(5)
		faddp st(3),st(0)
		fmul dword ptr[8+ebx]
		fxch st(1)
		faddp st(3),st(0)
		fxch st(3)
		faddp st(2),st(0)
		jmp LSetSides
Lcase7:
		fmul dword ptr[ecx]
		fld dword ptr[0+4+edx]
		fxch st(2)
		fmul dword ptr[ebx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[4+ecx]
		fld dword ptr[0+8+edx]
		fxch st(2)
		fmul dword ptr[4+ebx]
		fxch st(2)
		fld st(0)
		fmul dword ptr[8+ecx]
		fxch st(5)
		faddp st(3),st(0)
		fmul dword ptr[8+ebx]
		fxch st(1)
		faddp st(3),st(0)
		fxch st(3)
		faddp st(2),st(0)
LSetSides:
		faddp st(2),st(0)
		fcomp dword ptr[12+edx]
		xor ecx,ecx
		fnstsw ax
		fcomp dword ptr[12+edx]
		and ah,1
		xor ah,1
		add cl,ah
		fnstsw ax
		and ah,1
		add ah,ah
		add cl,ah
		pop ebx
		mov eax,ecx
		ret
Lerror:
		int 3
	}
#line 3498
	if ( alwaysfails ) {} else Assert_MyHandler( __FILE__, __LINE__, 1, "BoxOnPlaneSide: invalid signbits for plane" );
	__debugbreak();
}
#pragma optimize( "gty", on )
#endif
#pragma warning( default: 4035 )

/*
=============
IsPosInsideArc
=============
*/
#line 3513
int IsPosInsideArc( const vec3_t pos, float posRadius, const vec3_t arcOrigin, float arcRadius, float arcAngle0, float arcAngle1, float arcHalfHeight )
{
	vec3_t originDelta;
	float distDelta;
	float adjustedDistDelta;
	float posYaw;

	assert( pos );
	assert( arcOrigin );
	Vec3Sub( pos, arcOrigin, originDelta );
	distDelta = Vec2Normalize( originDelta );
	adjustedDistDelta = distDelta - posRadius;
	if ( adjustedDistDelta * adjustedDistDelta > arcRadius * arcRadius )
		return 0;
	if ( pos[2] < arcOrigin[2] - arcHalfHeight || pos[2] > arcOrigin[2] + arcHalfHeight )
		return 0;
	posYaw = AngleNormalize360( vectoyaw( originDelta ) );
	if ( arcAngle0 < arcAngle1 )
	{
		if ( posYaw < arcAngle1 && posYaw > arcAngle0 )
			return 1;
	}
	else if ( posYaw < arcAngle1 || posYaw > arcAngle0 )
	{
		return 1;
	}
	return 0;
}

/*
=============
BoxDistSqrdExceeds
=============
*/
int BoxDistSqrdExceeds( const vec3_t absmin, const vec3_t absmax, const vec3_t org, float fogOpaqueDistSqrd )
{
	vec3_t mins;
	vec3_t maxs;
	float total;
	int i;

	Vec3Sub( absmin, org, mins );
	Vec3Sub( absmax, org, maxs );
	total = 0.0f;
	for ( i = 0; i < 3; i++ )
	{
		if ( mins[i] * maxs[i] <= 0.0f )
			continue;
		float minsSqrd = mins[i] * mins[i];
		float maxsSqrd = maxs[i] * maxs[i];
		total += (maxsSqrd < minsSqrd) ? maxsSqrd : minsSqrd;
	}
	if ( total > fogOpaqueDistSqrd )
		return 1;
	return 0;
}

/*
=============
Q_rint
=============
*/
vec_t Q_rint (vec_t in)
{
	return floor (in + 0.5f);
}

/*
=============
ColorNormalize
=============
*/
vec_t ColorNormalize( const vec3_t in, vec3_t out ) {
	float	max, scale;

	max = in[0];
	if (in[1] > max)
		max = in[1];
	if (in[2] > max)
		max = in[2];

	if (max == 0) {
		out[0] = out[1] = out[2] = 1.0;
		return 0;
	}

	scale = 1.0f / max;

	Vec3Scale(in, scale, out);

	return max;
}

/*
=============
VectorRotateAngles
=============
*/
void VectorRotateAngles( const vec3_t in, const vec3_t angles, vec3_t out ) {
	vec3_t v, r;
	int pair[3][2];
	double s, c;
	int i;

	Vec3Copy( in, v );
	Vec3Copy( v, r );
	pair[0][0] = 1; pair[0][1] = 2;
	pair[1][0] = 2; pair[1][1] = 0;
	pair[2][0] = 0; pair[2][1] = 1;

	for ( i = 0 ; i < 3 ; i++ ) {
		if ( angles[i] != 0.0f ) {
			FastSinCosDouble( (angles[i] * M_PI / 180.0), &s, &c );

			r[pair[i][0]] = (v[pair[i][0]] * c) - (v[pair[i][1]] * s);
			r[pair[i][1]] = (v[pair[i][1]] * c) + (v[pair[i][0]] * s);
		}
		Vec3Copy( r, v );
	}

	Vec3Copy( r, out );
}

void VectorRotateAnglesAroundPoint( const vec3_t point, const vec3_t angles,
							   const vec3_t pivot, vec3_t out ) {
	vec3_t rel, res;

	Vec3Sub( point, pivot, rel );
	VectorRotateAngles( rel, angles, res );
	Vec3Add( res, pivot, out );
}

/*
=============
VectorPolar
=============
*/
void VectorPolar( vec3_t out, float radius, float angle ) {
	float s1, c1, s2, c2;
	FastSinCos( angle, &s1, &c1 );
	FastSinCos( angle, &s2, &c2 );
	out[0] = radius * c1 * c2;
	out[1] = radius * s1 * c2;
	out[2] = radius * s2;
}

/*
=============
PitchForYawOnNormal
=============
*/
#line 3714
float PitchForYawOnNormal( const float fYaw, const vec3_t normal )
{
	float forward[2];

	assert( normal[0] || normal[1] || normal[2] );
	YawVectors2D( fYaw, forward, NULL );
	if ( normal[2] == 0.0f )
		return 270.0f;
	return atan( (normal[0] * forward[0] + normal[1] * forward[1]) / normal[2] ) * 180.0f / 3.14159265358979323846f;
}

#line 3744
void NearestPitchAndYawOnPlane( const vec3_t angles, const vec3_t normal, vec3_t result )
{
	vec3_t forward;
	vec3_t projected;

	assert( normal[0] || normal[1] || normal[2] );
	AngleVectors( angles, forward, NULL, NULL );
	ProjectPointOnPlane( forward, normal, projected );
	vectoangles( projected, result );
}

/*
=============
Rand_Init
=============
*/
void Rand_Init( int seed ) {
	com_randSeed = seed;
}

/*
=============
flrand
=============
*/
float flrand( float lo, float hi ) {
	float value;

	com_randSeed = 214013 * com_randSeed + 2531011;
	value = (unsigned)com_randSeed >> 17;
	value = ( hi - lo ) * value / 32768.0f + lo;
	return value;
}

/*
=============
irand
=============
*/
int irand( int lo, int hi ) {
	com_randSeed = 214013 * com_randSeed + 2531011;
	return (int)( (__int64)( (unsigned)com_randSeed >> 17 ) * ( hi - lo ) >> 15 ) + lo;
}

/*
=============
MatrixTransformVectorQuatTrans
=============
*/
void MatrixTransformVectorQuatTrans( const vec3_t in, const DObjAnimMat *mat, vec3_t out )
{
	LocalMatrixTransformVectorQuatTrans( in, mat, out );
}

/*
=============
ConvertMatToQuat
=============
*/
void AxisToQuat( const float mat[3][3], float out[4] )
{
	float test[4][4];
	float testSizeSq;
	float invLength;
	int best;

	test[0][0] = mat[1][2] - mat[2][1];
	test[0][1] = mat[2][0] - mat[0][2];
	test[0][2] = mat[0][1] - mat[1][0];
	test[0][3] = mat[1][1] + mat[0][0] + mat[2][2] + 1.0f;
	testSizeSq = Vec4LengthSq( test[0] );
	if ( testSizeSq >= 1.0f )
	{
		best = 0;
	}
	else
	{
		test[1][0] = mat[2][0] + mat[0][2];
		test[1][1] = mat[2][1] + mat[1][2];
		test[1][2] = mat[2][2] - mat[1][1] - mat[0][0] + 1.0f;
		test[1][3] = test[0][2];
		testSizeSq = Vec4LengthSq( test[1] );
		if ( testSizeSq >= 1.0f )
		{
			best = 1;
		}
		else
		{
			test[2][0] = mat[0][0] - mat[1][1] - mat[2][2] + 1.0f;
			test[2][1] = mat[1][0] + mat[0][1];
			test[2][2] = test[1][0];
			test[2][3] = test[0][0];
			testSizeSq = Vec4LengthSq( test[2] );
			if ( testSizeSq >= 1.0f )
			{
				best = 2;
			}
			else
			{
				test[3][0] = test[2][1];
				test[3][1] = mat[1][1] - mat[0][0] - mat[2][2] + 1.0f;
				test[3][2] = test[1][1];
				test[3][3] = test[0][1];
				testSizeSq = Vec4LengthSq( test[3] );
#line 3857
				assertWithFloat( testSizeSq >= 1.0f, testSizeSq );
				best = 3;
			}
		}
	}
	assert( testSizeSq );
	invLength = 1.0f / I_sqrt( testSizeSq );
	Vec4Scale( test[best], invLength, out );
}

void AnglesToQuat( const float angles[3], float quat[4] )
{
	float axis[3][3];

	AnglesToAxis( angles, axis );
	AxisToQuat( axis, quat );
}

void QuatLerp( const float qa[4], const float qb[4], float frac, float out[4] )
{
	float dot;

	dot = Vec4Dot( qa, qb );
	if ( dot >= 0.0f )
	{
		out[0] = qa[0] + frac * (qb[0] - qa[0]);
		out[1] = qa[1] + frac * (qb[1] - qa[1]);
		out[2] = qa[2] + frac * (qb[2] - qa[2]);
		out[3] = qa[3] + frac * (qb[3] - qa[3]);
	}
	else
	{
		out[0] = -qb[0];
		out[1] = -qb[1];
		out[2] = -qb[2];
		out[3] = -qb[3];
		out[0] = qa[0] + frac * (out[0] - qa[0]);
		out[1] = qa[1] + frac * (out[1] - qa[1]);
		out[2] = qa[2] + frac * (out[2] - qa[2]);
		out[3] = qa[3] + frac * (out[3] - qa[3]);
	}
}

/*
=============
SinCosDeg
=============
*/
#line 3915
void SinCosDeg( float angle, float *s, float *c )
{
	assert( s );
	assert( c );
	if ( angle < 0.0f )
		angle += 360.0f;
	if ( angle == 0.0f )
	{
		*c = 1.0f;
		*s = 0.0f;
	}
	else if ( angle == 90.0f )
	{
		*c = 0.0f;
		*s = 1.0f;
	}
	else if ( angle == 180.0f )
	{
		*c = -1.0f;
		*s = 0.0f;
	}
	else if ( angle == 270.0f )
	{
		*c = 0.0f;
		*s = -1.0f;
	}
	else
	{
		FastSinCos( angle * (M_PI / 180.0f), s, c );
	}
}

/*
=============
FudgeFloat
=============
*/
float FudgeFloat( float f, int lsbError, int lsbCount )
{
	int unit;
	int mask;
	int low;
	union { float f; int i; } u;

	unit = 1 << lsbCount;
	mask = unit - 1;
	u.f = f;
	low = u.i & mask;
	if ( low <= lsbError )
		u.i -= low;
	else if ( unit - low <= lsbError )
		u.i += unit - low;
	return u.f;
}

/*
=============
SnapFloat
=============
*/
#line 3977
float SnapFloat( float value, float granularity, float epsilon )
{
	float snapped;
	float error;

	assertWithFloat( granularity > 0, granularity );
	assertWithFloat( epsilon > 0, epsilon );
	assertMsg( epsilon < 0.5f / granularity, va( "%g, %g", epsilon, granularity ) );
	value = FudgeFloat( value, 4, 12 );
	snapped = ftol( value * granularity ) / granularity;
	error = I_fabs( snapped - value );
	if ( error <= epsilon )
		return snapped;
	return value;
}


bool CullBoxFromCone( const float coneOrg[3], const float coneDir[3], float cosHalfFov, const float boxCenter[3], const float boxHalfSize[3] )
{
	float cosHalfFovSq;
	float scaledSepAxis[3];
	float dist;
	float deltaMid[3];
	float sinHalfFovSq;
	float scaledSepDist;
	float perpendicular[3];
	float scale;
	float perpLenSq;
	float farCorner[3];

#line 4013
	assert( cosHalfFov >= 0.0f );
	Vec3Sub( boxCenter, coneOrg, deltaMid );
	farCorner[0] = deltaMid[0] - SIGN( coneDir[0] ) * boxHalfSize[0];
	farCorner[1] = deltaMid[1] - SIGN( coneDir[1] ) * boxHalfSize[1];
	farCorner[2] = deltaMid[2] - SIGN( coneDir[2] ) * boxHalfSize[2];
	dist = Vec3Dot( coneDir, farCorner );
	if ( dist >= 0.0f )
		return true;
	Vec3Mad( farCorner, -dist, coneDir, perpendicular );
	perpLenSq = Vec3LengthSq( perpendicular );
	cosHalfFovSq = cosHalfFov * cosHalfFov;
	sinHalfFovSq = 1.0f - cosHalfFovSq;
	if ( perpLenSq * cosHalfFovSq <= dist * dist * sinHalfFovSq )
		return false;
	scale = cosHalfFov / I_sqrt( perpLenSq * sinHalfFovSq );
	Vec3Mad( coneDir, scale, perpendicular, scaledSepAxis );
	scaledSepDist = Vec3Dot( scaledSepAxis, deltaMid );
	scaledSepDist -= I_fabs( scaledSepAxis[0] * boxHalfSize[0] );
	scaledSepDist -= I_fabs( scaledSepAxis[1] * boxHalfSize[1] );
	scaledSepDist -= I_fabs( scaledSepAxis[2] * boxHalfSize[2] );
	if ( scaledSepDist >= 0.0f )
		return true;
	return false;
}

bool CullBoxFromSphere( const vec3_t sphereOrg, float radius, const vec3_t boxCenter, const vec3_t boxHalfSize )
{
	vec3_t distance;

	distance[0] = I_fmax( I_fabs( sphereOrg[0] - boxCenter[0] ) - boxHalfSize[0], 0.0f );
	distance[1] = I_fmax( I_fabs( sphereOrg[1] - boxCenter[1] ) - boxHalfSize[1], 0.0f );
	distance[2] = I_fmax( I_fabs( sphereOrg[2] - boxCenter[2] ) - boxHalfSize[2], 0.0f );
	if ( Vec3LengthSq( distance ) > radius * radius )
		return true;
	return false;
}

bool CullBoxFromConicSectionOfSphere( const float coneOrg[3], const float coneDir[3], float cosHalfFov, float radius, const float boxCenter[3], const float boxHalfSize[3] )
{
	float deltaMid[3];
	float distFromBoxToMid[3];
	float farCorner[3];
	float dist;
	float perpendicular[3];
	float perpLenSq;
	float cosHalfFovSq;
	float sinHalfFovSq;
	float scale;
	float scaledSepAxis[3];
	float scaledSepDist;

#line 4088
	assert( cosHalfFov >= 0.0f );
	Vec3Sub( boxCenter, coneOrg, deltaMid );
	distFromBoxToMid[0] = I_fmax( I_fabs( deltaMid[0] ) - boxHalfSize[0], 0.0f );
	distFromBoxToMid[1] = I_fmax( I_fabs( deltaMid[1] ) - boxHalfSize[1], 0.0f );
	distFromBoxToMid[2] = I_fmax( I_fabs( deltaMid[2] ) - boxHalfSize[2], 0.0f );
	if ( Vec3LengthSq( distFromBoxToMid ) > radius * radius )
		return true;
	farCorner[0] = deltaMid[0] - I_fsel( coneDir[0], 1.0f, -1.0f ) * boxHalfSize[0];
	farCorner[1] = deltaMid[1] - boxHalfSize[1] * I_fsel( coneDir[1], 1.0f, -1.0f );
	farCorner[2] = deltaMid[2] - boxHalfSize[2] * I_fsel( coneDir[2], 1.0f, -1.0f );
	dist = Vec3Dot( coneDir, farCorner );
	if ( dist >= 0.0f )
		return true;
	Vec3Mad( farCorner, -dist, coneDir, perpendicular );
	perpLenSq = Vec3LengthSq( perpendicular );
	cosHalfFovSq = cosHalfFov * cosHalfFov;
	sinHalfFovSq = 1.0f - cosHalfFovSq;
	if ( perpLenSq * cosHalfFovSq <= dist * dist * sinHalfFovSq )
		return false;
	scale = cosHalfFov / I_sqrt( perpLenSq * sinHalfFovSq );
	Vec3Mad( coneDir, scale, perpendicular, scaledSepAxis );
	scaledSepDist = Vec3Dot( scaledSepAxis, deltaMid );
	scaledSepDist -= I_fabs( scaledSepAxis[0] * boxHalfSize[0] );
	scaledSepDist -= I_fabs( scaledSepAxis[1] * boxHalfSize[1] );
	scaledSepDist -= I_fabs( scaledSepAxis[2] * boxHalfSize[2] );
	if ( scaledSepDist >= 0.0f )
		return true;
	return false;
}

bool CullSphereFromCone( const float coneOrg[3], const float coneDir[3], float cosHalfFov, const float sphereCenter[3], float radius )
{
	float delta[3];
	float dist;
	float perpendicular[3];
	float cosHalfFovSq;
	float sinHalfFovSq;
	float discriminant;
	float perpLenSq;

#line 4151
	assert( cosHalfFov >= 0.0f );
	Vec3Sub( sphereCenter, coneOrg, delta );
	dist = Vec3Dot( coneDir, delta );
	if ( dist >= radius )
		return true;
	Vec3Mad( delta, -dist, coneDir, perpendicular );
	cosHalfFovSq = cosHalfFov * cosHalfFov;
	sinHalfFovSq = 1.0f - cosHalfFovSq;
	discriminant = I_sqrt( sinHalfFovSq ) * dist - radius;
	perpLenSq = Vec3LengthSq( perpendicular );
	if ( perpLenSq * cosHalfFovSq >= discriminant * discriminant )
		return true;
	return false;
}

float DistanceFromConeToPoint(const float coneOrg[3], const float coneDir[3], float cosHalfFov, const float point[3])
{
#line 4184 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_math.cpp"
	iassert(cosHalfFov >= 0.0f);
	vec3_t delta;
	Vec3Sub(point, coneOrg, delta);
	float axial = Vec3Dot(delta, coneDir);
	vec3_t perpendicular;
	Vec3Mad(delta, -axial, coneDir, perpendicular);
	float perpendicularDistance = Vec3Length(perpendicular);
	float sinHalfFovSq = 1.0f - cosHalfFov * cosHalfFov;
	float sinHalfFov = sqrt(sinHalfFovSq);
	if (axial > 0.0f && perpendicularDistance * sinHalfFov < axial * cosHalfFov)
		return Vec3Length(delta);
	float sideDistance = axial * sinHalfFov + perpendicularDistance * cosHalfFov;
	return I_fmax(0.0f, sideDistance);
}

float DistanceFromConicSectionOfSphereToPoint( const float coneOrg[3], const float coneDir[3], float cosHalfFov, float radius, const float point[3] )
{
	float delta[3];
	float distSq;
	float dot;
	float perpDist;
	float sinHalfFov;
	float projDist;
	float scale;
	float invScale;
	float dirScale;
	float diff[3];

#line 4219
	assert( cosHalfFov >= 0.0f );
	Vec3Sub( point, coneOrg, delta );
	distSq = Vec3LengthSq( delta );
	dot = Vec3Dot( delta, coneDir );
	perpDist = I_sqrt( distSq - dot * dot );
	sinHalfFov = I_sqrt( 1.0f - cosHalfFov * cosHalfFov );
	if ( dot <= 0.0f )
	{
		float side = sinHalfFov * dot + cosHalfFov * perpDist;
		if ( side <= 0.0f )
		{
			if ( distSq < radius * radius )
				return 0.0f;
			return I_sqrt( distSq ) - radius;
		}
	}
	projDist = sinHalfFov * perpDist - cosHalfFov * dot;
	if ( projDist <= 0.0f )
		return I_sqrt( distSq );
	projDist = I_fmin( projDist, radius );
	scale = (projDist * sinHalfFov) / perpDist;
	invScale = 1.0f - scale;
	dirScale = projDist * cosHalfFov + scale * dot;
	Vec3ScaleMad( dirScale, coneDir, invScale, delta, diff );
	return Vec3Length( diff );
}

void ClosestPointOnConicSectionOfSphereToPoint( const float coneOrg[3], const float coneDir[3], float cosHalfFov, float radius, const float point[3], float closestPoint[3] )
{
	float delta[3];
	float distSq;
	float dot;
	float perpDist;
	float sinHalfFov;
	float projDist;

#line 4279
	assert( cosHalfFov >= 0.0f );
	Vec3Sub( point, coneOrg, delta );
	distSq = Vec3LengthSq( delta );
	dot = Vec3Dot( delta, coneDir );
	perpDist = I_sqrt( distSq - dot * dot );
	sinHalfFov = I_sqrt( 1.0f - cosHalfFov * cosHalfFov );
	if ( dot <= 0.0f )
	{
		float side = sinHalfFov * dot + cosHalfFov * perpDist;
		if ( side <= 0.0f )
		{
			if ( distSq < radius * radius )
			{
				Vec3Copy( point, closestPoint );
			}
			else
			{
				Vec3Mad( coneOrg, radius / I_sqrt( distSq ), delta, closestPoint );
			}
			return;
		}
	}
	projDist = sinHalfFov * perpDist - cosHalfFov * dot;
	if ( projDist <= 0.0f )
		Vec3Copy( coneOrg, closestPoint );
}

/*
=============
DistanceFromConeToPoint
=============
*/
