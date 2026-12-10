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


// Built by materials.cpp from the compiled material file.
typedef struct shaderInfo_s {
	char		shader[MAX_QPATH];
	int			surfaceFlags;
	int			contents;
	unsigned short	toolFlags;
	int			hasLightmap;			// material game flag 2: gets a lightmap
	int			isOccluder;				// tool flag 1
	int			sortKey;				// compared with the "shadowcaster" material (shadow category)
	float		subdivisions;			// material tessellation size, -subdivisions when 0
	int			smoothingGroup;
	int			centerTexCoords;		// tool flag 0x80: snap the texture coordinates to the surface centre
	int			noLightmapMerge;
	int			autosprite;
	int			noDraw;					// surfaceFlags 0x80
	int			width, height;
	unsigned char	*alphaMask;		// cod2rad: 1 bit per texel, set where the alpha test passes (NULL: no alpha test)
} shaderInfo_t;

typedef struct {
	char		*name;
	int			clearSolid, surfaceFlags, contents;
} infoParm_t;

extern infoParm_t infoParms[];

void LoadShaderInfo( void );
shaderInfo_t	*ShaderInfoForShader( const char *shader );

