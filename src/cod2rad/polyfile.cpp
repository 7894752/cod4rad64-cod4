/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - extra geometry from the .poly file.
===========================================================================
*/
#include "cmdline.h"
#include <ctype.h>

#include "maskedmaterial.h"

extern "C" void StripExtension( char *path );
extern "C" const char *GetPolyFileExtension( void );
void AddInvisibleOpaqueTriangle( const MaskedMaterial *si, const float xyz0[3], const float xyz1[3], const float xyz2[3],
								 const float st0[2], const float st1[2], const float st2[2] );

/*
=============
Map_ReadPolyFile
=============
*/
void Map_ReadPolyFile( const char *name )
{
	char filename[256];
	char materialName[1024];
	char line[1024];
	FILE *file;
	int length;
	int count;
	int vertex;
	const MaskedMaterial *si;
	float points[16][3];
	float texcoords[16][2];

	strcpy( filename, name );
	StripExtension( filename );
	strcat( filename, GetPolyFileExtension() );
	file = fopen( filename, "r" );
	if ( !file )
		return;
	while ( fgets( materialName, sizeof( materialName ), file ) )
	{
		length = strlen( materialName );
		while ( isspace( materialName[length - 1] ) )
			length--;
		materialName[length] = 0;
		if ( !fgets( line, sizeof( line ), file ) )
			ErrorMsg( "Unexpected end of file in %s\n", filename );
		count = atoi( line );
		for ( vertex = 0; vertex < count; vertex++ )
		{
			if ( !fgets( line, sizeof( line ), file ) )
				ErrorMsg( "Unexpected end of file in %s\n", filename );
			if ( sscanf( line, "( %g %g %g %g %g )\n", &points[vertex][0], &points[vertex][1], &points[vertex][2],
						 &texcoords[vertex][0], &texcoords[vertex][1] ) != 5 )
				ErrorMsg( "File %s has been corrupted\n", filename );
		}
		si = RegisterMaskedMaterial( materialName, 4 );
		for ( vertex = 2; vertex < count; vertex++ )
		{
			AddInvisibleOpaqueTriangle( si, points[0], points[1], points[vertex],
										texcoords[0], texcoords[1], texcoords[vertex] );
		}
	}
	fclose( file );
}
