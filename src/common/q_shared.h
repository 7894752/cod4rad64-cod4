/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

#ifndef Q3MAP_Q_SHARED_H
#define Q3MAP_Q_SHARED_H

#include "cmdlib.h"
#include "mathlib.h"

#define	MAX_QPATH			64		// max length of a quake game pathname
#define	MAX_TOKEN_CHARS		1024	// max length of an individual token
#define MAX_INFO_STRING 1024

typedef enum
{
	ERR_FATAL,
	ERR_DROP,
	ERR_SERVERDISCONNECT,
	ERR_DISCONNECT,
	ERR_SCRIPT,
	ERR_SCRIPT_DROP,
	ERR_LOCALIZATION,
	ERR_MAPLOADERRORSUMMARY,
} errorParm_t;

typedef struct
{
	vec3_t origin;
	vec3_t axis[3];
} orientation_t;

typedef struct qtime_s {
	int tm_sec;     /* seconds after the minute - [0,59] */
	int tm_min;     /* minutes after the hour - [0,59] */
	int tm_hour;    /* hours since midnight - [0,23] */
	int tm_mday;    /* day of the month - [1,31] */
	int tm_mon;     /* months since January - [0,11] */
	int tm_year;    /* years since 1900 */
	int tm_wday;    /* days since Sunday - [0,6] */
	int tm_yday;    /* days since January 1 - [0,365] */
	int tm_isdst;   /* daylight savings time flag */
} qtime_t;

int			Com_RealTime(qtime_t *qtime);

void Com_Printf( const char *format, ... );

#ifdef __cplusplus
extern "C++" int LittleLong( int l );
extern "C" {
#endif

short BigShort( short l );
int BigLong( int l );
short LittleShort_Util( short l );
int LittleLong_Util( int l );
void Swap_InitLittleEndian( void );
void Swap_InitBigEndian( void );

#ifdef __cplusplus
extern "C++" {
#endif
void Com_Error( errorParm_t code, const char *format, ... );
void Swap_Init( void );
int CanKeepStringPointer( const char *string );
int I_strnicmp( const char *s0, const char *s1, int n );
int I_strncmp( const char *s0, const char *s1, int n );
const char *I_stristr( const char *s0, const char *substr );
int I_stricmp( const char *s0, const char *s1 );
int I_strcmp( const char *s0, const char *s1 );
#ifdef __cplusplus
}
#endif

void Com_Memcpy( void *dest, const void *src, const int count );

#ifdef __cplusplus
extern "C++" {
#endif
char *va( const char *format, ... );
void OrientationPosToWorldPos( const orientation_t *orient, const vec3_t pos, vec3_t out );
void OrientationDirToWorldDir( const orientation_t *orient, const vec3_t dir, vec3_t out );
void OrientationPlaneToWorldPlane( const orientation_t *orient, const vec4_t plane, vec4_t out );
void OrientationPosFromWorldPos( const orientation_t *orient, const vec3_t pos, vec3_t out );
void OrientationDirFromWorldDir( const orientation_t *orient, const vec3_t dir, vec3_t out );
void OrientationConcatenate( const orientation_t *orFirst, const orientation_t *orSecond, orientation_t *out );
void OrientationPlaneFromWorldPlane( const orientation_t *orient, const vec4_t plane, vec4_t out );
void ScaledOrientationPosToWorldPos( const orientation_t *orient, float scale, const vec3_t pos, vec3_t out );
void ScaledOrientationPlaneToWorldPlane( const orientation_t *orient, float scale, const vec4_t plane, vec4_t out );
void ScaledOrientationPosFromWorldPos( const orientation_t *orient, float scale, const vec3_t pos, vec3_t out );
void ScaledOrientationPlaneFromWorldPlane( const orientation_t *orient, float scale, const vec4_t plane, vec4_t out );
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
}
#endif

int Com_IsLegacyXModelName( const char *name );
int Com_sprintf( char *dest, int size, const char *format, ... );
void Com_StripExtension( const char *in, char *out );
void Info_RemoveKey( char *s, const char *key );
void Info_RemoveKey_Big( char *s, const char *key );
void I_strncpyz( char *dest, const char *src, int destsize );
void I_strncat( char *dest, int size, const char *src );

__inline void Byte4SetNativeColor( unsigned char color[4], unsigned char r, unsigned char g, unsigned char b, unsigned char a )
{
	color[2] = r;
	color[1] = g;
	color[0] = b;
	color[3] = a;
}

#ifdef __cplusplus
extern const vec4_t colorBlack;
extern const vec4_t colorRed;
extern const vec4_t colorGreen;
extern const vec4_t colorLtGreen;
extern const vec4_t colorBlue;
extern const vec4_t colorLtBlue;
extern const vec4_t colorYellow;
extern const vec4_t colorLtYellow;
extern const vec4_t colorMdYellow;
extern const vec4_t colorMagenta;
extern const vec4_t colorCyan;
extern const vec4_t colorLtCyan;
extern const vec4_t colorMdCyan;
extern const vec4_t colorDkCyan;
extern const vec4_t colorWhite;
extern const vec4_t colorLtGrey;
extern const vec4_t colorMdGrey;
extern const vec4_t colorDkGrey;
extern const vec4_t colorOrange;
extern const vec4_t colorLtOrange;
inline unsigned int I_strlen( const char *s )
{
	return strlen( s );
}

inline void Vec4Clear( vec4_t v )
{
	v[0] = 0.0f;
	v[1] = 0.0f;
	v[2] = 0.0f;
	v[3] = 0.0f;
}

inline int Vec2Compare( const vec2_t a, const vec2_t b )
{
	return a[0] == b[0] && a[1] == b[1];
}

inline int Vec3Compare( const vec3_t a, const vec3_t b )
{
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

inline int Vec4Compare( const vec4_t a, const vec4_t b )
{
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

inline bool Byte4Compare( const unsigned char a[4], const unsigned char b[4] )
{
	return *(const int *)a == *(const int *)b;
}

inline void Byte4Copy( const unsigned char from[4], unsigned char to[4] )
{
	*(int *)to = *(const int *)from;
}
#else
__inline int Vec3Compare( const vec3_t a, const vec3_t b )
{
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

__inline void Vec3CrossWithUp( const vec3_t v, vec3_t cross )
{
	Vec3Set( cross, v[1], -v[0], 0.0f );
}

__inline int Vec3CompareEpsilon( const vec3_t v0, const vec3_t v1 )
{
	return VecNCompareCustomEpsilon( v0, v1, 0.001f, 3 );
}

__inline int Vec3CompareCustomEpsilon( const vec3_t v0, const vec3_t v1, float epsilon )
{
	return VecNCompareCustomEpsilon( v0, v1, epsilon, 3 );
}
#endif

#endif
