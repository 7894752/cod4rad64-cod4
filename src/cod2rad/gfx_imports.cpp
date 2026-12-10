/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - engine services the gfx_d3d image code imports.
===========================================================================
*/
#include "cmdline.h"
#include "../common/q_shared.h"
#include "../common/con_channels.h"
#include "../src/gfx_d3d/r_image_load_obj.h"

/*
=============
Image_ValidateHeader
=============
*/
bool Image_ValidateHeader( GfxImageFileHeader *imageFile, const char *filepath )
{
	if ( imageFile->tag[0] != 'I' || imageFile->tag[1] != 'W' || imageFile->tag[2] != 'i' )
	{
		Com_PrintError( CON_CHANNEL_GFX, "ERROR: image '%s' is not a PC IW image\n", filepath );
		return false;
	}
	if ( imageFile->version != 6 )
	{
		Com_PrintError( CON_CHANNEL_GFX, "ERROR: image '%s' is version %i but should be version %i\n", filepath, imageFile->version, 6 );
		return false;
	}
	return true;
}

