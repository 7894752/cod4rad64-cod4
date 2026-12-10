#line 1 "C:\\trees\\cod3\\cod3src\\src\\gfx_d3d\\r_imagedecode.cpp"
/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - raw pixel decoding of .iwi images for the tools (gfx_d3d).
===========================================================================
*/
#include <string.h>
#include "../universal/assertive.h"
#include "../universal/com_memory.h"
#include "../universal/com_math.h"
#include "../../common/q_shared.h"
#include "../../common/q_round.h"
#include "r_image_load_obj.h"
#include "r_image_wavelet.h"
#line 15
extern "C" int FS_ReadFile( const char *qpath, void **buffer );
extern "C" void FS_FreeFile( void *buffer );
void Com_AssembleFilepath( const char *folder, const char *name, const char *extension, char *path, int maxCharCount );
bool Image_ValidateHeader( GfxImageFileHeader *imageFile, const char *filepath );

union ddscolor_t
{
	struct
	{
		unsigned short b : 5;
		unsigned short g : 6;
		unsigned short r : 5;
	} c;
	unsigned short rgb;
};

struct DdsBlock_Dxt1_t
{
	ddscolor_t color0;
	ddscolor_t color1;
	unsigned char bits[4];
};

struct DdsBlock_Dxt3_t
{
	unsigned char alpha[8];
	DdsBlock_Dxt1_t color;
};

struct DdsBlock_Dxt5_t
{
	unsigned char alpha[8];
	DdsBlock_Dxt1_t color;
};

#line 57
/*
=============
Image_CopyBitmapData
=============
*/
static void Image_CopyBitmapData( GfxRawImage *image, GfxImageFileHeader *imageFile, unsigned char *imageData )
{
	int pixelCount;
	GfxRawPixel *pixel;

	pixelCount = imageFile->dimensions[0] * imageFile->dimensions[1];
	pixel = image->pixels;
	switch ( imageFile->format )
	{
	case IMG_FORMAT_BITMAP_RGBA:
	case IMG_FORMAT_WAVELET_RGBA:
		while ( pixelCount )
		{
			pixel->r = imageData[2];
			pixel->g = imageData[1];
			pixel->b = imageData[0];
			pixel->a = imageData[3];
			imageData += 4;
			pixel++;
			pixelCount--;
		}
		break;
	case IMG_FORMAT_BITMAP_RGB:
	case IMG_FORMAT_WAVELET_RGB:
		while ( pixelCount )
		{
			pixel->r = imageData[2];
			pixel->g = imageData[1];
			pixel->b = imageData[0];
			pixel->a = 255;
			imageData += 3;
			pixel++;
			pixelCount--;
		}
		break;
	case IMG_FORMAT_BITMAP_LUMINANCE_ALPHA:
	case IMG_FORMAT_WAVELET_LUMINANCE_ALPHA:
		while ( pixelCount )
		{
			pixel->r = imageData[0];
			pixel->g = imageData[0];
			pixel->b = imageData[0];
			pixel->a = imageData[1];
			imageData += 2;
			pixel++;
			pixelCount--;
		}
		break;
	case IMG_FORMAT_BITMAP_LUMINANCE:
	case IMG_FORMAT_WAVELET_LUMINANCE:
		while ( pixelCount )
		{
			pixel->r = imageData[0];
			pixel->g = imageData[0];
			pixel->b = imageData[0];
			pixel->a = 255;
			imageData++;
			pixel++;
			pixelCount--;
		}
		break;
	case IMG_FORMAT_BITMAP_ALPHA:
	case IMG_FORMAT_WAVELET_ALPHA:
		while ( pixelCount )
		{
			pixel->r = 0;
			pixel->g = 0;
			pixel->b = 0;
			pixel->a = *imageData++;
			pixel++;
			pixelCount--;
		}
		break;
	default:
#line 139
		sanityCheckFail( "unhandled case" );
#line 137
		break;
	}
}

/*
=============
Image_GetMipDimension
=============
*/
inline int Image_GetMipDimension( int dimension, int mipLevel )
{
	int mipDimension = dimension >> mipLevel;
	return mipDimension <= 1 ? 1 : mipDimension;
}

#line 141
/*
=============
Image_CountMipmapsForFile
=============
*/
static int Image_CountMipmapsForFile( GfxImageFileHeader *imageFile )
{
	int mipCount;
	int width;
	int height;

	if ( imageFile->flags & IMG_FLAG_NOMIPMAPS )
		return 1;
	mipCount = 1;
	width = imageFile->dimensions[0];
	height = imageFile->dimensions[1];
	sanityCheck( imageFile->dimensions[2] == 1 );
	while ( width > 1 || height > 1 )
	{
		width = Image_GetMipDimension( width, 1 );
		height = Image_GetMipDimension( height, 1 );
		mipCount++;
	}
	return mipCount;
}

#line 163
/*
=============
Image_DecodeWavelet
=============
*/
static void Image_DecodeWavelet( GfxRawImage *image, GfxImageFileHeader *imageFile, unsigned char *data, int bytesPerPixel )
{
	WaveletDecode decoder;
	int faceCount;
	int fullBytes;
	int face;
	int width;
	int height;
	int levelBytes;
	unsigned char *previous[6];
	unsigned char *buffers[6];
	unsigned char *current[6];

	assert( image );
	assert( imageFile );
	decoder.value = 0;
	decoder.bit = 0;
	decoder.width = imageFile->dimensions[0];
	decoder.height = imageFile->dimensions[1];
	decoder.mipLevel = Image_CountMipmapsForFile( imageFile ) - 1;
	decoder.channels = bytesPerPixel;
	decoder.bpp = bytesPerPixel;
	decoder.dataInitialized = false;
	faceCount = ((imageFile->flags & 4) ? 6 : 1);
	fullBytes = bytesPerPixel * imageFile->dimensions[0] * imageFile->dimensions[1];
	for ( face = 0; face < faceCount; face++ )
	{
		current[face] = NULL;
		buffers[face] = (unsigned char *)Hunk_AllocateTempMemoryInternal( fullBytes );
	}
	decoder.data = data;
	for ( ; decoder.mipLevel >= 0; decoder.mipLevel-- )
	{
		width = Image_GetMipDimension( decoder.width, decoder.mipLevel );
		height = Image_GetMipDimension( decoder.height, decoder.mipLevel );
		levelBytes = bytesPerPixel * width * height;
		for ( face = 0; face < faceCount; face++ )
		{
			previous[face] = current[face];
			current[face] = buffers[face] + fullBytes - levelBytes;
			Wavelet_DecompressLevel( previous[face], current[face], &decoder );
			if ( !face && !decoder.mipLevel )
				Image_CopyBitmapData( image, imageFile, current[face] );
		}
	}
	for ( face = faceCount - 1; face >= 0; face-- )
		Hunk_FreeTempMemory( buffers[face] );
}

#line 223
/*
=============
Image_DecodeBitmap
=============
*/
static void Image_DecodeBitmap( GfxRawImage *image, GfxImageFileHeader *imageFile, unsigned char *imageData, int bytesPerPixel )
{
	int faceCount;
	int mipLevel;
	int width;
	int height;
	int face;

	assert( image );
	assert( imageFile );
	faceCount = ((imageFile->flags & 4) ? 6 : 1);
	for ( mipLevel = Image_CountMipmapsForFile( imageFile ) - 1; mipLevel >= 0; mipLevel-- )
	{
		width = Image_GetMipDimension( imageFile->dimensions[0], mipLevel );
		height = Image_GetMipDimension( imageFile->dimensions[1], mipLevel );
		for ( face = 0; face < faceCount; face++ )
		{
			if ( !face && !mipLevel )
				Image_CopyBitmapData( image, imageFile, imageData );
			imageData += bytesPerPixel * width * height;
		}
	}
}

/*
=============
Image_DecompressDxt1_Internal
=============
*/
static void Image_DecompressDxt1_Internal( DdsBlock_Dxt1_t *block, GfxRawImage *image, int x, int y, bool fourColors )
{
	float red[2];
	float green[2];
	float blue[2];
	GfxRawPixel colors[4];
	int row;

	red[0] = block->color0.c.r * ( 1.0f / 32.0f );
	green[0] = block->color0.c.g * ( 1.0f / 64.0f );
	blue[0] = block->color0.c.b * ( 1.0f / 32.0f );
	red[1] = block->color1.c.r * ( 1.0f / 32.0f );
	green[1] = block->color1.c.g * ( 1.0f / 64.0f );
	blue[1] = block->color1.c.b * ( 1.0f / 32.0f );
	if ( fourColors || block->color0.rgb > block->color1.rgb )
	{
		colors[0].r = FastRound( red[0] * 255.0f );
		colors[0].g = FastRound( green[0] * 255.0f );
		colors[0].b = FastRound( blue[0] * 255.0f );
		colors[0].a = 255;
		colors[1].r = FastRound( red[1] * 255.0f );
		colors[1].g = FastRound( green[1] * 255.0f );
		colors[1].b = FastRound( blue[1] * 255.0f );
		colors[1].a = 255;
		colors[2].r = FastRound( red[1] * 85.0f + red[0] * 170.0f );
		colors[2].g = FastRound( green[1] * 85.0f + green[0] * 170.0f );
		colors[2].b = FastRound( blue[1] * 85.0f + blue[0] * 170.0f );
		colors[2].a = 255;
		colors[3].r = FastRound( red[1] * 170.0f + red[0] * 85.0f );
		colors[3].g = FastRound( green[1] * 170.0f + green[0] * 85.0f );
		colors[3].b = FastRound( blue[1] * 170.0f + blue[0] * 85.0f );
		colors[3].a = 255;
	}
	else
	{
		colors[0].r = FastRound( red[0] * 255.0f );
		colors[0].g = FastRound( green[0] * 255.0f );
		colors[0].b = FastRound( blue[0] * 255.0f );
		colors[0].a = 255;
		colors[1].r = FastRound( red[1] * 255.0f );
		colors[1].g = FastRound( green[1] * 255.0f );
		colors[1].b = FastRound( blue[1] * 255.0f );
		colors[1].a = 255;
		colors[2].r = FastRound( red[1] * 127.5f + red[0] * 127.5f );
		colors[2].g = FastRound( green[1] * 127.5f + green[0] * 127.5f );
		colors[2].b = FastRound( blue[1] * 127.5f + blue[0] * 127.5f );
		colors[2].a = 255;
		colors[3].r = 0;
		colors[3].g = 0;
		colors[3].b = 0;
		colors[3].a = 0;
	}
	for ( row = 0; row < ARRAY_COUNT( block->bits ); row++ )
	{
		image->pixels[(y + row) * image->width + x] = colors[block->bits[row] & 3];
		image->pixels[(y + row) * image->width + x + 1] = colors[(block->bits[row] >> 2) & 3];
		image->pixels[(y + row) * image->width + x + 2] = colors[(block->bits[row] >> 4) & 3];
		image->pixels[(y + row) * image->width + x + 3] = colors[block->bits[row] >> 6];
	}
}

/*
=============
Image_DecompressDxt1
=============
*/
static void Image_DecompressDxt1( unsigned char *data, GfxRawImage *image, int x, int y )
{
	Image_DecompressDxt1_Internal( (DdsBlock_Dxt1_t *)data, image, x, y, false );
}

/*
=============
Image_DecompressDxt3
=============
*/
static void Image_DecompressDxt3( unsigned char *data, GfxRawImage *image, int x, int y )
{
	DdsBlock_Dxt3_t *dxt3;
	int row;

	dxt3 = (DdsBlock_Dxt3_t *)data;
	Image_DecompressDxt1_Internal( &dxt3->color, image, x, y, true );
	for ( row = 0; row < ARRAY_COUNT( dxt3->color.bits ); row++ )
	{
		image->pixels[(y + row) * image->width + x].a = (dxt3->alpha[row * 2] & 15) * 17;
		image->pixels[(y + row) * image->width + x + 1].a = (dxt3->alpha[row * 2] >> 4) * 17;
		image->pixels[(y + row) * image->width + x + 2].a = (dxt3->alpha[row * 2 + 1] & 15) * 17;
		image->pixels[(y + row) * image->width + x + 3].a = (dxt3->alpha[row * 2 + 1] >> 4) * 17;
	}
}

/*
=============
Image_DecompressDxt5
=============
*/
static void Image_DecompressDxt5( unsigned char *data, GfxRawImage *image, int x, int y )
{
	DdsBlock_Dxt5_t *dxt5;
	unsigned char alpha[8];
	int bits;
	int bit;
	unsigned int used;
	int dy;
	int i;

	dxt5 = (DdsBlock_Dxt5_t *)data;
	Image_DecompressDxt1_Internal( &dxt5->color, image, x, y, true );
	alpha[0] = dxt5->alpha[0];
	alpha[1] = dxt5->alpha[1];
	if ( dxt5->alpha[0] > dxt5->alpha[1] )
	{
		alpha[2] = FastRound( ( 6 * dxt5->alpha[0] + dxt5->alpha[1] ) * ( 1.0f / 7.0f ) );
		alpha[3] = FastRound( ( 5 * dxt5->alpha[0] + 2 * dxt5->alpha[1] ) * ( 1.0f / 7.0f ) );
		alpha[4] = FastRound( ( 4 * dxt5->alpha[0] + 3 * dxt5->alpha[1] ) * ( 1.0f / 7.0f ) );
		alpha[5] = FastRound( ( 3 * dxt5->alpha[0] + 4 * dxt5->alpha[1] ) * ( 1.0f / 7.0f ) );
		alpha[6] = FastRound( ( 2 * dxt5->alpha[0] + 5 * dxt5->alpha[1] ) * ( 1.0f / 7.0f ) );
		alpha[7] = FastRound( ( dxt5->alpha[0] + 6 * dxt5->alpha[1] ) * ( 1.0f / 7.0f ) );
	}
	else
	{
		alpha[2] = FastRound( ( 4 * dxt5->alpha[0] + dxt5->alpha[1] ) * 0.2f );
		alpha[3] = FastRound( ( 3 * dxt5->alpha[0] + 2 * dxt5->alpha[1] ) * 0.2f );
		alpha[4] = FastRound( ( 2 * dxt5->alpha[0] + 3 * dxt5->alpha[1] ) * 0.2f );
		alpha[5] = FastRound( ( dxt5->alpha[0] + 4 * dxt5->alpha[1] ) * 0.2f );
		alpha[6] = 0;
		alpha[7] = 255;
	}
	bits = dxt5->alpha[2] | ( dxt5->alpha[3] << 8 );
	bit = 0;
	used = 2;
	for ( dy = 0; dy < 4; dy++ )
	{
		for ( i = 0; i < 4; i++ )
		{
			image->pixels[image->width * ( y + dy ) + x + i].a = alpha[( bits >> bit ) & 7];
			bit += 3;
			if ( bit >= 8 )
			{
				bit -= 8;
				bits >>= 8;
				if ( used < 6 )
				{
					bits |= dxt5->alpha[used + 2] << 8;
					used++;
				}
			}
		}
	}
}


/*
=============
Image_CopyDxtcData
=============
*/
static void Image_CopyDxtcData( GfxRawImage *image, GfxImageFileHeader *imageFile, unsigned char *imageData )
{
	int blockSize;
	void (*DecompressDxtcBlock)( unsigned char *data, GfxRawImage *image, int x, int y );
	int y;
	int x;

	switch ( imageFile->format )
	{
	case IMG_FORMAT_DXT1:
		blockSize = sizeof( DdsBlock_Dxt1_t );
		DecompressDxtcBlock = Image_DecompressDxt1;
		break;
	case IMG_FORMAT_DXT3:
		blockSize = sizeof( DdsBlock_Dxt3_t );
		DecompressDxtcBlock = Image_DecompressDxt3;
		break;
	case IMG_FORMAT_DXT5:
		blockSize = sizeof( DdsBlock_Dxt5_t );
		DecompressDxtcBlock = Image_DecompressDxt5;
		break;
	default:
		sanityCheckFail( "unhandled case" );
#line 435
		return;
	}
	for ( y = 0; y < image->height; y += 4 )
	{
		for ( x = 0; x < image->width; x += 4 )
		{
			DecompressDxtcBlock( imageData, image, x, y );
			imageData += blockSize;
		}
	}
}

#line 448
/*
=============
Image_DecodeDxtc
=============
*/
static void Image_DecodeDxtc( GfxRawImage *image, GfxImageFileHeader *imageFile, unsigned char *imageData, int bytesPerBlock )
{
	int faceCount;
	int mipLevel;
	int width;
	int height;
	int face;

	assert( image );
	assert( imageFile );
	assert( bytesPerBlock == (imageFile->format == IMG_FORMAT_DXT1 ? 8 : 16) );
	faceCount = imageFile->flags & IMG_FLAG_CUBEMAP ? 6 : 1;
	for ( mipLevel = Image_CountMipmapsForFile( imageFile ) - 1; mipLevel >= 0; mipLevel-- )
	{
		width = Image_GetMipDimension( imageFile->dimensions[0], mipLevel );
		height = Image_GetMipDimension( imageFile->dimensions[1], mipLevel );
		for ( face = 0; face < faceCount; face++ )
		{
			if ( !face && !mipLevel )
				Image_CopyDxtcData( image, imageFile, imageData );
			imageData += bytesPerBlock * ( ( width + 3 ) >> 2 ) * ( ( height + 3 ) >> 2 );
		}
	}
}

/*
=============
Image_GetRawPixels
=============
*/
void Image_GetRawPixels( const char *imageName, GfxRawImage *image )
{
	char filepath[MAX_QPATH];
	GfxImageFileHeader *imageFile;
	unsigned char *imageData;

#line 492
	assert( imageName );
#line 490

	Com_AssembleFilepath( "images/", imageName, ".iwi",
						  filepath, sizeof( filepath ) );
	if ( FS_ReadFile( filepath, (void **)&imageFile ) < 0 )
		Com_Error( ERR_DROP, "image '%s' is missing",
				 filepath );
	if ( !Image_ValidateHeader( imageFile, filepath ) )
		Com_Error( ERR_DROP, "image '%s' is not valid",
				 filepath );

	strcpy( image->name, imageName );
	image->width = imageFile->dimensions[0];
	image->height = imageFile->dimensions[1];
	image->pixels = (GfxRawPixel *)Z_MallocInternal( sizeof( *image->pixels ) * image->width * image->height );

	// decode the top mip level into 32-bit pixels
	imageData = (unsigned char *)( imageFile + 1 );
	switch ( imageFile->format )
	{
	case IMG_FORMAT_BITMAP_RGBA:
		image->hasAlpha = true;
		Image_DecodeBitmap( image, imageFile, imageData, 4 );
		break;
	case IMG_FORMAT_BITMAP_RGB:
		image->hasAlpha = false;
		Image_DecodeBitmap( image, imageFile, imageData, 3 );
		break;
	case IMG_FORMAT_BITMAP_LUMINANCE_ALPHA:
		image->hasAlpha = true;
		Image_DecodeBitmap( image, imageFile, imageData, 2 );
		break;
	case IMG_FORMAT_BITMAP_LUMINANCE:
		image->hasAlpha = false;
		Image_DecodeBitmap( image, imageFile, imageData, 1 );
		break;
	case IMG_FORMAT_BITMAP_ALPHA:
		image->hasAlpha = true;
		Image_DecodeBitmap( image, imageFile, imageData, 1 );
		break;

	case IMG_FORMAT_WAVELET_RGBA:
		image->hasAlpha = true;
		Image_DecodeWavelet( image, imageFile, imageData, 4 );
		break;
	case IMG_FORMAT_WAVELET_RGB:
		image->hasAlpha = false;
		Image_DecodeWavelet( image, imageFile, imageData, 3 );
		break;
	case IMG_FORMAT_WAVELET_LUMINANCE_ALPHA:
		image->hasAlpha = true;
		Image_DecodeWavelet( image, imageFile, imageData, 2 );
		break;
	case IMG_FORMAT_WAVELET_LUMINANCE:
		image->hasAlpha = false;
		Image_DecodeWavelet( image, imageFile, imageData, 1 );
		break;
	case IMG_FORMAT_WAVELET_ALPHA:
		image->hasAlpha = true;
		Image_DecodeWavelet( image, imageFile, imageData, 1 );
		break;

	case IMG_FORMAT_DXT1:
		image->hasAlpha = false;
		Image_DecodeDxtc( image, imageFile, imageData, 8 );
		break;
	case IMG_FORMAT_DXT3:
	case IMG_FORMAT_DXT5:
		image->hasAlpha = true;
		Image_DecodeDxtc( image, imageFile, imageData, 16 );
		break;

	default:
#line 565
		sanityCheckFail( "unhandled case" );
#line 563
		break;
	}
	FS_FreeFile( imageFile );
}

/* Dead-code reconstruction (not original source): Image_FreeRawPixels. Frees raw pixel buffer
   allocated by Image_GetRawPixels. The shipped binary contains an unreferenced copy of this
   function; its original name is not known. */
void Image_FreeRawPixels( GfxRawImage *image )
{
	Z_FreeInternal( image->pixels );
}


int marker_r_imagedecode;
