/*
===========================================================================
cod2rad - lighting below static-model sample points.
===========================================================================
*/
#include "cmdline.h"
#include <new>
#include <math.h>
#include "../src/universal/com_math.h"
#include "../src/universal/assertive.h"
#include "../common/q_shared.h"
#include "../common/bspfile.h"
#include "lighting.h"
#include "geometry.h"
#include "pointlights.h"

enum
{
	MAX_GROUND_MODEL_POINTS = 8,
	MAX_TRACE_HITS = 31,
	SAMPLES_PER_TEXEL = 4,
	MAX_GROUND_SAMPLES = MAX_GROUND_MODEL_POINTS * MAX_TRACE_HITS * SAMPLES_PER_TEXEL
};
struct GroundLitModel
{
	entity_t *entity;
	vec3_t origin;
	float traceLength;
	vec3_t normal;
	vec3_t points[MAX_GROUND_MODEL_POINTS];
	unsigned int pointCount;
	GroundLitModel *next;
};
static GroundLitModel *groundLitModels;


static void CalculateGroundLightingForStaticModel(const GroundLitModel *model);
static int GetGroundLitPrimaryLightIndex(const WeightedSample samples[], int sampleCount);
static void PackGroundLighting(char *buffer, int bufferSize, int primaryLight, float visibility, const float color[3]);
void AddStaticModelToGroundLitList(entity_t *entity, const float points[][3], unsigned int pointCount, const float origin[3], float traceLength, const float normal[3]);

static bool CalculateLightingFromBelow(const GroundLitModel *model, int *primaryLight, float *visibility, float color[3]);
void CalculateGroundLightingForAllStaticModels();

static float GetGroundLitPrimaryLightAttenuation(int primary, const float point[3], const float normal[3]);

/*
=============
GetGroundLitPrimaryLightIndex
=============
*/
static int GetGroundLitPrimaryLightIndex(const WeightedSample samples[], int sampleCount)
{
	int primaryIndices[MAX_GROUND_SAMPLES];
	float weights[MAX_GROUND_SAMPLES];
	int strongest = 0;
	int primaryCount = 0;
	float maximumWeight = 0.0f;
	for (int i = 0; i < sampleCount; ++i)
	{
		int j;
		for (j = 0; j < primaryCount; ++j)
			if (primaryIndices[j] == samples[i].primaryLightIndex)
			{
				weights[j] += samples[i].weight;
				break;
			}
		if (j == primaryCount)
		{
			primaryIndices[j] = samples[i].primaryLightIndex;
			weights[j] = samples[i].weight;
			++primaryCount;
		}
		if (maximumWeight < weights[j])
		{
			maximumWeight = weights[j];
			strongest = primaryIndices[j];
		}
	}
	return strongest;
}

/* Dead-code reconstruction (not original source): GetGroundLitPrimaryLightAttenuation. The shipped
   binary contains an unreferenced copy of this function; its original name is not known. */
#line 211
static float GetGroundLitPrimaryLightAttenuation(int primary, const float point[3], const float normal[3])
{
	if (primary == options.sunPrimaryLightIndex)
		return ClampFloat(Vec3Dot(normal, options.sunDirection), 0.0f, 1.0f);
	if (!primary)
		return 0.0f;
	return GetPrimaryLightAttenuation(primary, point, normal);
}

/*
=============
CalculateLightingFromBelow
=============
*/
static bool CalculateLightingFromBelow(const GroundLitModel *model, int *primaryLight, float *visibility, float color[3])
{
	TraceWork trace;

	WeightedSample samples[MAX_GROUND_SAMPLES];
	vec3_t hitNormal, direction, hitPoint;
	Vec3Negate(model->normal, direction);
	float traceLength = model->traceLength + 4.0f;
	int sampleCount = 0;
	int count;
	for (unsigned int i = 0; i < model->pointCount; ++i)
	{
		TraceSetup(model->origin, model->points[i], 0, 0, &trace);
		TraceWorld(&trace);
		if (GetTraceVisibility(&trace.out) < 0.1f)
			continue;

		TraceHitResult traceResult = FindLightingSamplesAndNormalFromPointInDirWithLength(
		    model->points[i], direction, traceLength, false, &samples[sampleCount],
		    &count, hitPoint, hitNormal);
		if (traceResult >= TRACE_LIGHTING_SAMPLES)
			sampleCount += count;
	}

	if (sampleCount == 0)
		return false;

	int primary = GetGroundLitPrimaryLightIndex(samples, sampleCount);
	float totalWeight = 0.0f;
	*visibility = 0.0f;
	color[0] = 0.0f;
	color[1] = 0.0f;
	color[2] = 0.0f;
	for (int i = 0; i < sampleCount; ++i)
	{
		if (samples[i].primaryLightIndex != primary)
			continue;
		totalWeight += samples[i].weight;
		*visibility += ReadLightmapSample_Primary(samples[i].lightmapIndex, samples[i].s, samples[i].t) * samples[i].weight;
		vec3_t secondary;
		ReadLightmapSample_Secondary(samples[i].lightmapIndex, samples[i].s, samples[i].t, hitNormal, secondary);
		float weight = samples[i].weight;
		color[0] += secondary[0] * weight;
		color[1] += secondary[1] * weight;
		color[2] += secondary[2] * weight;
	}

#line 140 "C:\\trees\\cod3\\cod3src\\cod2rad\\groundlight.cpp"
	iassert(totalWeight > 0.0f);
	*visibility /= totalWeight;
	const float inverseWeight = 1.0f / totalWeight;
	Vec3Scale(color, inverseWeight, color);
	float attenuation = GetGroundLitPrimaryLightAttenuation(primary, hitPoint, hitNormal);
	*visibility = ClampFloat(GammaCorrect(*visibility) * attenuation, 0.0f, 1.0f);
	color[0] = ClampFloat(color[0], 0.0f, 1.0f);
	color[1] = ClampFloat(color[1], 0.0f, 1.0f);
	color[2] = ClampFloat(color[2], 0.0f, 1.0f);
	*primaryLight = primary;
	return true;
}

/*
=============
PackGroundLighting
=============
*/
static void PackGroundLighting(char *buffer, int bufferSize, int primaryLight, float visibility, const float color[3])
{
	int red = EncodeFloatInByte(color[0] * 0.5f);
	int green = EncodeFloatInByte(color[1] * 0.5f);
	int blue = EncodeFloatInByte(color[2] * 0.5f);
	int encodedVisibility = EncodeFloatInByte(visibility);
	Com_sprintf(buffer, bufferSize, "%02x%02x%02x%02x%02x", red, green, blue, encodedVisibility, primaryLight);
}

/*
=============
CalculateGroundLightingForStaticModel
=============
*/
static void CalculateGroundLightingForStaticModel(const GroundLitModel *model)
{
	int primaryLight;
	float visibility;
	vec3_t color;
	char buffer[16];
	if (CalculateLightingFromBelow(model, &primaryLight, &visibility, color))
	{
		PackGroundLighting(buffer, sizeof(buffer), primaryLight, visibility, color);
		SetKeyValue(model->entity, "gndLt", buffer);
	}
}

/*
=============
CalculateGroundLightingForAllStaticModels
=============
*/
void CalculateGroundLightingForAllStaticModels()
{
	for (GroundLitModel *model = groundLitModels; model; model = groundLitModels)
	{
		CalculateGroundLightingForStaticModel(model);
		groundLitModels = model->next;
		delete model;
	}
}

/*
=============
AddStaticModelToGroundLitList
=============
*/
void AddStaticModelToGroundLitList(entity_t *entity, const float points[][3], unsigned int pointCount, const float origin[3], float traceLength, const float normal[3])
{
	GroundLitModel *model = new (std::nothrow) GroundLitModel;
	if (!model)
		ErrorMsg("Out of memory on ground lit model");
	model->entity = entity;
	for (int axis = 0; axis < 3; ++axis)
		model->origin[axis] = origin[axis];
	for (int axis = 0; axis < 3; ++axis)
		model->normal[axis] = normal[axis];
	model->traceLength = traceLength;
	memcpy(model->points, points, pointCount * sizeof(vec3_t));
	model->pointCount = pointCount;
	model->next = groundLitModels;
	groundLitModels = model;
}
