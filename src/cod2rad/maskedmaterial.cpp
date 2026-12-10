/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
#include "../common/q_shared.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../src/gfx_d3d/r_image_load_obj.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/assertive.h"
#include "cmdline.h"
#include "maskedmaterial.h"

#line 16
static byte *ColorMaskForMaterial(const MaterialInfoRaw *, const GfxRawImage *image);


static MaskedMaterial maskedMaterials[4096];
static int s_maskedMaterialCount;
static byte *AlphaMaskForMaterial(const MaterialInfoRaw *material, const GfxRawImage *image);

static MaskedMaterial *FindExistingMaskedMaterial(const char *name, unsigned flags);

/*
=============
AlphaMaskForMaterial
=============
*/
static byte *AlphaMaskForMaterial(const MaterialInfoRaw *material, const GfxRawImage *image)
{
	int invert, threshold;
	switch (material->toolFlags & MATERIAL_TOOLFLAG_ALPHA_TEST_MASK)
	{
	case MATERIAL_TOOLFLAG_ALPHA_TEST_GT_0:
		invert = 0;
		threshold = 1;
		break;
	case MATERIAL_TOOLFLAG_ALPHA_TEST_GE_128:
		invert = 0;
		threshold = 128;
		break;
	case MATERIAL_TOOLFLAG_ALPHA_TEST_LT_128:
		invert = 255;
		threshold = 128;
		break;
	default:
		return 0;
	}
	int bytes = (image->width * image->height + 7) >> 3;
	byte *mask = (byte *)::operator new(bytes);
	if (!mask)
		ErrorMsg("Couldn't allocate %i bytes for an alpha mask\n", bytes);
	memset(mask, 0, bytes);
	for (int pixel = 0; pixel < image->width * image->height; ++pixel)
	{
		if ((invert ^ image->pixels[pixel].a) >= threshold)
			mask[pixel >> 3] |= 1 << (pixel & 7);
	}
	return mask;
}

/*
=============
ColorMaskForMaterial
=============
*/
static byte *ColorMaskForMaterial(const MaterialInfoRaw *, const GfxRawImage *image)
{
	if ((image->width | image->height) & 3)
		return 0;
	int width = image->width / 4, height = image->height / 4;
	int bytes = 3 * width * height;
	byte *mask = (byte *)::operator new(bytes);
	if (!mask)
		ErrorMsg("Couldn't allocate %i bytes for an alpha mask\n", bytes);
	for (int y = 0; y < height; ++y)
	{
		for (int x = 0; x < width; ++x)
		{
			int color[3] = {0, 0, 0};
			for (int row = 0; row < 4; ++row)
			{
				for (int column = 0; column < 4; ++column)
				{
					const GfxRawPixel &pixel = image->pixels[(4 * y + row) * image->width + 4 * x + column];
					color[0] += pixel.r;
					color[1] += pixel.g;
					color[2] += pixel.b;
				}
			}
			int index = 3 * (x + y * width);
			mask[index + 0] = (color[0] + 8) / 16;
			mask[index + 1] = (color[1] + 8) / 16;
			mask[index + 2] = (color[2] + 8) / 16;
		}
	}
	return mask;
}

/*
=============
FindExistingMaskedMaterial
=============
*/
static MaskedMaterial *FindExistingMaskedMaterial(const char *name, unsigned flags)
{
	for (int i = 0; i < s_maskedMaterialCount; ++i)
		if (maskedMaterials[i].flags == flags && !strcmp(name, (const char *)maskedMaterials[i].material + maskedMaterials[i].material->nameOffset))
			return &maskedMaterials[i];
	return 0;
}

/*
=============
RegisterMaskedMaterial
=============
*/
const MaskedMaterial *RegisterMaskedMaterial(const char *name, unsigned flags)
{
	MaskedMaterial *existing = FindExistingMaskedMaterial(name, flags);
	if (existing)
		return existing;
	const LoadedMaterial *mtlLoaded = MtlRaw_Register(name, flags);
#line 148 "C:\\trees\\cod3\\cod3src\\cod2rad\\maskedmaterial.cpp"
    iassert(mtlLoaded);
    const MaterialInfoRaw *raw = &mtlLoaded->material->info;
	const char *canonicalName = (const char *)raw + raw->nameOffset;
	if (strcmp(name, canonicalName))
		return RegisterMaskedMaterial(canonicalName, flags);
	MaskedMaterial *material = &maskedMaterials[s_maskedMaterialCount];
	material->material = raw;
	material->techSet = mtlLoaded->techSet;
	++s_maskedMaterialCount;
	material->flags = flags;
	GfxRawImage image;
	Image_GetRawPixels((const char *)raw + raw->refImageNameOffset, &image);
	if (!image.pixels)
	{
		material->maskWidth = 0;
		material->maskHeight = 0;
		material->alphaMask = 0;
		material->colorMask = 0;
		return material;
	}
	material->alphaMask = AlphaMaskForMaterial(raw, &image);
	unsigned char *colorMask = ColorMaskForMaterial(raw, &image);
	material->maskWidth = image.width;
	material->maskHeight = image.height;
	material->colorMask = colorMask;
	Z_FreeInternal(image.pixels);
	return material;
}
