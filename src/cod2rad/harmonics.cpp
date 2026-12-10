#line 1 "C:\\trees\\cod3\\cod3src\\cod2rad\\harmonics.cpp"
/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - spherical and hemispherical harmonic
basis evaluation and debug bitmap output.
===========================================================================
*/
#line 17
#include "cmdline.h"
#include "../common/q_shared.h"
#include "../src/universal/assertive.h"
#include <new>

/*
===========================================================================
Harmonic basis tables and polynomial evaluation.
===========================================================================
*/
/*
The table values come from the original image. Their identifiers describe the
sequences; the original table identifiers have not been recovered. The two
shortened large factorial values are preserved. The bitmap counter name and
integer type are preserved in later tool symbols.
*/
static const double factorial[17] =
{
	1.0, 1.0, 2.0, 6.0, 24.0, 120.0, 720.0, 5040.0, 40320.0, 362880.0, 3628800.0, 39916800.0, 479001600.0,
	6227020800.0, 87178291200.0, 130767436800.0, 2092278988800.0
};

static const double oddFactorial[9] =
{
	1.0, 1.0, 3.0, 15.0, 105.0, 945.0, 10395.0, 135135.0, 2027025.0
};

int bmpFileIndex;

#define HSH_COEFF_COUNT_MEM 9
#define SH_COEFF_COUNT_MEM 81

/*
=============
HarmonicNormalizationFactor
=============
*/
/* Dead-code reconstruction (not original source): HarmonicNormalizationFactor. Computes harmonic
   normalization; the standalone copy is unused after basis evaluation is inlined. Its original name
   is not known. */
#line 53
static double HarmonicNormalizationFactor( int degree, int order, double solidAngle )
{
	return sqrt( ( ( 2 * degree + 1 ) * factorial[degree - order] )
		/ ( solidAngle * factorial[degree + order] ) );
}

/*
=============
EvaluateAssociatedLegendre
=============
*/
/* Dead-code reconstruction (not original source): EvaluateAssociatedLegendre. Evaluates associated
   Legendre polynomial P_l^m(x) for the unused standalone harmonic routines. Its original name is
   not known. */
static double EvaluateAssociatedLegendre( int degree, int order, double coordinate )
{
	double diagonal = oddFactorial[order];

	if ( order > 0 )
	{
		double radialSquared = 1.0 - coordinate * coordinate;

		if ( order & 1 )
			diagonal *= sqrt( radialSquared );
		for ( int step = 2; step < order; step += 2 )
			diagonal *= radialSquared;
	}

	if ( degree == order )
		return diagonal;

	double current = ( 2 * order + 1 ) * coordinate * diagonal;
	for ( int k = order + 2; k <= degree; ++k )
	{
		double next = ( ( 2 * k - 1 ) * coordinate * current
			- ( k + order - 1 ) * diagonal ) / ( k - order );
		diagonal = current;
		current = next;
	}
	return current;
}

/* Dead-code reconstruction (not original source): EvaluateHarmonicBasis. Evaluates real
   spherical/hemispherical harmonic basis for the unused standalone harmonic routines. Its original
   name is not known. */
static float EvaluateHarmonicBasis( int degree, int order, double solidAngle,
	double phi, double coordinate )
{
	double normalization = HarmonicNormalizationFactor( degree, abs( order ), solidAngle );
	double polynomial = EvaluateAssociatedLegendre( degree, abs( order ), coordinate );
	double result;

	if ( order == 0 )
		result = normalization * polynomial;
	else if ( order > 0 )
		result = sqrt( 2.0 ) * normalization * cos( order * phi ) * polynomial;
	else
		result = sqrt( 2.0 ) * normalization * sin( -order * phi ) * polynomial;
	return (float)result;
}

/*
=============
AllocateHemisphericalHarmonicBasis
=============
*/
/* Dead-code reconstruction (not original source): AllocateHemisphericalHarmonicBasis. Allocates and
   populates unused standalone hemispherical harmonic basis vectors. Its original name is not known. */
float *AllocateHemisphericalHarmonicBasis( const vec3_t *directions, int directionCount )
{
	float (*coefficients)[HSH_COEFF_COUNT_MEM] = new ( std::nothrow ) float[directionCount][HSH_COEFF_COUNT_MEM];
	if ( !coefficients )
		ErrorMsg( "Couldn't allocate %i bytes for %i hemispherical harmonic basis vectors",
			sizeof( float ) * directionCount * HSH_COEFF_COUNT_MEM, directionCount );

	memset( coefficients, 0, sizeof( coefficients ) );
	for ( int directionIndex = 0; directionIndex < directionCount; ++directionIndex )
	{
		double coordinate = 2 * directions[directionIndex][2] - 1;
		double phi = atan2( (double)directions[directionIndex][1],
			(double)directions[directionIndex][0] );
		int coeffIndex = 0;

		for ( int degree = 0; degree < 3; ++degree )
		{
			for ( int order = -degree; order <= degree; ++order )
			{
				coefficients[directionIndex][coeffIndex++] =
					EvaluateHarmonicBasis( degree, order, 2 * M_PI, phi, coordinate );
			}
		}
#line 221
		sanityCheck( coeffIndex == HSH_COEFF_COUNT_MEM );
	}
	return &coefficients[0][0];
}

/*
=============
AllocateSphericalHarmonicBasis
=============
*/
/* Dead-code reconstruction (not original source): AllocateSphericalHarmonicBasis. Allocates and
   populates unused standalone spherical harmonic basis vectors. Its original name is not known. */
float *AllocateSphericalHarmonicBasis( const vec3_t *directions, int directionCount )
{
	float (*coefficients)[SH_COEFF_COUNT_MEM] = new ( std::nothrow ) float[directionCount][SH_COEFF_COUNT_MEM];
	if ( !coefficients )
		ErrorMsg( "Couldn't allocate %i bytes for %i hemispherical harmonic basis vectors",
			sizeof( float ) * directionCount * SH_COEFF_COUNT_MEM, directionCount );

	memset( coefficients, 0, sizeof( coefficients ) );
	for ( int directionIndex = 0; directionIndex < directionCount; ++directionIndex )
	{
		double coordinate = directions[directionIndex][2];
		double phi = atan2( (double)directions[directionIndex][1],
			(double)directions[directionIndex][0] );
		int coeffIndex = 0;

		for ( int degree = 0; degree < 9; ++degree )
		{
			for ( int order = -degree; order <= degree; ++order )
			{
				coefficients[directionIndex][coeffIndex++] =
					EvaluateHarmonicBasis( degree, order, 4 * M_PI, phi, coordinate );
			}
		}
#line 264
		sanityCheck( coeffIndex == SH_COEFF_COUNT_MEM );
	}
	return &coefficients[0][0];
}

/*
Dead-code reconstruction (not original source)

Harmonic debug bitmap writers (24-bit BMP output for spherical and
hemispherical basis visualization). The point routine omits file output.
*/
#line 211
#include "../src/universal/com_math.h"

/* Dead-code reconstruction (not original source): WriteHarmonicBitmapBytes. Writes a 24-bit BMP for
   the unused standalone harmonic debug bitmap writers. Its original name is not known. */
static void WriteHarmonicBitmapBytes( const byte *pixels, int width, int height )
{
	char filename[1024];
	sprintf( filename, "zz_%04i.bmp", bmpFileIndex );
	FILE *file = fopen( filename, "wb" );
	if ( !file )
		return;

	++bmpFileIndex;
	int pixelCount = width * height;
	BITMAPFILEHEADER fileHeader;
	BITMAPINFOHEADER infoHeader;
	memset( &fileHeader, 0, sizeof( fileHeader ) );
	fileHeader.bfType = 0x4D42;
	fileHeader.bfSize = sizeof( fileHeader ) + sizeof( infoHeader ) + 3 * pixelCount;
	fileHeader.bfOffBits = sizeof( fileHeader ) + sizeof( infoHeader );
	memset( &infoHeader, 0, sizeof( infoHeader ) );
	infoHeader.biSize = sizeof( infoHeader );
	infoHeader.biWidth = width;
	infoHeader.biHeight = height;
	infoHeader.biPlanes = 1;
	infoHeader.biBitCount = 24;
	infoHeader.biCompression = BI_RGB;

	fwrite( &fileHeader, sizeof( fileHeader ), 1, file );
	fwrite( &infoHeader, sizeof( infoHeader ), 1, file );
	fwrite( pixels, pixelCount, 3, file );
	fclose( file );
}

/*
=============
WriteHarmonicBitmapFloats
=============
*/
/* Dead-code reconstruction (not original source): WriteHarmonicBitmapFloats. Writes a float-RGB 24-bit
   debug BMP for the unused standalone harmonic routines. Its original name is not known. */
void WriteHarmonicBitmapFloats( const vec3_t *pixels, int width, int height )
{
	char filename[1024];
	sprintf( filename, "zz_%04i.bmp", bmpFileIndex );
	FILE *file = fopen( filename, "wb" );
	if ( !file )
		return;

	++bmpFileIndex;
	int pixelCount = width * height;
	BITMAPFILEHEADER fileHeader;
	memset( &fileHeader, 0, sizeof( fileHeader ) );
	fileHeader.bfType = 0x4D42;
	fileHeader.bfSize = sizeof( fileHeader ) + sizeof( BITMAPINFOHEADER ) + 3 * pixelCount;
	fileHeader.bfOffBits = sizeof( fileHeader ) + sizeof( BITMAPINFOHEADER );
	BITMAPINFOHEADER infoHeader;
	memset( &infoHeader, 0, sizeof( infoHeader ) );
	infoHeader.biSize = sizeof( infoHeader );
	infoHeader.biWidth = width;
	infoHeader.biHeight = height;
	infoHeader.biPlanes = 1;
	infoHeader.biBitCount = 24;
	infoHeader.biCompression = BI_RGB;

	fwrite( &fileHeader, sizeof( fileHeader ), 1, file );
	fwrite( &infoHeader, sizeof( infoHeader ), 1, file );
	for ( int pixelIndex = 0; pixelIndex < width * height; ++pixelIndex )
	{
		fputc( ftol( 255.0f * min( 1.0f, max( 0.0f, pixels[pixelIndex][2] ) ) ), file );
		fputc( ftol( 255.0f * min( 1.0f, max( 0.0f, pixels[pixelIndex][1] ) ) ), file );
		fputc( ftol( 255.0f * min( 1.0f, max( 0.0f, pixels[pixelIndex][0] ) ) ), file );
	}
	fclose( file );
}


enum { HARMONIC_BITMAP_SIDE = 32, HARMONIC_SPHERE_BITMAP_WIDTH = 2 * HARMONIC_BITMAP_SIDE };

/*
=============
PackHarmonicBitmapPixel
=============
*/
/* Dead-code reconstruction (not original source): PackHarmonicBitmapPixel. Packs a harmonic bitmap
   pixel for the unused standalone bitmap writers. Its original name is not known. */
#line 282
static void PackHarmonicBitmapPixel( const vec3_t rgb, byte *bgr )
{
	bgr[2] = (byte)ftol( 255.0f * min( 1.0f, max( 0.0f, rgb[0] ) ) );
	bgr[1] = (byte)ftol( 255.0f * min( 1.0f, max( 0.0f, rgb[1] ) ) );
	bgr[0] = (byte)ftol( 255.0f * min( 1.0f, max( 0.0f, rgb[2] ) ) );
}

/*
=============
WriteHarmonicDirectionHemisphere
=============
*/
/* Dead-code reconstruction (not original source): WriteHarmonicDirectionHemisphere. Renders a
   hemisphere direction debug BMP for the unused standalone harmonic routines. Its original name is
   not known. */
void WriteHarmonicDirectionHemisphere( const vec3_t direction )
{
	byte image[HARMONIC_BITMAP_SIDE][HARMONIC_BITMAP_SIDE][3];
	memset( image, 0, sizeof( image ) );
	for ( int row = 0; row < (int)ARRAY_COUNT( image ); ++row )
	{
		vec3_t dir;
		dir[1] = ( row + 0.5f ) * ( 1.0f / HARMONIC_BITMAP_SIDE ) * 2.0f - 1.0f;
		for ( int column = 0; column < (int)ARRAY_COUNT( image[0] ); ++column )
		{
			dir[0] = ( column + 0.5f ) * ( 1.0f / HARMONIC_BITMAP_SIDE ) * 2.0f - 1.0f;
			float lenSq = dir[0] * dir[0] + dir[1] * dir[1];
			float radialSquared = 1.0f - lenSq;
			if ( radialSquared < 0.0f )
				continue;
			dir[2] = sqrt( radialSquared );
			vec3_t rgb;
			rgb[0] = Vec3Dot( direction, dir );
			if ( rgb[0] > 0.0f )
			{
				rgb[1] = rgb[0];
				rgb[2] = rgb[0];
				PackHarmonicBitmapPixel( rgb, image[row][column] );
			}
		}
	}
	WriteHarmonicBitmapBytes( &image[0][0][0], ARRAY_COUNT( image[0] ), ARRAY_COUNT( image ) );
}

/*
=============
WriteHarmonicDirectionSphere
=============
*/
/* Dead-code reconstruction (not original source): WriteHarmonicDirectionSphere. Renders a sphere
   direction debug BMP for the unused standalone harmonic routines. Its original name is not known. */
void WriteHarmonicDirectionSphere( const vec3_t direction )
{
	byte image[HARMONIC_BITMAP_SIDE][HARMONIC_SPHERE_BITMAP_WIDTH][3];
	memset( image, 0, sizeof( image ) );
	for ( int row = 0; row < (int)ARRAY_COUNT( image ); ++row )
	{
		vec3_t dir;
		dir[1] = ( row + 0.5f ) * ( 1.0f / HARMONIC_BITMAP_SIDE ) * 2.0f - 1.0f;
		for ( int column = 0; column < (int)ARRAY_COUNT( image[0] ) / 2; ++column )
		{
			dir[0] = ( column + 0.5f ) * ( 1.0f / HARMONIC_BITMAP_SIDE ) * 2.0f - 1.0f;
			float lenSq = dir[0] * dir[0] + dir[1] * dir[1];
			float radialSquared = 1.0f - lenSq;
			if ( radialSquared < 0.0f )
				continue;
			dir[2] = sqrtf( radialSquared );
			vec3_t rgb;
			rgb[0] = Vec3Dot( direction, dir );
			if ( rgb[0] > 0.0f )
			{
				rgb[1] = rgb[0];
				rgb[2] = rgb[0];
				PackHarmonicBitmapPixel( rgb, image[row][column] );
			}

			dir[2] = -dir[2];
			rgb[0] = Vec3Dot( direction, dir );
			if ( rgb[0] > 0.0f )
			{
				rgb[1] = rgb[0];
				rgb[2] = rgb[0];
				PackHarmonicBitmapPixel( rgb, image[row][column + ARRAY_COUNT( image[0] ) / 2] );
			}
		}
	}
	WriteHarmonicBitmapBytes( &image[0][0][0], ARRAY_COUNT( image[0] ), ARRAY_COUNT( image ) );
}

/*
=============
RasterizeHarmonicDirectionPoints
=============
*/
/* Dead-code reconstruction (not original source): RasterizeHarmonicDirectionPoints. Plots sample
   directions into a local bitmap buffer for the unused standalone harmonic routines. Its original
   name is not known. */
void RasterizeHarmonicDirectionPoints( const vec3_t *directions, int directionCount )
{
	byte image[HARMONIC_BITMAP_SIDE][HARMONIC_SPHERE_BITMAP_WIDTH][3];
	for ( int directionIndex = 0; directionIndex < directionCount; ++directionIndex )
	{
		int column = ftol( ( directions[directionIndex][0] + 1.0f ) * 0.5f * HARMONIC_BITMAP_SIDE );
		int row = ftol( ( directions[directionIndex][1] + 1.0f ) * 0.5f * HARMONIC_BITMAP_SIDE );
		if ( directions[directionIndex][2] < 0.0f )
			PackHarmonicBitmapPixel( colorRed, image[row][column + HARMONIC_BITMAP_SIDE] );
		else
			PackHarmonicBitmapPixel( colorRed, image[row][column] );
	}
}

/*
=============
WriteSphericalHarmonicBitmap
=============
*/
/* Dead-code reconstruction (not original source): WriteSphericalHarmonicBitmap. Renders spherical
   harmonic coefficients to a debug BMP for the unused standalone harmonic routines. Its original
   name is not known. */
void WriteSphericalHarmonicBitmap( const float *coefficients[3], int bandCount )
{
	byte image[HARMONIC_BITMAP_SIDE][HARMONIC_SPHERE_BITMAP_WIDTH][3];
	memset( image, 0, sizeof( image ) );
	for ( int row = 0; row < (int)ARRAY_COUNT( image ); ++row )
	{
		vec2_t dir;
		dir[1] = ( row + 0.5f ) * ( 1.0f / HARMONIC_BITMAP_SIDE ) * 2.0f - 1.0f;
		for ( int column = 0; column < (int)ARRAY_COUNT( image[0] ) / 2; ++column )
		{
			dir[0] = ( column + 0.5f ) * ( 1.0f / HARMONIC_BITMAP_SIDE ) * 2.0f - 1.0f;
			float lenSq = dir[0] * dir[0] + dir[1] * dir[1];
			double radialSquared = 1.0f - lenSq;
			if ( radialSquared < 0.0 )
				continue;
			double z = sqrt( radialSquared );
			double phi = atan2f( dir[1], dir[0] );
			vec3_t rgb[2] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
			for ( int degree = 0; degree < bandCount; ++degree )
			{
				for ( int order = -degree; order <= degree; ++order )
				{
					int index = degree * ( degree + 1 ) + order;
					float basis = EvaluateHarmonicBasis( degree, order, 4 * M_PI, phi, z );
					rgb[0][0] += coefficients[0][index] * basis;
					rgb[0][1] += coefficients[1][index] * basis;
					rgb[0][2] += coefficients[2][index] * basis;

					basis = EvaluateHarmonicBasis( degree, order, 4 * M_PI, phi, -z );
					rgb[1][0] += coefficients[0][index] * basis;
					rgb[1][1] += coefficients[1][index] * basis;
					rgb[1][2] += coefficients[2][index] * basis;
				}
			}
			PackHarmonicBitmapPixel( rgb[0], image[row][column] );
			PackHarmonicBitmapPixel( rgb[1], image[row][column + ARRAY_COUNT( image[0] ) / 2] );
		}
	}
	WriteHarmonicBitmapBytes( &image[0][0][0], ARRAY_COUNT( image[0] ), ARRAY_COUNT( image ) );
}

/*
=============
WriteHemisphericalHarmonicBitmap
=============
*/
/* Dead-code reconstruction (not original source): WriteHemisphericalHarmonicBitmap. Renders
   hemispherical harmonic coefficients to a debug BMP for the unused standalone harmonic routines.
   Its original name is not known. */
void WriteHemisphericalHarmonicBitmap( const float *coefficients[3], int bandCount )
{
	byte image[HARMONIC_BITMAP_SIDE][HARMONIC_BITMAP_SIDE][3];
	memset( image, 0, sizeof( image ) );
	for ( int row = 0; row < (int)ARRAY_COUNT( image ); ++row )
	{
		vec2_t dir;
		dir[1] = ( row + 0.5f ) * ( 1.0f / HARMONIC_BITMAP_SIDE ) * 2.0f - 1.0f;
		for ( int column = 0; column < (int)ARRAY_COUNT( image[0] ); ++column )
		{
			dir[0] = ( column + 0.5f ) * ( 1.0f / HARMONIC_BITMAP_SIDE ) * 2.0f - 1.0f;
			float lenSq = dir[0] * dir[0] + dir[1] * dir[1];
			double radialSquared = 1.0f - lenSq;
			if ( radialSquared < 0.0 )
				continue;
			double z = sqrt( radialSquared );
			double phi = atan2f( dir[1], dir[0] );
			vec3_t rgb = { 0.0f, 0.0f, 0.0f };
			for ( int degree = 0; degree < bandCount; ++degree )
			{
				for ( int order = -degree; order <= degree; ++order )
				{
					int index = degree * ( degree + 1 ) + order;
					float basis = EvaluateHarmonicBasis( degree, order, 2 * M_PI, phi, z );
					rgb[0] += coefficients[0][index] * basis;
					rgb[1] += coefficients[1][index] * basis;
					rgb[2] += coefficients[2][index] * basis;
				}
			}
			PackHarmonicBitmapPixel( rgb, image[row][column] );
		}
	}
	WriteHarmonicBitmapBytes( &image[0][0][0], ARRAY_COUNT( image[0] ), ARRAY_COUNT( image ) );
}
