/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - lightmap sample storage, directional
lighting, and relighting.
===========================================================================
*/
#line 8
#include "cmdline.h"
#include <new>
#include <float.h>
#include <math.h>
#include <string.h>
#include "../src/universal/com_math.h"
#include "../src/universal/assertive.h"
#include "../common/q_round.h"
#include "../common/q_shared.h"
#include "../common/bspfile.h"
#include "lighting.h"
#include "geometry.h"
#include "threads.h"
#include "bleeding.h"
#include "checksum.h"

int GetPointLightCount();

#define diskLightmapPixels ((LightmapPixel *)lightBytes)

#line 1 "C:\\trees\\cod3\\cod3src\\cod2rad\\lighting.cpp"
static bool ClampColor(const float[3], float[3]);
static void DecodeNormalFromBytes(int, int, float *const);
static float GetLightingApproximationError(const float (*const)[3], const float *const, const float *const, const float *const);
static void GetColorsForHighlightDir(const float (*const)[3], const float *const, float *const, float *const);
static void GetGradientOfLightingErrorFunctionWithRespectToDir(const float (*const)[3], const float *const, const float *const, const float *const, float *const);
static void GetInitialLightingHighlightDir(const float (*const)[3], float *const);
static void DecodeSecondaryLighting(int, int, int, float *const, float *const, float *const);
static void CalculateLightingForBasisDirs(const LightingSampleVars *, float (*const)[3]);
static void GetBleedFixingLightingForBasisDirs(int, int, int, float (*const)[3]);
static bool GetPrimaryVisibilitySample(const LightingSample *, int, int, int, int, int, float *);
static void NormalizeLightmapSample(int, int, int, int);
static bool CanUseRelightFile(FILE *);
static void ImproveLightingApproximation(const float (*const)[3], float *const, float *const, float *const);
static void GetLightingApproximation(const float (*)[3], float *, float *, float *);
static void StoreLightBytes(int, int, int, const float (*const)[3], const float (*const)[2]);
static void BuildFinalLightmapSample(int, int, int, int);

void ForEachLightingSample(void(*callback)(int, int, int, int), int threads);
LightingGlobals lightingGlob;

extern const float lightmapLuminanceWeights[3] = {0.299f, 0.587f, 0.114f};

static unsigned __int64 SuppressedSampleIndex(int triangleIndex, int sampleIndex);
static float DiffuseLightFromNormal(const float normal[3]);


static int CompareSuppressedSamples(const void *left, const void *right);
static bool DoesFileFloatHaveExpectedValue(FILE *file, float expected);
static bool DoesFileIntHaveExpectedValue(FILE *file, int expected);
static bool DoesFileBoolHaveExpectedValue(FILE *file, bool expected);
static void InitUsefulSamples(LightingSample *sample, int);
static void CountUsefulSamples(LightingSample *sample, int index);
void PerLightmapCallbackWrapper(int index, int thread);
static void PerLightingSampleCallbackWrapper(int index, int thread);

static byte EncodeNormalComponent(const float *normal, int axis);
void ApplySkyLightingWork(int index, int);
static void GetPrimaryVisibilityFinalValues(const LightingSample *sample, int lightmap, int s, int t, float (*const values)[2]);
static float ClampedLightingDot(const float *a, const float *b);
static void AdjustSampleColor(LightingSample *sample, int);
static void EvaluateSecondaryLighting(const float *base, const float *highlight, const float *highlightDir, const float *normal, float *out);
static int GetMapRelightChecksum();

extern float Vec3Max(const float[3]);
extern void ApplySkyLightingToSampleVars(LightingSampleVars *);


#line 95


/*
=============
DecodeNormalFromBytes
=============
*/
static void DecodeNormalFromBytes(int x, int y, float *const normal)
{
	normal[0] = x * (4.0f / 255.0f) - 2.0f;
	normal[1] = y * (4.0f / 255.0f) - 2.0f;
	float r = normal[0] * normal[0] + normal[1] * normal[1];
	float scale = normal[2] = 1.0f / sqrtf(r + 1.0f);
	normal[0] *= scale;
	normal[1] *= scale;
}

/*
=============
EncodeNormalComponent
=============
*/
/* Dead-code reconstruction (not original source): EncodeNormalComponent. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 117
static byte EncodeNormalComponent(const float *normal, int axis)
{
	float value = normal[axis] / normal[2] * 0.25f + 0.5f;
	return EncodeFloatInByte(value);
}

/*
=============
RegisterLightmap
=============
*/
void RegisterLightmap( int lmapIndex )
{
#line 445
    iassert( lmapIndex != LIGHTMAP_NONE );
    iassert( lightingGlob.lmapDefs == NULL );
    if ( lightingGlob.lmapCount < lmapIndex + 1 )
        lightingGlob.lmapCount = lmapIndex + 1;
}


/*
=============
InitLightingSamples
=============
*/
void InitLightingSamples()
{
#line 455
    assertWithInt( lightingGlob.lmapCount >= 0, lightingGlob.lmapCount );
    lightingGlob.lmapDefs = new (std::nothrow) LightingSampleMap[lightingGlob.lmapCount];
    if ( !lightingGlob.lmapDefs )
        ErrorMsg( "Couldn't allocate %g MB for lightmap data in %i lightmaps\n", lightingGlob.lmapCount * (sizeof( LightingSampleMap ) / (1024.0f * 1024.0f)), lightingGlob.lmapCount );
    memset( lightingGlob.lmapDefs, 0, sizeof( LightingSampleMap ) * lightingGlob.lmapCount );
    lightingGlob.numPointLightsPlusTwo = GetPointLightCount() + 2;
    numLightBytes = 12 * LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN * lightingGlob.lmapCount;
    memset( lightingGlob.threadLastSuppressed, -1, sizeof( lightingGlob.threadLastSuppressed ) );
    lightingGlob.suppressedRangeCount = 0;
}


/*
=============
GetLightingSampleVarsForIndex
=============
*/
LightingSampleVars *GetLightingSampleVarsForIndex( LightingSampleIndex index )
{
    LightingSample *sample = &lightingGlob.lmapDefs[index.fields.lightmapIndex].samples[index.fields.t][index.fields.s];
#line 476
    iassert( sample->vars );
    return sample->vars;
}


/*
=============
GetLightingSample
=============
*/
LightingSample *GetLightingSample( int lmapIndex, int s, int t )
{
#line 483
    bcassert( lmapIndex, lightingGlob.lmapCount );
    bcassert( s, LMAP_WIDTH_MIN );
    bcassert( t, LMAP_HEIGHT_MIN );
    return &lightingGlob.lmapDefs[lmapIndex].samples[t][s];
}


/*
=============
GetLightingSubSample
=============
*/
void GetLightingSubSample( int lmapIndex, float sScaledByMax, float tScaledByMax, LightingSubSample *subSample )
{
#line 496
    bcassert( lmapIndex, MAX_MAP_LIGHTMAPS );
    iassert( subSample );
    int s = (int)(float)floor( sScaledByMax );
    int t = (int)(float)floor( tScaledByMax );
#line 502
    assertMsg( s >= 0 && s < LMAP_WIDTH_MAX && t >= 0 && t < LMAP_HEIGHT_MAX, va( "%i: %g %g\n", lmapIndex, sScaledByMax, tScaledByMax ) );
    subSample->x = s & 1;
    subSample->y = t & 1;
    subSample->sample = &lightingGlob.lmapDefs[lmapIndex].samples[t / 2][s / 2];
}


/*
=============
PerUsefulLightingSampleCallbackWrapper
=============
*/
static void PerUsefulLightingSampleCallbackWrapper(int index, int thread)
{
	LightingSample *sample = &((LightingSample *)lightingGlob.lmapDefs)[index];
	if (sample->areaX2 != 0.0f)
		lightingGlob.usefulSampleCallback(sample, thread);
}

/*
=============
PerLightingSampleCallbackWrapper
=============
*/
static void PerLightingSampleCallbackWrapper(int index, int thread)
{
	int lightmap = index / (LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN);
	index %= LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN;
	lightingGlob.sampleCoordCallback(lightmap, index % LMAP_WIDTH_MIN, index / LMAP_WIDTH_MIN, thread);
}

/*
=============
PerLightmapCallbackWrapper
=============
*/
void PerLightmapCallbackWrapper(int index, int thread)
{
	lightingGlob.wholeLightmapCallback(&lightingGlob.lmapDefs[index].samples[0][0], index, thread);
}

/*
=============
ForEachUsefulLightingSample
=============
*/
void ForEachUsefulLightingSample(void(*callback)(LightingSample *, int), int threads)
{
	lightingGlob.usefulSampleCallback = callback;
	ForEachQuantum(lightingGlob.lmapCount * LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN, PerUsefulLightingSampleCallbackWrapper, threads);
}

/*
=============
ForEachLightingSample
=============
*/
/* Dead-code reconstruction (not original source): ForEachLightingSample. Dispatches a per-sample
   lighting callback across lightmaps via ForEachQuantum. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
void ForEachLightingSample(void(*callback)(int, int, int, int), int threads)
{
	lightingGlob.sampleCoordCallback = callback;
	ForEachQuantum(lightingGlob.lmapCount * LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN, PerLightingSampleCallbackWrapper, threads);
}

/*
=============
ForEachLightmap
=============
*/
/* Dead-code reconstruction (not original source): ForEachLightmap. Dispatches a whole-lightmap
   callback across lightmaps via ForEachQuantum. The shipped binary contains an unreferenced copy of
   this function; its original name is not known. */
void ForEachLightmap(void(*callback)(LightingSample *, int, int), int threads)
{
	lightingGlob.wholeLightmapCallback = callback;
	ForEachQuantum(lightingGlob.lmapCount, PerLightmapCallbackWrapper, threads);
}

/*
=============
CountUsefulSamples
=============
*/
static void CountUsefulSamples(LightingSample *sample, int index)
{
	++lightingGlob.usefulSampleCount;
}

/*
=============
InitUsefulSamples
=============
*/
static void InitUsefulSamples( LightingSample *sample, int )
{
#line 578
    iassert( sample->vars == NULL );
    sample->vars = &lightingGlob.sampleVars[lightingGlob.usefulSampleCount];
    sample->vars->skyInfluences = lightingGlob.skyInfluenceArray + lightingGlob.usefulSampleCount * options.radiosityTraceCount;
    ++lightingGlob.usefulSampleCount;
}


/*
=============
LightingSampleAreasFinished
=============
*/
void LightingSampleAreasFinished()
{
#line 589
    iassert( lightingGlob.totalSampleCount == 0 );
    lightingGlob.totalSampleCount = lightingGlob.lmapCount * LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN;
#line 592
    iassert( lightingGlob.usefulSampleCount == 0 );
    ForEachUsefulLightingSample( CountUsefulSamples, 1 );
#line 595
    vassert( lightingGlob.usefulSampleCount <= lightingGlob.totalSampleCount, "%i, %i", lightingGlob.usefulSampleCount, lightingGlob.totalSampleCount );
    lightingGlob.sampleVars = new (std::nothrow) LightingSampleVars[lightingGlob.usefulSampleCount];
    int bytes = sizeof( LightingSampleVars ) * lightingGlob.usefulSampleCount;
    if ( !lightingGlob.sampleVars )
        ErrorMsg( "Couldn't allocate %.2g MB for %i useful lighting samples", bytes / (1024.0f * 1024.0f), lightingGlob.usefulSampleCount );
    memset( lightingGlob.sampleVars, 0, bytes );
    lightingGlob.skyInfluenceArray = new (std::nothrow) float[options.radiosityTraceCount * lightingGlob.usefulSampleCount];
    bytes = sizeof( float ) * options.radiosityTraceCount * lightingGlob.usefulSampleCount;
    if ( !lightingGlob.skyInfluenceArray )
        ErrorMsg( "Couldn't allocate %.2g MB for sky influences on %i useful lighting samples", bytes / (1024.0f * 1024.0f), lightingGlob.usefulSampleCount );
    memset( lightingGlob.skyInfluenceArray, 0, bytes );
    lightingGlob.usefulSampleCount = 0;
    ForEachUsefulLightingSample( InitUsefulSamples, 1 );
}


/*
=============
AdjustSampleColor
=============
*/
static void AdjustSampleColor(LightingSample *sample, int)
{
	if (sample->vars)
	{
		float *color = sample->vars->color;
		float maximum = Vec3Max(color);
		if (maximum != 0.0f)
			Vec3Scale(color, I_fmin(0.99f / maximum, options.radiosityScale), color);
	}
}

/*
=============
LightingSampleColorsFinished
=============
*/
void LightingSampleColorsFinished()
{
	ForEachUsefulLightingSample(AdjustSampleColor, options.threads);
}

/*
=============
WeightedTraceProduct
=============
*/
void WeightedTraceProduct( const LightingSampleVars *sampleVars, float color[3] )
{
#line 641
    iassert( sampleVars );
    Vec3Mul( sampleVars->incidentLight, sampleVars->color, color );
}


/*
=============
InitBasisDirs
=============
*/
void InitBasisDirs()
{
#line 658
    rangeassert( options.basisDirCount, LIGHTING_BASIS_COUNT_MIN, LIGHTING_BASIS_COUNT_MAX );
	lightingGlob.basisDirCount = options.basisDirCount;
	lightingGlob.basisDirs = new (std::nothrow) float[lightingGlob.basisDirCount][3];
	if (!lightingGlob.basisDirs)
		ErrorMsg("Out of memory allocating %i lighting basis directions", lightingGlob.basisDirCount);
	float step = 0.5f / lightingGlob.basisDirCount;
	float radius = 0.5f * step;
	float x = 0.0f, y = 1.0f;
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
	{
		lightingGlob.basisDirs[i][0] = radius * y;
		lightingGlob.basisDirs[i][1] = radius * x;
		lightingGlob.basisDirs[i][2] = sqrt(1.0f - radius * radius);
		radius += step;
		float oldx = x;
		x = x * -0.7373689f - y * 0.6754903f;
		y = y * -0.7373689f - oldx * -0.6754903f;
	}
}

/*
=============
GatherSurfaceIncidentEnergyForLightFromDir
=============
*/
void GatherSurfaceIncidentEnergyForLightFromDir(const float energy[3], const float direction[3], float out[][3])
{
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
	{
		float cosine = Vec3Dot(lightingGlob.basisDirs[i], direction);
		if (cosine > 0.0f)
			Vec3Mad(out[i], cosine, energy, out[i]);
	}
}

/*
=============
Degamma
=============
*/
float Degamma(float color)
{
#line 704
    assertWithFloat( color >= 0, color );
	return ::pow(color, options.gamma);
}

/*
=============
DegammaColor
=============
*/
void DegammaColor(float *const color)
{
	color[0] = Degamma(color[0]);
	color[1] = Degamma(color[1]);
	color[2] = Degamma(color[2]);
}

/*
=============
GammaCorrect
=============
*/
float GammaCorrect(float color)
{
#line 722
    assertWithFloat( color >= -1.0e-4f, color );
	if (color <= 0.0f)
		return 0.0f;
	float reciprocalGamma = 1.0f / options.gamma;
	return ::pow(color, reciprocalGamma);
}

/*
=============
GammaCorrectColor
=============
*/
void GammaCorrectColor(float color[3])
{
	color[0] = GammaCorrect(color[0]);
	color[1] = GammaCorrect(color[1]);
	color[2] = GammaCorrect(color[2]);
}

/*
=============
EncodeFloatInByte
=============
*/
unsigned char EncodeFloatInByte( float f )
{
    if ( f <= 0.0f )
        return 0;
    if ( f >= 1.0f )
        return 255;
    return FastRound( f * 255.0f );
}


/* Dead-code reconstruction (not original source): EncodeNormalizedFloatChannels. Quantizes 3 channels
   of range-normalized floats to bytes via EncodeFloatInByte. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
void EncodeNormalizedFloatChannels(const float *src, int count, const float (*ranges)[2], byte *dst)
{
	for (int channel = 0; channel < 3; ++channel)
	{
		for (int i = 0; i < count; ++i)
			dst[channel * count + i] = EncodeFloatInByte((src[channel * count + i] - ranges[i][0]) / (ranges[i][1] - ranges[i][0]));
	}
}

/*
=============
DiffuseLightFromNormal
=============
*/
/* Dead-code reconstruction (not original source): DiffuseLightFromNormal. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 692
static float DiffuseLightFromNormal(const float normal[3])
{
	return normal[2] * 0.5f + 0.5f;
}

/*
=============
ClampedLightingDot
=============
*/
/* Dead-code reconstruction (not original source): ClampedLightingDot. Computes a clamped light
   contribution for the unused standalone secondary-light evaluator. Its original name is not known. */
#line 702
static float ClampedLightingDot(const float *a, const float *b)
{
    float value = Vec3Dot(a, b);
    return I_fmax(value, 0.0f);
}


/*
=============
GetLightingApproximationError
=============
*/
static float GetLightingApproximationError(const float (*const colors)[3], const float *const base, const float *const highlight, const float *const direction)
{
	float error = 0.0f;
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
	{
		float diffuse = lightingGlob.basisDirs[i][2] * 0.5f + 0.5f;
		float direct = I_fmax(Vec3Dot(direction, lightingGlob.basisDirs[i]), 0.0f);
		float approximation[3] = {base[0] * diffuse + highlight[0] * direct, base[1] * diffuse + highlight[1] * direct, base[2] * diffuse + highlight[2] * direct};
		error += Vec3DistanceSq(approximation, colors[i]);
	}
	return error;
}

/*
=============
ClampColor
=============
*/
static bool ClampColor(const float input[3], float output[3])
{
	bool clipped = false;
	for (int i = 0; i < 3; ++i)
	{
		if (input[i] < 0.0f)
		{
			output[i] = 0.0f;
			clipped = true;
		}
		else if (input[i] > 1.0f)
		{
			output[i] = 1.0f;
			clipped = true;
		}
		else
		{
			output[i] = input[i];
		}
	}
	return clipped;
}

/*
=============
GetColorsForHighlightDir
=============
*/
static void GetColorsForHighlightDir(const float (*const colors)[3], const float *const direction, float *const base, float *const highlight)
{
	float aa = 0.0f, ab = 0.0f, bb = 0.0f;
	float ay[3], by[3];
	Vec3Clear(ay);
	Vec3Clear(by);
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
	{
		float a = 0.5f * lightingGlob.basisDirs[i][2] + 0.5f;
		float b = ClampedLightingDot(lightingGlob.basisDirs[i], direction);
		aa += a * a;
		ab += a * b;
		bb += b * b;
		const float *color = colors[i];
		Vec3Mad(ay, a, color, ay);
		Vec3Mad(by, b, color, by);
	}
	float det = aa * bb - ab * ab;
	if (det == 0.0f)
	{
		Vec3Set(base, 0.0f, 0.0f, 0.0f);
		Vec3Set(highlight, 0.0f, 0.0f, 0.0f);
		return;
	}
	float inverse = 1.0f / det;
	float first[3], second[3];
	for (int j = 0; j < 3; j++)
	{
		first[j] = (ay[j] * bb - by[j] * ab) * inverse;
		second[j] = (by[j] * aa - ay[j] * ab) * inverse;
	}
	if (ClampColor(second, highlight))
	{
		Vec3Mad(ay, -ab, highlight, first);
		Vec3Scale(first, 1.0f / aa, first);
	}
	if (ClampColor(first, base))
	{
		Vec3Mad(by, -ab, base, second);
		Vec3Scale(second, 1.0f / bb, second);
		ClampColor(second, highlight);
	}
}

/*
=============
EvaluateSecondaryLighting
=============
*/
/* Dead-code reconstruction (not original source): EvaluateSecondaryLighting. Evaluates base and
   highlighted lighting; its standalone copy is unused after inlining. Its original name is not
   known. */
#line 844
static void EvaluateSecondaryLighting(const float *base, const float *highlight, const float *highlightDir, const float *normal, float *out)
{
	float diffuse = DiffuseLightFromNormal(normal);
	float direct = ClampedLightingDot(normal, highlightDir);
	out[0] = base[0] * diffuse + highlight[0] * direct;
	out[1] = base[1] * diffuse + highlight[1] * direct;
	out[2] = base[2] * diffuse + highlight[2] * direct;
}

/*
=============
GetGradientOfLightingErrorFunctionWithRespectToDir
=============
*/
static void GetGradientOfLightingErrorFunctionWithRespectToDir(const float (*const colors)[3], const float *const base, const float *const highlight, const float *const direction, float *const gradient)
{
	float sum[2];
	Vec2Clear(sum);
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
	{
		float difference[3];
		float approximation[3];
		EvaluateSecondaryLighting(base, highlight, direction, lightingGlob.basisDirs[i], approximation);
		Vec3Sub(colors[i], approximation, difference);
		float error = Vec3Dot(highlight, difference);
		float along = -Vec3Dot(lightingGlob.basisDirs[i], direction);
		float tangent[2];
		Vec2Mad(lightingGlob.basisDirs[i], along, direction, tangent);
		Vec2Mad(sum, error, tangent, sum);
	}
	Vec2Scale(sum, 2.0f * direction[2], gradient);
}

/*
=============
GetInitialLightingHighlightDir
=============
*/
void GetInitialLightingHighlightDir(const float (*colors)[3], float *direction)
{
	float brightness[256];
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
		brightness[i] = colors[i][0] + colors[i][1] + colors[i][2];
	float total = 0.0f, weight = 0.0f;
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
	{
		float w = 0.5f * lightingGlob.basisDirs[i][2] + 0.5f;
		total += brightness[i] * w;
		weight += w;
	}
	total /= weight;
	Vec3Set(direction, 0.0f, 0.0f, 0.0f);
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
	{
		float w = DiffuseLightFromNormal(lightingGlob.basisDirs[i]);
		brightness[i] -= total * w;
		Vec3Mad(direction, brightness[i], lightingGlob.basisDirs[i], direction);
	}
	Vec3Normalize(direction);
}

/*
=============
DecodeSecondaryLighting
=============
*/
static void DecodeSecondaryLighting(int lightmap, int s, int t, float *const base, float *const highlight, float *const normal)
{
	const byte *p = lightBytes + 4 * ((lightmap * (3 * LMAP_HEIGHT_MIN) + t) * LMAP_WIDTH_MIN + s);
	base[2] = p[0] * (1.0f / 255.0f);
	base[1] = p[1] * (1.0f / 255.0f);
	base[0] = p[2] * (1.0f / 255.0f);
	byte encodedX = p[3];
	p += 4 * LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN;
	highlight[2] = p[0] * (1.0f / 255.0f);
	highlight[1] = p[1] * (1.0f / 255.0f);
	highlight[0] = p[2] * (1.0f / 255.0f);
	byte encodedY = p[3];
	DecodeNormalFromBytes(encodedX, encodedY, normal);
}

/*
=============
ImproveLightingApproximation
=============
*/
inline int MinInt(int a, int b) { return a <= b ? a : b; }
inline int MaxInt(int a, int b) { return a >= b ? a : b; }

void ImproveLightingApproximation(const float (*colors)[3], float *base, float *highlight, float *direction)
{
	float error = GetLightingApproximationError(colors, base, highlight, direction);
	if (error == 0.0f)
		return;
	int encodedX = EncodeNormalComponent(direction, 0);
	int encodedY = EncodeNormalComponent(direction, 1);
	int step = 4;
	for (;;)
	{
		float gradient[2];
		GetGradientOfLightingErrorFunctionWithRespectToDir(colors, base, highlight, direction, gradient);
		float largest = I_fmax((float)fabs(gradient[0]), (float)fabs(gradient[1]));
		int x, y;
		float nextDirection[3], nextBase[3], nextHighlight[3], nextError;
		for (;;)
		{
			float scale = step / largest;
			x = MaxInt(0, MinInt(255, encodedX + FastRound(gradient[0] * scale)));
			y = MaxInt(0, MinInt(255, encodedY + FastRound(gradient[1] * scale)));
			DecodeNormalFromBytes(x, y, nextDirection);
			GetColorsForHighlightDir(colors, nextDirection, nextBase, nextHighlight);
			nextError = GetLightingApproximationError(colors, nextBase, nextHighlight, nextDirection);
			if (nextError < error)
				break;
			step /= 2;
			if (!step)
				return;
		}
		Vec3Copy(nextBase, base);
		Vec3Copy(nextHighlight, highlight);
		Vec3Copy(nextDirection, direction);
		encodedX = x;
		encodedY = y;
		error = nextError;
	}
}

/*
=============
GetLightingApproximation
=============
*/
/* Dead-code reconstruction (not original source): GetLightingApproximation. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
#line 985
static void GetLightingApproximation(const float (*colors)[3], float *base, float *highlight, float *direction)
{
	GetInitialLightingHighlightDir(colors, direction);
	GetColorsForHighlightDir(colors, direction, base, highlight);
	ImproveLightingApproximation(colors, base, highlight, direction);
}

/*
=============
StoreLightBytes
=============
*/
static void StoreLightBytes(int lightmap, int s, int t, const float (*const colors)[3], const float (*const primaryVisibility)[2])
{
	float base[3], highlight[3], direction[3];
	byte *pixel = &lightBytes[4 * ((lightmap * (3 * LMAP_HEIGHT_MIN) + t) * LMAP_WIDTH_MIN + s)];
	GetLightingApproximation(colors, base, highlight, direction);
	pixel[0] = EncodeFloatInByte(base[2]);
	pixel[1] = EncodeFloatInByte(base[1]);
	pixel[2] = EncodeFloatInByte(base[0]);
	pixel[3] = EncodeNormalComponent(direction, 0);
	pixel += 4 * LMAP_WIDTH_MIN * LMAP_HEIGHT_MIN;
	pixel[0] = EncodeFloatInByte(highlight[2]);
	pixel[1] = EncodeFloatInByte(highlight[1]);
	pixel[2] = EncodeFloatInByte(highlight[0]);
	pixel[3] = EncodeNormalComponent(direction, 1);
	byte *primary = &lightBytes[2 * (((lightmap * 3 + 2) * LMAP_HEIGHT_MIN + t) * LMAP_WIDTH_MAX + s)];
	for (int y = 0; y < 2; y++)
	{
		for (int x = 0; x < 2; x++)
			*primary++ = EncodeFloatInByte(primaryVisibility[y][x]);
		primary += LMAP_WIDTH_MAX - 2;
	}
}

/*
=============
ReadLightmapSample_Secondary
=============
*/
void ReadLightmapSample_Secondary(int lightmap, int s, int t, const float *const normal, float *const out)
{
	float base[3], highlight[3], direction[3];
	DecodeSecondaryLighting(lightmap, s, t, base, highlight, direction);
	EvaluateSecondaryLighting(base, highlight, direction, normal, out);
}

/*
=============
ReadLightmapSample_Primary
=============
*/
float ReadLightmapSample_Primary(int lightmap, int s, int t)
{
	const byte *pixels = &lightBytes[2 * (((lightmap * 3 + 2) * LMAP_HEIGHT_MIN + t) * LMAP_WIDTH_MAX + s)];
	int intensity = 0;
	for (int y = 0; y < 2; ++y)
	{
		for (int x = 0; x < 2; ++x)
			intensity += pixels[x];
		pixels += LMAP_WIDTH_MAX;
	}
	return intensity * (1.0f / 1020.0f);
}

/*
=============
AdjustLightingContrast
=============
*/
void AdjustLightingContrast( int sampleCount, int baseIndex, float colors[][3] )
{
    float intensity[256];
    float minimum, maximum, pivot, contrast, scale, value, factor;
    int sampleIndex;
#line 1137
    assertWithInt( sampleCount > 0 && sampleCount <= ARRAY_COUNT( intensity ), sampleCount );
    assertWithInt( (baseIndex >= 0 && baseIndex < sampleCount) || baseIndex == LIGHTING_NO_BASE_INDEX, baseIndex );
    iassert( colors );
    minimum = FLT_MAX;
    maximum = -FLT_MAX;
    for ( sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++ )
    {
        intensity[sampleIndex] = Vec3Dot( colors[sampleIndex], lightmapLuminanceWeights );
        if ( minimum > intensity[sampleIndex] )
            minimum = intensity[sampleIndex];
        if ( maximum < intensity[sampleIndex] )
            maximum = intensity[sampleIndex];
    }
    if ( baseIndex == LIGHTING_NO_BASE_INDEX )
        pivot = (minimum + maximum) * 0.5f;
    else
        pivot = intensity[baseIndex];
    contrast = maximum - minimum;
#line 1157
    sanityCheckMsg( contrast >= 0.0f, va( "%g: %g <= %g", contrast, minimum, maximum ) );
    if ( contrast == 0.0f || contrast >= 0.5f )
        return;
    scale = pow( 2.0f * contrast, -options.contrastGain );
    for ( sampleIndex = 0; sampleIndex < sampleCount; sampleIndex++ )
    {
        float *color = colors[sampleIndex];
        value = (intensity[sampleIndex] - pivot) * scale + pivot;
        if ( value <= 0.0f )
            Vec3Clear( color );
        else
            Vec3Scale( colors[sampleIndex], value / intensity[sampleIndex], colors[sampleIndex] );
    }
}

/* Dead-code reconstruction (not original source): EncodeGammaCorrectedFloatInByte. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
unsigned char EncodeGammaCorrectedFloatInByte( float f )
{
    if ( f <= 0.0f )
        return 0;
    if ( f >= 1.0f )
        return 255;
    return EncodeFloatInByte( GammaCorrect( f ) );
}


/*
=============
CalculateLightingForBasisDirs
=============
*/
void CalculateLightingForBasisDirs(const LightingSampleVars *vars, float (*colors)[3])
{
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
	{
		Vec3Add(vars->coincidentLight, options.ambientColor, colors[i]);
	}
	AddLightingForBasisDirs(vars, colors);
	for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
		GammaCorrectColor(colors[i]);
	AdjustLightingContrast(lightingGlob.basisDirCount, 0, colors);
}

/*
=============
GetBleedFixingLightingForBasisDirs
=============
*/
static void GetBleedFixingLightingForBasisDirs(int lightmap, int s, int t, float (*colors)[3])
{
	float neighborColors[256][3];
	memset(colors, 0, lightingGlob.basisDirCount * sizeof(vec3_t));
	float weight = 0.0f;
	int x0 = MaxInt(s - 1, 0);
	int x1 = MinInt(s + 1, 511);
	int y0 = MaxInt(t - 1, 0);
	int y1 = MinInt(t + 1, 511);
	for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++)
		{
			if (x == s && y == t)
				continue;
			LightingSample *sample = &lightingGlob.lmapDefs[lightmap].samples[y][x];
			if (!sample->vars || !sample->vars->validSubsamples)
				continue;
			float w = Lmap_GetBleedWeight_Secondary(lightmap, s, t, x, y);
			if (w == 0.0f)
				continue;
			weight += w;
			CalculateLightingForBasisDirs(sample->vars, neighborColors);
			for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
			{
				Vec3Mad(colors[i], w, neighborColors[i], colors[i]);
			}
		}
	if (weight != 0.0f && weight != 1.0f)
	{
		float scale = 1.0f / weight;
		for (unsigned int i = 0; i < lightingGlob.basisDirCount; i++)
		{
			Vec3Scale(colors[i], scale, colors[i]);
		}
	}
}

/*
=============
GetPrimaryVisibilitySample
=============
*/
bool GetPrimaryVisibilitySample(const LightingSample *sample, int lightmap, int lmapS, int lmapT, int subS, int subT, float *visibility)
{
#line 1272
	bcassert(lmapS, LMAP_WIDTH_MIN);
	bcassert(lmapT, LMAP_HEIGHT_MIN);
	if (sample->vars && (sample->vars->validSubsamples & (1 << (subS + 2 * subT))))
	{
		*visibility = sample->vars->primaryVisibility[subT][subS];
		return true;
	}
	*visibility = 0.0f;
	float weight = 0.0f;
	lmapS = 2 * lmapS + subS;
	lmapT = 2 * lmapT + subT;
	int x0 = MaxInt(lmapS - 1, 0);
	int y0 = MaxInt(lmapT - 1, 0);
	int x1 = MinInt(lmapS + 1, 1023);
	int y1 = MinInt(lmapT + 1, 1023);
	for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++)
		{
			if (x == lmapS && y == lmapT)
				continue;
			int subX = x % 2, subY = y % 2;
			const LightingSample *neighbor = &lightingGlob.lmapDefs[lightmap].samples[y / 2][x / 2];
			if (!neighbor->vars || !(neighbor->vars->validSubsamples & (1 << (subX + 2 * subY))))
				continue;
			float w = Lmap_GetBleedWeight_Primary(lightmap, lmapS, lmapT, x, y);
			if (w == 0.0f)
				continue;
			weight += w;
			// Only the denominator is weighted.
			*visibility += neighbor->vars->primaryVisibility[subY][subX];
		}
	if (weight == 0.0f)
		return false;
	*visibility /= weight;
	return true;
}

/*
=============
GetPrimaryVisibilityFinalValues
=============
*/
static void GetPrimaryVisibilityFinalValues(const LightingSample *sample, int lightmap, int s, int t, float (*const values)[2])
{
	bool valid[2][2];
	float sum = 0.0f;
	int validCount = 0;
	for (int y = 0; y < 2; ++y)
		for (int x = 0; x < 2; ++x)
		{
			valid[y][x] = GetPrimaryVisibilitySample(sample, lightmap, s, t, x, y, &values[y][x]);
			sum += values[y][x];
			validCount += valid[y][x];
		}
	if (validCount && validCount != 4)
	{
		float average = sum / validCount;
		for (int y = 0; y < 2; ++y)
			for (int x = 0; x < 2; ++x)
				if (!valid[y][x])
					values[y][x] = average;
	}
}

/*
=============
NormalizeLightmapSample
=============
*/
static void NormalizeLightmapSample(int lightmap, int s, int t, int thread)
{
	LightingSample *sample = &lightingGlob.lmapDefs[lightmap].samples[t][s];
	if (!sample->vars || !sample->vars->validSubsamples)
		return;
	if (sample->areaX2 <= 0.0f)
	{
		sample->vars->validSubsamples = 0;
		return;
	}
	float scale = 1.0f / sample->areaX2;
	Vec3Scale(sample->vars->incidentLight, scale, sample->vars->incidentLight);
	Vec3Scale(sample->vars->unscatteredIncidentLight[0], scale, sample->vars->unscatteredIncidentLight[0]);
	Vec3Scale(sample->vars->coincidentLight, scale, sample->vars->coincidentLight);
	for (int i = 0; i < options.radiosityTraceCount; ++i)
		sample->vars->skyInfluences[i] *= scale;
	unsigned int i;
	for (i = 0; i < sample->vars->directTransportCount; ++i)
		Vec3Scale(sample->vars->directTransport[i].energy, scale, sample->vars->directTransport[i].energy);
	for (i = 0; i < sample->vars->bouncedTransportCount; ++i)
		sample->vars->bouncedTransport[i].weight *= scale;
	for (int y = 0; y < 2; y++)
		for (int x = 0; x < 2; x++)
		{
			if (sample->vars->validSubsamples & (1 << (x + 2 * y)))
			{
				if (sample->subarea[y][x] <= 0.0f)
					sample->vars->validSubsamples &= ~(1 << (x + 2 * y));
				else
					sample->vars->primaryVisibility[y][x] /= sample->subarea[y][x];
			}
		}
}
#line 1378

/*
=============
NormalizeLightTransfers
=============
*/
void NormalizeLightTransfers(int threads)
{
	ForEachLightingSample(NormalizeLightmapSample, threads);
}

/*
=============
InitBleeding
=============
*/
void InitBleeding()
{
	Lmap_InitBilinearBleeding(lightingGlob.lmapCount);
}

/*
=============
FindBleeding
=============
*/
void FindBleeding(int threads)
{
	Lmap_FindBilinearBleeding(threads);
}

/*
=============
ApplySkyLightingWork
=============
*/
void ApplySkyLightingWork(int index, int)
{
	ApplySkyLightingToSampleVars(&lightingGlob.sampleVars[index]);
}

/*
=============
ApplySkyLighting
=============
*/
void ApplySkyLighting(int threads)
{
	ForEachQuantum(lightingGlob.usefulSampleCount, ApplySkyLightingWork, threads);
}

/*
=============
GetMapRelightChecksum
=============
*/
static int GetMapRelightChecksum()
{
	return Com_BlockChecksum32(diskGfxVertices[TRIS_TYPE_LAYERED], sizeof(DiskGfxVertex) * diskVertCount[TRIS_TYPE_LAYERED]);
}

/*
=============
SaveForRelight
=============
*/
void SaveForRelight()
{
	FILE *file = fopen("radtrans.bin", "wb");
	if (!file)
		return;
	int version = 3;
	fwrite(&version, 4, 1, file);
	fwrite(&lightingGlob.totalSampleCount, 4, 1, file);
	fwrite(&lightingGlob.usefulSampleCount, 4, 1, file);
	fwrite(&options.radiosityTraceCount, 4, 1, file);
	fwrite(&options.superSample, 4, 1, file);
	fwrite(&options.traceFilter, 4, 1, file);
	fwrite(&options.jitter, 4, 1, file);
	fwrite(&options.modelShadows, 1, 1, file);
	int triangles = GetTriangleCount();
	fwrite(&triangles, 4, 1, file);
	int checksum = GetMapRelightChecksum();
	fwrite(&checksum, 4, 1, file);
	fwrite(&lightingGlob.suppressedRangeCount, 4, 1, file);
	fwrite(lightingGlob.suppressedRanges, sizeof(SuppressedSampleRange), lightingGlob.suppressedRangeCount, file);
	fwrite(lightingGlob.skyInfluenceArray, sizeof(float), lightingGlob.usefulSampleCount * options.radiosityTraceCount, file);
	for (int i = 0; i < lightingGlob.usefulSampleCount; i++)
	{
		const LightingSampleVars *vars = &lightingGlob.sampleVars[i];
		fwrite(&vars->bouncedTransportCount, 4, 1, file);
		fwrite(vars->bouncedTransport, sizeof(LightTransfer), vars->bouncedTransportCount, file);
	}
	fclose(file);
}

/*
=============
DoesFileBoolHaveExpectedValue
=============
*/
static bool DoesFileBoolHaveExpectedValue(FILE *file, bool expected)
{
	bool value;
	fread(&value, 1, 1, file);
	return value == expected;
}

/*
=============
DoesFileIntHaveExpectedValue
=============
*/
static bool DoesFileIntHaveExpectedValue(FILE *file, int expected)
{
	int value;
	fread(&value, 4, 1, file);
	return value == expected;
}

/*
=============
DoesFileFloatHaveExpectedValue
=============
*/
static bool DoesFileFloatHaveExpectedValue(FILE *file, float expected)
{
	float value;
	fread(&value, 4, 1, file);
	return value == expected;
}

/*
=============
CanUseRelightFile
=============
*/
bool CanUseRelightFile(FILE *file)
{
	if (!DoesFileIntHaveExpectedValue(file, 3))
		return false;
	if (!DoesFileIntHaveExpectedValue(file, lightingGlob.totalSampleCount))
		return false;
	if (!DoesFileIntHaveExpectedValue(file, lightingGlob.usefulSampleCount))
		return false;
	if (!DoesFileIntHaveExpectedValue(file, options.radiosityTraceCount))
		return false;
	if (!DoesFileIntHaveExpectedValue(file, options.superSample))
		return false;
	if (!DoesFileIntHaveExpectedValue(file, options.traceFilter))
		return false;
	if (!DoesFileFloatHaveExpectedValue(file, options.jitter))
		return false;
	if (!DoesFileBoolHaveExpectedValue(file, options.modelShadows))
		return false;
	if (!DoesFileIntHaveExpectedValue(file, GetTriangleCount()))
		return false;
	if (DoesFileIntHaveExpectedValue(file, GetMapRelightChecksum()))
		return true;
	return false;
}

/*
=============
CompareSuppressedSamples
=============
*/
static int CompareSuppressedSamples(const void *left, const void *right)
{
	const SuppressedSampleRange *a = (const SuppressedSampleRange *)left;
	const SuppressedSampleRange *b = (const SuppressedSampleRange *)right;
	unsigned __int64 first, second;
	memcpy(&first, &a->key, sizeof(first));
	memcpy(&second, &b->key, sizeof(second));
	return first < second ? -1 : 1;
}

/*
=============
LoadForRelight
=============
*/
bool LoadForRelight()
{
	FILE *file = fopen("radtrans.bin", "rb");
	if (!file)
		return false;
	if (!CanUseRelightFile(file))
	{
		fclose(file);
		return false;
	}
	PrintMsg("----------------------------------------\nLoading saved light transport for sky and radiosity...\n");
	fread(&lightingGlob.suppressedRangeCount, 4, 1, file);
	if (!lightingGlob.suppressedRangeCount)
		lightingGlob.suppressedRanges = 0;
	else
	{
		lightingGlob.suppressedRanges = (SuppressedSampleRange *)malloc(sizeof(SuppressedSampleRange) * lightingGlob.suppressedRangeCount);
		if (!lightingGlob.suppressedRanges)
			ErrorMsg("Out of memory loading relight file");
		fread(lightingGlob.suppressedRanges, sizeof(SuppressedSampleRange), lightingGlob.suppressedRangeCount, file);
		qsort(lightingGlob.suppressedRanges, lightingGlob.suppressedRangeCount, sizeof(SuppressedSampleRange), CompareSuppressedSamples);
	}
	fread(lightingGlob.skyInfluenceArray, sizeof(float), lightingGlob.usefulSampleCount * options.radiosityTraceCount, file);
	for (int i = 0; i < lightingGlob.usefulSampleCount; i++)
	{
		LightingSampleVars *vars = &lightingGlob.sampleVars[i];
		fread(&vars->bouncedTransportCount, 4, 1, file);
		if (!vars->bouncedTransportCount)
			vars->bouncedTransport = 0;
		else
		{
			vars->bouncedTransport = new (std::nothrow) LightTransfer[vars->bouncedTransportCount];
			if (!vars->bouncedTransport)
				ErrorMsg("Out of memory loading relight file");
			fread(vars->bouncedTransport, sizeof(LightTransfer), vars->bouncedTransportCount, file);
		}
	}
	fclose(file);
	return true;
}

/*
=============
SuppressedSampleIndex
=============
*/
/* Dead-code reconstruction (not original source): SuppressedSampleIndex. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 1606
static unsigned __int64 SuppressedSampleIndex(int triangleIndex, int sampleIndex)
{
	return ((unsigned __int64)triangleIndex << 32) | (unsigned __int64)sampleIndex;
}

/*
=============
WasSuppressedLightingSubSample
=============
*/
bool WasSuppressedLightingSubSample(int triangleIndex, int sampleIndex)
{
	unsigned __int64 index = SuppressedSampleIndex(triangleIndex, sampleIndex);
	int first = 0, last = lightingGlob.suppressedRangeCount;
	while (first < last)
	{
		int middle = (first + last) / 2;
		if (index < lightingGlob.suppressedRanges[middle].key)
			last = middle;
		else if (index >= lightingGlob.suppressedRanges[middle].key + lightingGlob.suppressedRanges[middle].count)
			first = middle + 1;
		else
			return true;
	}
	return false;
}

/*
=============
RememberSuppressedLightingSubSample
=============
*/
void RememberSuppressedLightingSubSample(int thread, int triangleIndex, int sampleIndex)
{
	AcquireThreadLock(&lightingGlob.suppressedRangeCount);
	unsigned __int64 key = SuppressedSampleIndex(triangleIndex, sampleIndex);
	int last = lightingGlob.threadLastSuppressed[thread];
	if (last >= 0)
	{
		SuppressedSampleRange *prevSuppressed = &lightingGlob.suppressedRanges[last];
#line 1681
		iassert(prevSuppressed->key + prevSuppressed->count <= key);
		if (prevSuppressed->key + prevSuppressed->count == key)
		{
			++prevSuppressed->count;
			ReleaseThreadLock(&lightingGlob.suppressedRangeCount);
			return;
		}
	}
	if (!(lightingGlob.suppressedRangeCount & 1023))
	{
		lightingGlob.suppressedRanges = (SuppressedSampleRange *)realloc(lightingGlob.suppressedRanges, (lightingGlob.suppressedRangeCount + 1024) * (int)sizeof(SuppressedSampleRange));
		if (!lightingGlob.suppressedRanges)
			ErrorMsg("Out of memory for %i suppressed lighting samples", lightingGlob.suppressedRangeCount + 1024);
	}
	lightingGlob.threadLastSuppressed[thread] = lightingGlob.suppressedRangeCount;
	lightingGlob.suppressedRanges[lightingGlob.suppressedRangeCount].key = key;
	lightingGlob.suppressedRanges[lightingGlob.suppressedRangeCount].count = 1;
	lightingGlob.suppressedRangeCount++;
	ReleaseThreadLock(&lightingGlob.suppressedRangeCount);
}

/*
=============
BuildFinalLightmapSample
=============
*/
static void BuildFinalLightmapSample( int lightmap, int s, int t, int thread )
{
    float colors[LIGHTING_BASIS_COUNT_MAX][3];
    float visibility[2][2];
    LightingSample *sample = &lightingGlob.lmapDefs[lightmap].samples[t][s];
    if ( sample->vars && sample->vars->validSubsamples )
        CalculateLightingForBasisDirs( sample->vars, colors );
    else
        GetBleedFixingLightingForBasisDirs( lightmap, s, t, colors );
    GetPrimaryVisibilityFinalValues( sample, lightmap, s, t, visibility );
    StoreLightBytes( lightmap, s, t, colors, visibility );
}


/*
=============
BuildFinalLightmaps
=============
*/
void BuildFinalLightmaps(int threads)
{
	ForEachLightingSample(BuildFinalLightmapSample, threads);
}
