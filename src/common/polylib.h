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

#ifndef __POLYLIB_H__
#define __POLYLIB_H__

typedef struct
{
	unsigned int	ptCount;
	vec3_t	p[4];		// variable sized
} winding_t;

#define	MAX_POINTS_ON_WINDING	1024

// you can define on_epsilon in the makefile as tighter
#ifndef	ON_EPSILON
#define	ON_EPSILON	0.1f
#endif

#undef SIDE_FRONT
#undef SIDE_BACK
#undef SIDE_ON
#undef SIDE_CROSS
enum SideClassification
{
	SIDE_FRONT = 0,
	SIDE_BACK = 1,
	SIDE_ON = 2,
	SIDE_CROSS = 3
};

winding_t	*AllocWinding( int points );
void	FreeWinding( winding_t *w );
vec_t	WindingArea( winding_t *w );
void	WindingCenter( winding_t *w, vec3_t center );
winding_t	*BaseWindingForPlane( const float normal[3], vec_t dist );
winding_t	*CopyWinding( const winding_t *w );
winding_t	*ReverseWinding( winding_t *w );
SideClassification	ClipWindingEpsilonInPlace( const winding_t *in, const float normal[3], float dist, float epsilon, winding_t **front, winding_t **back );
SideClassification	ClipWindingEpsilon( const winding_t *in, const float normal[3], float dist, float epsilon, winding_t **front, winding_t **back, qboolean keepOn );
void	ChopWindingInPlace( winding_t **w, const float normal[3], float dist, float epsilon );
winding_t	*ChopWinding( winding_t *in, vec3_t normal, vec_t dist );
qboolean	WindingPlane( const winding_t *w, vec4_t plane );
void	RemoveColinearPoints( winding_t *w );
int		WindingOnPlaneSide( winding_t *w, vec3_t normal, vec_t dist );
void	WindingBounds( winding_t *w, vec3_t mins, vec3_t maxs );
void	WindingDistanceBounds( winding_t *w, const vec3_t normal, vec_t dist, vec_t *minDist, vec_t *maxDist );
void	AddWindingToConvexHull( winding_t *w, winding_t **hull, vec3_t normal );

#endif
