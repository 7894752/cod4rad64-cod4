/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - light definition images (gfx_d3d).
===========================================================================
*/
#include <string.h>
#include "../universal/assertive.h"
#include "r_image_load_obj.h"
#line 10
typedef unsigned char byte;

extern "C" int FS_ReadFile( const char *qpath, void **buffer );
extern "C" void FS_FreeFile( void *buffer );
void Image_GetRawPixels( const char *imageName, GfxRawImage *image );

/*
=============
R_GetLightDefImage
=============
*/
static const byte *R_GetLightDefImage( const byte *data, GfxRawImage *image )
{
	const char *name;
	int length;

	name = (const char *)data + 1;
	length = strlen( name );
	if ( length )
		Image_GetRawPixels( name, image );
	else
		memset( image, 0, sizeof( *image ) );
	return (const byte *)name + (length + 1);
}

#line 94
/*
=============
R_GetLightDefImages
=============
*/
bool R_GetLightDefImages( const char *name, GfxRawImage *falloffImage )
{
	const char *filename;
	int size;
	void *buffer;

#line 214 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_light_load_obj.cpp"
	assert( name );
	filename = va( "lights/%s", name );
	size = FS_ReadFile( filename, &buffer );
	if ( size < 0 )
		return false;
	if ( !size )
	{
		FS_FreeFile( buffer );
		return false;
	}
	R_GetLightDefImage( (const byte *)buffer, falloffImage );
	FS_FreeFile( buffer );
	return true;
}

int marker_r_light_load_obj;
