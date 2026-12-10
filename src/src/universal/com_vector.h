/* Inline vector operations. */

#ifndef __COM_VECTOR_H__
#define __COM_VECTOR_H__

#include "assertive.h"

__inline void Vec2Clear( vec2_t v )
{
	v[0] = 0.0f;
	v[1] = 0.0f;
}

__inline void Vec2Set( vec2_t v, float x, float y )
{
	v[0] = x;
	v[1] = y;
}

__inline void Vec2Copy( const vec2_t from, vec2_t to )
{
	to[0] = from[0];
	to[1] = from[1];
}

__inline void Vec2Add( const vec2_t a, const vec2_t b, vec2_t sum )
{
	sum[0] = a[0] + b[0];
	sum[1] = a[1] + b[1];
}

__inline void Vec2Sub( const vec2_t a, const vec2_t b, vec2_t diff )
{
	diff[0] = a[0] - b[0];
	diff[1] = a[1] - b[1];
}

__inline void Vec2Scale( const vec2_t v, float scale, vec2_t result )
{
	result[0] = v[0] * scale;
	result[1] = v[1] * scale;
}

__inline void Vec2Mad( const vec2_t start, float scale, const vec2_t dir, vec2_t result )
{
	result[0] = start[0] + scale * dir[0];
	result[1] = start[1] + scale * dir[1];
}

__inline float Vec2Dot( const vec2_t a, const vec2_t b )
{
	return a[0] * b[0] + a[1] * b[1];
}

__inline float Vec2LengthSq( const vec2_t v )
{
	return v[0] * v[0] + v[1] * v[1];
}

__inline float Vec2Length( const vec2_t v )
{
	return (float)sqrt( v[0] * v[0] + v[1] * v[1] );
}

__inline void Vec3Clear( vec3_t v )
{
	v[0] = 0.0f;
	v[1] = 0.0f;
	v[2] = 0.0f;
}

__inline void Vec3Set( vec3_t v, float x, float y, float z )
{
	v[0] = x;
	v[1] = y;
	v[2] = z;
}

__inline void Vec3Copy( const vec3_t from, vec3_t to )
{
	to[0] = from[0];
	to[1] = from[1];
	to[2] = from[2];
}

__inline void Vec3Negate( const vec3_t from, vec3_t to )
{
	to[0] = -from[0];
	to[1] = -from[1];
	to[2] = -from[2];
}

__inline void Vec3Inverse( vec3_t v )
{
	v[0] = -v[0];
	v[1] = -v[1];
	v[2] = -v[2];
}

__inline void Vec3Add( const vec3_t a, const vec3_t b, vec3_t sum )
{
	sum[0] = a[0] + b[0];
	sum[1] = a[1] + b[1];
	sum[2] = a[2] + b[2];
}

__inline void Vec3Sub( const vec3_t a, const vec3_t b, vec3_t diff )
{
	diff[0] = a[0] - b[0];
	diff[1] = a[1] - b[1];
	diff[2] = a[2] - b[2];
}

__inline void Vec3Avg( const vec3_t a, const vec3_t b, vec3_t avg )
{
	avg[0] = (a[0] + b[0]) * 0.5f;
	avg[1] = (a[1] + b[1]) * 0.5f;
	avg[2] = (a[2] + b[2]) * 0.5f;
}

__inline void Vec3Lerp( const vec3_t start, const vec3_t end, float fraction, vec3_t result )
{
	result[0] = start[0] + fraction * (end[0] - start[0]);
	result[1] = start[1] + fraction * (end[1] - start[1]);
	result[2] = start[2] + fraction * (end[2] - start[2]);
}

__inline void Vec3Scale( const vec3_t v, float scale, vec3_t result )
{
	result[0] = v[0] * scale;
	result[1] = v[1] * scale;
	result[2] = v[2] * scale;
}

__inline void Vec3Mul( const vec3_t a, const vec3_t b, vec3_t product )
{
	product[0] = a[0] * b[0];
	product[1] = a[1] * b[1];
	product[2] = a[2] * b[2];
}

__inline float Vec3Dot( const vec3_t a, const vec3_t b )
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

__inline float Vec3LengthSq( const vec3_t v )
{
	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
}

__inline float Vec3Length( const vec3_t v )
{
	return (float)sqrt( v[0] * v[0] + v[1] * v[1] + v[2] * v[2] );
}

#line 392 "c:\\trees\\cod3\\cod3src\\src\\universal\\com_vector.h"
__inline void Vec3Cross( const vec3_t v0, const vec3_t v1, vec3_t cross )
{
	iassert( v0 != cross );
	iassert( v1 != cross );
	cross[0] = v0[1] * v1[2] - v0[2] * v1[1];
	cross[1] = v0[2] * v1[0] - v0[0] * v1[2];
	cross[2] = v0[0] * v1[1] - v0[1] * v1[0];
}

__inline float Vec3Normalize( vec3_t v )
{
	float length = Vec3Length( v );
	float reciprocal = 1.0f / I_fsel( -length, 1.0f, length );
	v[0] *= reciprocal;
	v[1] *= reciprocal;
	v[2] *= reciprocal;
	return length;
}

__inline int Vec3IsNormalized( const vec3_t v )
{
	return I_fabs( Vec3LengthSq( v ) - 1.0f ) < 0.002f;
}

__inline void Vec4Set( vec4_t v, float x, float y, float z, float w )
{
	v[0] = x;
	v[1] = y;
	v[2] = z;
	v[3] = w;
}

__inline void Vec4Copy( const vec4_t from, vec4_t to )
{
	to[0] = from[0];
	to[1] = from[1];
	to[2] = from[2];
	to[3] = from[3];
}

__inline void Vec4Scale( const vec4_t v, float scale, vec4_t result )
{
	result[0] = v[0] * scale;
	result[1] = v[1] * scale;
	result[2] = v[2] * scale;
	result[3] = v[3] * scale;
}

__inline float Vec4Dot( const vec4_t a, const vec4_t b )
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

__inline float Vec4LengthSq( const vec4_t v )
{
	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
}

#endif
