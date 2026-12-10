/*
===========================================================================
cod2rad - point and spot light evaluation.
===========================================================================
*/
#ifndef POINTLIGHTS_H
#define POINTLIGHTS_H

enum LightInfluenceType
{
	LIGHT_INFLUENCE_NONE,
	LIGHT_INFLUENCE_PRIMARY,
	LIGHT_INFLUENCE_DIRECT,
	LIGHT_INFLUENCE_COINCIDENT
};

struct RadLightImage
{
	int width;
	int height;
	float (*pixels)[3];
};

struct RadLightDef
{
	const char *name;
	RadLightImage image;
};

struct RadPointLight
{
	int primaryLightIndex;
	float origin[3];
	float radius;
	float distanceScale;
	float color[3];
	RadLightDef *def;
	bool isSpot;
	float direction[3];
	float cosOuter;
	float coneScale;
	float coneBias;
	int exponent;
};

#define MAX_RAD_LIGHT_DEFS 64
#define MAX_RAD_POINT_LIGHTS 2048

struct _plGlob
{
	int defCount;
	RadLightDef defs[MAX_RAD_LIGHT_DEFS];
	int lightCount;
	RadPointLight lights[MAX_RAD_POINT_LIGHTS];
};

extern _plGlob pointLightGlob;

void AddPointLight( int primaryIndex, const float origin[3], float radius, const float color[3], const char *defName );
void AddSpotLight( int primaryIndex, const float origin[3], float radius, const float color[3], const char *defName,
	const float direction[3], float cosOuter, float cosInner, int exponent );
int GetPointLightCount( void );
LightInfluenceType PointLightEvaluatePoint( int primaryIndex, int lightIndex, const float point[3],
	const float tangent[3], const float binormal[3], const float normal[3],
	float direction[3], float color[3], float *cosAngle );
float GetPrimaryLightAttenuation( int primaryIndex, const float point[3], const float normal[3] );

#endif
