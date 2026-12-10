/*
===========================================================================
cod2rad - point and spot light evaluation.
===========================================================================
*/
#include "cmdline.h"
#include "../src/universal/com_math.h"
#include "pointlights.h"
#include "geometry.h"
#include "lighting.h"
#include "trace.h"
#include "modelcollision.h"
#include "../src/universal/assertive.h"
#include "../src/gfx_d3d/r_image_load_obj.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

extern "C" int primaryLightCount;

_plGlob pointLightGlob;


static void GetDegammadImage(const GfxRawImage *image, RadLightImage *out)
{
	int i;
	out->width = image->width;
	out->height = image->height;
	int count = image->width * image->height;
	out->pixels = new vec3_t[count];
	if (!out->pixels)
		ErrorMsg("out of memory");
	for (i = 0; i < count; i++)
	{
		out->pixels[i][0] = Degamma(image->pixels[i].r * (1.0f / 255.0f));
		out->pixels[i][1] = Degamma(image->pixels[i].g * (1.0f / 255.0f));
		out->pixels[i][2] = Degamma(image->pixels[i].b * (1.0f / 255.0f));
	}
}

static RadLightDef *RegisterLightDef(const char *name)
{
	for (int i = 0; i < pointLightGlob.defCount; i++)
	{
		RadLightDef *existing = &pointLightGlob.defs[i];
		if (!stricmp(existing->name, name))
			return existing;
	}
	if (pointLightGlob.defCount == 64)
		ErrorMsg("More than %i lightDefs used by all lights combined; can't load '%s'\n", pointLightGlob.defCount, name);
	RadLightDef *def = &pointLightGlob.defs[pointLightGlob.defCount];
	GfxRawImage image;
	if (!R_GetLightDefImages(name, &image))
		ErrorMsg("Couldn't get light def images for '%s'\n", name);
	if (image.height != 1)
		ErrorMsg("Falloff image %s in light def %s has dimensions %ix%i; height should be 1\n", image.name, name, image.width, image.height);
	def->name = strdup(name);
	GetDegammadImage(&image, &def->image);
	pointLightGlob.defCount++;
	return def;
}

static RadPointLight *SetUpPointLight(int primaryIndex, const float origin[3], float radius, const float color[3], const char *defName)
{
	if (pointLightGlob.lightCount == 2048)
		ErrorMsg("More than %i lights in map", pointLightGlob.lightCount);
	RadPointLight *light = &pointLightGlob.lights[pointLightGlob.lightCount];
	light->def = RegisterLightDef(defName);
	if (!light->def)
		return 0;
	light->primaryLightIndex = primaryIndex == 0 ? -1 : primaryIndex;
	Vec3Copy(origin, light->origin);
	light->radius = radius;
	light->distanceScale = light->def->image.width / radius;
	Vec3Copy(color, light->color);
	DegammaColor(light->color);
	light->isSpot = false;
	pointLightGlob.lightCount++;
	return light;
}

void AddPointLight(int primaryIndex, const float origin[3], float radius, const float color[3], const char *defName)
{
	SetUpPointLight(primaryIndex, origin, radius, color, defName);
}

void AddSpotLight(int primaryIndex, const float origin[3], float radius, const float color[3], const char *defName, const float direction[3], float cosOuter, float cosInner, int exponent)
{
	RadPointLight *light = SetUpPointLight(primaryIndex, origin, radius, color, defName);
	if (light)
	{
		light->isSpot = true;
		Vec3Copy(direction, light->direction);
		light->cosOuter = cosOuter;
		light->exponent = exponent;
		light->coneScale = 1.0f / (cosInner - cosOuter);
		light->coneBias = light->coneScale * -cosOuter;
	}
}

int GetPointLightCount()
{
	return pointLightGlob.lightCount;
}

static float PointLightSpotAndAngleAttenuation(int lightIndex, const float point[3], const float normal[3])
{
	float delta[3], direction[3], start[3];
	TraceWork trace;
#line 179 "C:\\trees\\cod3\\cod3src\\cod2rad\\pointlights.cpp"
	assertWithInt( lightIndex >= 0 && lightIndex < pointLightGlob.lightCount, lightIndex );
	RadPointLight *light = &pointLightGlob.lights[lightIndex];
#line 182 "C:\\trees\\cod3\\cod3src\\cod2rad\\pointlights.cpp"
	iassert(light->def);
	Vec3Sub(light->origin, point, delta);
	float distanceSquared = Vec3LengthSq(delta);
	float radiusSquared = light->radius * light->radius;
	if (distanceSquared > radiusSquared)
		return 0.0f;
	float distance = ::sqrt(distanceSquared);
	int index = (int)floorf(distance * light->distanceScale - 0.5f);
	if (index == light->def->image.width - 1)
		return 0.0f;
	if (distance < 0.001f)
		return 1.0f;
	Vec3Scale(delta, 1.0f / distance, direction);
	float attenuation = Vec3Dot(normal, direction);
	if (attenuation <= 0.0f)
		return 0.0f;
	if (light->isSpot)
	{
		float angle = Vec3Dot(direction, light->direction);
		if (angle <= light->cosOuter)
			return 0.0f;
		float ramp = angle * light->coneScale + light->coneBias;
		if (ramp < 1.0f)
			for (int i = 0; i < light->exponent; i++)
				attenuation *= ramp;
	}
	Vec3Mad(point, 0.125f, direction, start);
	TraceSetup(start, light->origin, 0, 0, &trace);
	TraceWorld(&trace);
	if (GetTraceVisibility(&trace.out) == 0.0f)
		return 0.0f;
	TraceStaticModels(&trace);
	return GetTraceVisibility(&trace.out) * attenuation;
}

LightInfluenceType PointLightEvaluatePoint(int primaryIndex, int lightIndex, const float point[3], const float tangent[3], const float binormal[3], const float normal[3], float direction[3], float color[3], float *cosAngle)
{
	float delta[3], start[3];
	TraceWork trace;
#line 249 "C:\\trees\\cod3\\cod3src\\cod2rad\\pointlights.cpp"
	assertWithInt( lightIndex >= 0 && lightIndex < pointLightGlob.lightCount, lightIndex );
	RadPointLight *light = &pointLightGlob.lights[lightIndex];
#line 252 "C:\\trees\\cod3\\cod3src\\cod2rad\\pointlights.cpp"
	iassert(light->def);
	Vec3Sub(light->origin, point, delta);
	float distanceSquared = Vec3LengthSq(delta);
	if (distanceSquared > SQR(light->radius))
		return LIGHT_INFLUENCE_NONE;
	float distance = ::sqrt(distanceSquared);
	float sample = distance * light->distanceScale - 0.5f;
	int index = (int)floorf(sample);
	if (index == light->def->image.width - 1)
		return LIGHT_INFLUENCE_NONE;
	float attenuation, visibility;
	LightInfluenceType type;
	if (distance < 0.001f)
	{
		Vec3Set(direction, 0.0f, 0.0f, 0.0f);
		if (cosAngle)
			*cosAngle = 1.0f;
		attenuation = 1.0f;
		visibility = 1.0f;
		type = light->primaryLightIndex == primaryIndex ? LIGHT_INFLUENCE_PRIMARY : LIGHT_INFLUENCE_COINCIDENT;
	}
	else
	{
		Vec3Scale(delta, 1.0f / distance, direction);
		if (normal)
		{
			float angle = Vec3Dot(normal, direction);
			if (angle < 0.0f)
				return LIGHT_INFLUENCE_NONE;
			if (cosAngle)
				*cosAngle = angle;
		}
		attenuation = 1.0f;
		if (light->isSpot)
		{
			float angle = Vec3Dot(direction, light->direction);
			if (angle <= light->cosOuter)
			{
				if (light->primaryLightIndex != primaryIndex)
					return LIGHT_INFLUENCE_NONE;
				attenuation = 0.0f;
			}
			else
			{
				float ramp = angle * light->coneScale + light->coneBias;
				if (ramp < 1.0f)
					for (int i = 0; i < light->exponent; i++)
						attenuation *= ramp;
			}
		}
		Vec3Mad(point, 0.125f, direction, start);
		TraceSetup(start, light->origin, tangent, binormal, &trace);
		TraceWorld(&trace);
		visibility = GetTraceVisibility(&trace.out);
		if (visibility == 0.0f)
			return LIGHT_INFLUENCE_NONE;
		if (normal)
		{
			TraceStaticModels(&trace);
			visibility = GetTraceVisibility(&trace.out);
			if (visibility == 0.0f)
				return LIGHT_INFLUENCE_NONE;
		}
		type = light->primaryLightIndex == primaryIndex ? LIGHT_INFLUENCE_PRIMARY : LIGHT_INFLUENCE_DIRECT;
	}
	float falloff[3];
	if (index < 0)
		Vec3Copy(light->def->image.pixels[0], falloff);
	else
	{
		Vec3Lerp(light->def->image.pixels[index], light->def->image.pixels[index + 1], sample - index, falloff);
		if (falloff[0] == 0.0f && falloff[1] == 0.0f && falloff[2] == 0.0f)
			return LIGHT_INFLUENCE_NONE;
	}
	color[0] = light->color[0] * falloff[0];
	color[1] = light->color[1] * falloff[1];
	color[2] = light->color[2] * falloff[2];
	Vec3Scale(color, visibility * attenuation, color);
	return type;
}

float GetPrimaryLightAttenuation(int primaryIndex, const float point[3], const float normal[3])
{
	int first = pointLightGlob.lightCount - primaryLightCount + primaryIndex;
	if (first <= 0)
		first = 0;
	int i = first;
	do
	{
		if (pointLightGlob.lights[i].primaryLightIndex == primaryIndex)
			return PointLightSpotAndAngleAttenuation(i, point, normal);
		if (pointLightGlob.lights[i].primaryLightIndex > primaryIndex)
			break;
		i++;
	} while (i < pointLightGlob.lightCount);
	return 0.0f;
}
