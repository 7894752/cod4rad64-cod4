#line 1 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_pack.cpp"
/*
===========================================================================
Call of Duty 4 (2007) - vector and quaternion packing (universal/com_pack).
===========================================================================
*/
#include "com_pack.h"
#include "com_math.h"
#include "com_vector.h"
#include "assertive.h"
#include <math.h>

float Vec4Normalize( vec4_t v );

/*
=============
PackUnitComponent
=============
*/
inline float PackUnitComponent( float value )
{
	return value * 127.0f + 127.5f;
}

/*
=============
FloatPack9S
=============
*/
unsigned int FloatPack9S( const float unitFloat )
{
	float packedValue;
	float scale = (float)(1 << 22) / 255.0f;
	float bias = -3.0f * scale;
	packedValue = (float)(((double)unitFloat - bias) / scale);
	return (*(unsigned int *)&packedValue) & 0x1ff;
}

/*
=============
FloatPack10S
=============
*/
unsigned int FloatPack10S( const float unitFloat )
{
	float packedValue;
	float scale = (float)(1 << 22) / 511.0f;
	float bias = -3.0f * scale;
	packedValue = (float)(((double)unitFloat - bias) / scale);
	return (*(unsigned int *)&packedValue) & 0x3ff;
}

/*
=============
FloatPack14S
=============
*/
unsigned int FloatPack14S( const float unitFloat )
{
	float packedValue;
	float scale = (float)(1 << 22) / 8191.0f;
	float bias = -3.0f * scale;
	packedValue = (float)(((double)unitFloat - bias) / scale);
	return (*(unsigned int *)&packedValue) & 0x3fff;
}

/*
=============
FloatPack15S
=============
*/
unsigned int FloatPack15S( const float unitFloat )
{
	float packedValue;
	float scale = (float)(1 << 22) / 16383.0f;
	float bias = -3.0f * scale;
	packedValue = (float)(((double)unitFloat - bias) / scale);
	return (*(unsigned int *)&packedValue) & 0x7fff;
}

/*
=============
Vec3PackUnitVec
=============
*/
PackedUnitVec Vec3PackUnitVec( const float unitVec[3] )
{
	PackedUnitVec packed;
	byte *components = packed.array;
	components[0] = (int)PackUnitComponent( unitVec[0] );
	components[1] = (int)PackUnitComponent( unitVec[1] );
	components[2] = (int)PackUnitComponent( unitVec[2] );
	components[3] = 63;
	return packed;
}

/*
=============
Vec3UnpackUnitVec
=============
*/
void Vec3UnpackUnitVec( PackedUnitVec packed, float out[3] )
{
	float scale = (packed.array[3] - -192.0f) / 32385.0f;
	out[0] = (packed.array[0] - 127.0f) * scale;
	out[1] = (packed.array[1] - 127.0f) * scale;
	out[2] = (packed.array[2] - 127.0f) * scale;
}

/*
=============
Vec4PackQuat
=============
*/
unsigned int Vec4PackQuat( const float in[4] )
{
	float value[4];
	float rotatedValue[4];
	float maxValue;
	unsigned int maxIndex;
	unsigned int rotateIndex;
	unsigned int i;
	float sign;
	unsigned int x, y, z;

	Vec4Copy( in, value );
	Vec4Normalize( value );

	maxValue = -1.0f;
	maxIndex = 0;
	for ( i = 0; i < 4; ++i )
	{
		if ( maxValue >= I_fabs( value[i] ) )
			continue;
		maxValue = I_fabs( value[i] );
		maxIndex = i;
	}

	rotatedValue[3] = value[maxIndex];
	rotatedValue[0] = value[(maxIndex + 1) & 3];
	rotatedValue[1] = value[(maxIndex + 2) & 3];
	rotatedValue[2] = value[(maxIndex + 3) & 3];
	rotateIndex = (3 - maxIndex) & 3;

#line 237
	assert( rotatedValue[3] );
	sign = SIGN( rotatedValue[3] );
	float inv = 1.0f / rotatedValue[3];
	rotatedValue[0] *= inv;
	rotatedValue[1] *= inv;
	rotatedValue[2] *= inv;

	x = FloatPack9S( rotatedValue[0] );
	y = FloatPack10S( rotatedValue[1] );
	z = FloatPack10S( rotatedValue[2] );

	return x | (y << 9) | (z << 19) | (rotateIndex << 29) | ((sign < 0.0f) << 31);
}

/*
=============
Vec4PackPrecisionQuat
=============
*/
void Vec4PackPrecisionQuat( const float in[4], unsigned short out[3] )
{
	float value[4];
	float rotatedValue[4];
	float maxValue;
	unsigned int maxIndex;
	unsigned int rotateIndex;
	unsigned int i;
	float sign;
	unsigned int x, y, z;

	Vec4Copy( in, value );
	Vec4Normalize( value );

	maxValue = -1.0f;
	maxIndex = 0;
	for ( i = 0; i < 4; ++i )
	{
		if ( maxValue >= I_fabs( value[i] ) )
			continue;
		maxValue = I_fabs( value[i] );
		maxIndex = i;
	}

	rotatedValue[3] = value[maxIndex];
	rotatedValue[0] = value[(maxIndex + 1) & 3];
	rotatedValue[1] = value[(maxIndex + 2) & 3];
	rotatedValue[2] = value[(maxIndex + 3) & 3];
	rotateIndex = (3 - maxIndex) & 3;

#line 283
	assert( rotatedValue[3] );
	sign = SIGN( rotatedValue[3] );
	float inv = 1.0f / rotatedValue[3];
	rotatedValue[0] *= inv;
	rotatedValue[1] *= inv;
	rotatedValue[2] *= inv;

	x = FloatPack15S( rotatedValue[0] );
	y = FloatPack15S( rotatedValue[1] );
	z = FloatPack15S( rotatedValue[2] );

	unsigned __int64 packed = (((((((unsigned __int64)(sign < 0.0f) << 2) | rotateIndex) << 15) | z) << 15) | y) << 15 | x;
	out[0] = (unsigned short)(packed >> 32);
	out[1] = (unsigned short)(packed >> 16);
	out[2] = (unsigned short)(packed);
}

/*
=============
Vec4PackSimpleQuat
=============
*/
unsigned short Vec4PackSimpleQuat( const float in[4] )
{
	float value[2];
	float rotatedValue[2];
	float maxValue;
	unsigned int maxIndex;
	unsigned int rotateIndex;
	unsigned int i;
	float sign;
	unsigned int x;

#line 309
	assert( !in[0] );
	assert( !in[1] );
	value[0] = in[2];
	value[1] = in[3];
	Vec2Normalize( value );

	maxValue = -1.0f;
	maxIndex = 0;
	for ( i = 0; i < 2; ++i )
	{
		if ( maxValue >= I_fabs( value[i] ) )
			continue;
		maxValue = I_fabs( value[i] );
		maxIndex = i;
	}

	rotatedValue[1] = value[maxIndex];
	rotatedValue[0] = value[(maxIndex + 1) & 1];
	rotateIndex = (1 - maxIndex) & 1;

#line 330
	assert( rotatedValue[1] );
	sign = SIGN( rotatedValue[1] );
	rotatedValue[0] /= rotatedValue[1];

	x = FloatPack14S( rotatedValue[0] );

	return (unsigned short)(x | (rotateIndex << 14) | ((sign < 0.0f) << 15));
}

/*
=============
I_clamp
=============
*/
inline int I_clamp( int val, int min, int max )
{
	val = (val >= max) ? max : val;
	val = (val <= min) ? min : val;
	return val;
}

/*
=============
PackTexCoord
=============
*/
inline unsigned int PackTexCoord( float value )
{
	FloatBits bits;
	bits.f = value;
	int raw = bits.i;
	unsigned int sign = (raw >> 16) & 0xc000;
	int quantized = (int)((raw << 1) ^ 0x80003fffU) >> 14;
	return sign | (I_clamp( quantized, -16384, 16383 ) & 0x3fff);
}

/*
=============
Vec2PackTexCoords
=============
*/
PackedTexCoords Vec2PackTexCoords( const float in[2] )
{
	PackedTexCoords out;
	unsigned int encoded[2];
	encoded[0] = PackTexCoord( in[0] );
	encoded[1] = PackTexCoord( in[1] );
	out.packed = (encoded[0] << 16) + encoded[1];
	return out;
}

/*
=============
UnpackTexCoord
=============
*/
inline float UnpackTexCoord( unsigned value )
{
	if ( !value )
		return 0.0f;
	FloatBits bits;
	unsigned sign = (value & ~0x7fffU) << 16;
	unsigned payload = ((value & 0x3fffU) << 14) - (0x10000000U & ~(value << 14));
	bits.u = sign | ((payload ^ 0x80000001U) >> 1);
	return bits.f;
}

/*
=============
Vec2UnpackTexCoords
=============
*/
void Vec2UnpackTexCoords( PackedTexCoords packed, float out[2] )
{
	out[0] = UnpackTexCoord( packed.packed >> 16 );
	out[1] = UnpackTexCoord( (unsigned short)packed.packed );
}

void Vec3PackNormAxis( const float axis[3][3], float result[3][3] )
{
	result[0][0] = axis[0][0];
	result[0][1] = axis[0][1];
	result[0][2] = axis[0][2];
	result[1][0] = axis[1][0];
	result[1][1] = axis[1][1];
	result[1][2] = axis[1][2];
	result[2][0] = axis[2][0];
	result[2][1] = axis[2][1];
	result[2][2] = axis[2][2];
}

#include "com_vector.h"
extern float Vec3Normalize( float v[3] );

struct RandState
{
	int iv[32];
	int idum;
	int iy;
};

static RandState s_rand;

/* Dead-code reconstruction (not original source): Com_RandInt. Park-Miller Bays-Durham shuffle PRNG
   retained for an unreferenced standalone helper and its static state. Its original name is not
   known. */
#line 360
int Com_RandInt( void )
{
	int j;
	int k;

	if ( !s_rand.iy )
	{
		s_rand.idum = 31337;
		for ( j = 39; j >= 0; j-- )
		{
			k = s_rand.idum / 127773;
			s_rand.idum = 16807 * (s_rand.idum - k * 127773) - 2836 * k;
			if ( s_rand.idum < 0 )
				s_rand.idum += 0x7fffffff;
			if ( j < 32u )
				s_rand.iv[j] = s_rand.idum;
		}
		s_rand.iy = s_rand.iv[0];
	}
	k = s_rand.idum / 127773;
	s_rand.idum = 16807 * (s_rand.idum - k * 127773) - 2836 * k;
	if ( s_rand.idum < 0 )
		s_rand.idum += 0x7fffffff;
	j = s_rand.iy / (1 + 0x7ffffffe / ARRAY_COUNT( s_rand.iv ));
	s_rand.iy = s_rand.iv[j];
	s_rand.iv[j] = s_rand.idum;
	return s_rand.iy;
}

/* Dead-code reconstruction (not original source): Com_RandFloat. Converts Com_RandInt output to a
   float in [0, 1). Part of an unreferenced random-number group in the binary; its original name is
   not known. */
float Com_RandFloat( void )
{
	return (float)Com_RandInt() * (1.0f / 2147483648.0f);
}

/* Dead-code reconstruction (not original source): Com_RandPointInUnitSphere. Rejection-samples a
   point inside the unit sphere. Part of an unreferenced random-number group in the binary; its
   original name is not known. */
void Com_RandPointInUnitSphere( float out[3] )
{
	do
	{
		out[0] = Com_RandFloat() * 2.0f - 1.0f;
		out[1] = Com_RandFloat() * 2.0f - 1.0f;
		out[2] = Com_RandFloat() * 2.0f - 1.0f;
	}
	while ( Vec3LengthSq( out ) >= 1.0f );
}

/* Dead-code reconstruction (not original source): Com_RandUnitVec3. Samples and normalizes a random
   unit vector. Root of an unreferenced random-number group in the binary; its original name is not
   known. */
void Com_RandUnitVec3( float out[3] )
{
	Com_RandPointInUnitSphere( out );
	Vec3Normalize( out );
}
