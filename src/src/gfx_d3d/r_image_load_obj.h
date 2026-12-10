/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - raw image loading for the tools (gfx_d3d).
===========================================================================
*/
#ifndef R_IMAGE_LOAD_OBJ_H
#define R_IMAGE_LOAD_OBJ_H

#include "../../common/q_shared.h"

enum GfxImageFileFlags
{
	IMG_FLAG_NOPICMIP	= 0x1,
	IMG_FLAG_NOMIPMAPS	= 0x2,
	IMG_FLAG_CUBEMAP	= 0x4,
	IMG_FLAG_VOLMAP		= 0x8,
};

enum GfxImageFileFormat
{
	IMG_FORMAT_BITMAP_RGBA				= 1,
	IMG_FORMAT_BITMAP_RGB				= 2,
	IMG_FORMAT_BITMAP_LUMINANCE_ALPHA	= 3,
	IMG_FORMAT_BITMAP_LUMINANCE			= 4,
	IMG_FORMAT_BITMAP_ALPHA				= 5,
	IMG_FORMAT_WAVELET_RGBA				= 6,
	IMG_FORMAT_WAVELET_RGB				= 7,
	IMG_FORMAT_WAVELET_LUMINANCE_ALPHA	= 8,
	IMG_FORMAT_WAVELET_LUMINANCE		= 9,
	IMG_FORMAT_WAVELET_ALPHA			= 10,
	IMG_FORMAT_DXT1						= 11,
	IMG_FORMAT_DXT3						= 12,
	IMG_FORMAT_DXT5						= 13,
};

struct GfxImageFileHeader
{
	char tag[3];
	unsigned char version;
	unsigned char format;
	unsigned char flags;
	short dimensions[3];
	int fileSizeForPicmip[4];
};

struct GfxRawPixel
{
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;
};

struct GfxRawImage
{
	char name[MAX_QPATH];
	int blendMode;
	bool hasAlpha;
	int width;
	int height;
	GfxRawPixel *pixels;
};

bool R_GetLightDefImages( const char *name, GfxRawImage *falloffImage );
void Image_GetRawPixels( const char *imageName, GfxRawImage *image );

#endif
