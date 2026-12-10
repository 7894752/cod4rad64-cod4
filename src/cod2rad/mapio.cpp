/*
===========================================================================
cod2rad (Call of Duty 4 tools, 2007) - reading the compiled map and its entities.
===========================================================================
*/
#include "cmdline.h"
#include "../src/universal/com_math.h"
#include "../src/universal/assertive.h"
#include "../common/q_shared.h"
#include "../common/bspfile.h"
#include "maskedmaterial.h"
#include "geometry.h"
#include "lighting.h"
#include "pointlights.h"
#include "modelcollision.h"
#include "lightgrid.h"
#include <new>

struct XModel;

XModel *XModelPrecache( const char *name, void *(*Alloc)( int size ), void *(*AllocColl)( int size ) );
void R_GetXModelBounds( XModel *model, const float axis[3][3], float mins[3], float maxs[3] );
unsigned int R_GetXModelSamplePoints( const XModel *model, float points[][3], unsigned int maxPoints );
void AddTriangles( const DiskTriangleSoup *soup, int modelIndex, const orientation_t *orientation );
void AddStaticModelToGroundLitList( entity_t *entity, const float samples[][3], unsigned int sampleCount,
                                   const float origin[3], float traceLength, const float normal[3] );
void InitGeometry( void );
void Map_ReadPolyFile( const char *name );

/*
=============
ColorNormalizeMax
=============
*/
static float ColorNormalizeMax( float color[3] )
{
	float max;

	max = color[0];
	if ( max < color[1] )
		max = color[1];
	if ( max < color[2] )
		max = color[2];
	if ( max != 0.0f )
		Vec3Scale( color, 1.0f / max, color );
	return max;
}

/*
=============
Map_ValueForKey
=============
*/
static const char *Map_ValueForKey( const entity_t *ent, const char *key )
{
	const epair_t *pair;

#line 49 "C:\\trees\\cod3\\cod3src\\cod2rad\\mapio.cpp"
	assert( ent );
	assert( key );
	for ( pair = ent->epairs; pair; pair = pair->next )
	{
		if ( !stricmp( pair->key, key ) )
			return pair->value;
	}
	return NULL;
}

/*
=============
Map_VectorForKey
=============
*/
static bool Map_VectorForKey( const entity_t *ent, const char *key, float vector[3] )
{
	const char *value;

	value = Map_ValueForKey( ent, key );
	if ( !value )
		return false;
	if ( sscanf( value, "%g %g %g", &vector[0], &vector[1], &vector[2] ) == 3 )
		return true;
	if ( sscanf( value, "%g, %g, %g", &vector[0], &vector[1], &vector[2] ) == 3 )
		return true;
	if ( sscanf( value, "( %g %g %g )", &vector[0], &vector[1], &vector[2] ) == 3 )
		return true;
	if ( sscanf( value, "( %g, %g, %g )", &vector[0], &vector[1], &vector[2] ) == 3 )
		return true;
	WarningMsg( 2, "key '%s' has value '%s' which is not a vector\n", key, value );
	return false;
}

/*
=============
Map_FloatForKey
=============
*/
static const float Map_FloatForKey( const entity_t *ent, const char *key )
{
	const char *value;

	value = Map_ValueForKey( ent, key );
	if ( !value )
		return 0.0f;
	return atof( value );
}

/*
=============
Map_FindEntityWithKeyValue
=============
*/
static const entity_t *Map_FindEntityWithKeyValue( const char *key, const char *value )
{
	int entityIndex;
	const entity_t *ent;
	const char *test;

	for ( entityIndex = 0; entityIndex < num_entities; entityIndex++ )
	{
		ent = &entities[entityIndex];
		test = Map_ValueForKey( ent, key );
		if ( test && !stricmp( value, test ) )
			return ent;
	}
	return NULL;
}

/*
=============
Map_IntForKey
=============
*/
/* Dead-code reconstruction (not original source): Map_IntForKey. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 124
static int Map_IntForKey( const entity_t *ent, const char *key )
{
	const char *value;

	value = Map_ValueForKey( ent, key );
	if ( !value )
		return 0;
	return atoi( value );
}

/*
=============
Map_GetEntityOrientation
=============
*/
static void Map_GetEntityOrientation( const entity_t *ent, orientation_t *orientation )
{
	float angles[3];

	if ( !Map_VectorForKey( ent, "origin", orientation->origin ) )
		Vec3Clear( orientation->origin );
	if ( !Map_VectorForKey( ent, "angles", angles ) )
		Vec3Clear( angles );
	AnglesToAxis( angles, orientation->axis );
}

/*
=============
Map_AddSurfaces
=============
*/
static void Map_AddSurfaces(const entity_t *entity, unsigned int modelIndex)
{
	if (modelIndex >= (unsigned int)diskBrushModelCount)
	{
		WarningMsg(1, "ignoring bad model index %i\n", modelIndex);
		return;
	}
	orientation_t orientation;
	Map_GetEntityOrientation(entity, &orientation);
	const DiskModel *model = &diskBrushModels[modelIndex];
	for (int surface = 0; surface < model->triSoupCount[0]; ++surface)
		AddTriangles(&diskTriSoups[0][model->firstTriSoup[0] + surface], modelIndex, &orientation);
}

/*
=============
Map_SetOverrideableKeyValue
=============
*/
static void Map_SetOverrideableKeyValue( entity_t *ent, const char *key, bool commandLineSet, float minimum, float maximum,
									   float *value )
{
	const char *text;

	if ( commandLineSet )
	{
		PrintMsg( "\nusing command line %s %g\n\n", key, *value );
		return;
	}
	text = Map_ValueForKey( ent, key );
	if ( !text )
	{
		PrintMsg( "\nusing default %s %g\n\n", key, *value );
		return;
	}
	*value = atof( text );
	if ( *value < minimum )
	{
		PrintMsg( "map %s clamped from %g to %g\n\n", key, *value, minimum );
		*value = minimum;
	}
	else if ( *value > maximum )
	{
		PrintMsg( "map %s clamped from %g to %g\n\n", key, *value, maximum );
		*value = maximum;
	}
	else
	{
		PrintMsg( "\nusing map %s %g\n\n", key, *value );
	}
}

/*
=============
Map_WorldSpawn
=============
*/
static void Map_WorldSpawn(entity_t *entity)
{
	Map_SetOverrideableKeyValue(entity, "radiosityScale", options.radiosityScaleSet, 0, 10, &options.radiosityScale);
	Map_SetOverrideableKeyValue(entity, "contrastGain", options.contrastGainSet, 0, 1, &options.contrastGain);
	float sunlight = Map_FloatForKey(entity, "sunlight");
	float radiosity = Map_FloatForKey(entity, "sunradiosity");
	if (radiosity <= 0)
		radiosity = sunlight;
	float directColor[3], diffuseColor[3], mapAmbientColor[3];
	if (Map_VectorForKey(entity, "suncolor", directColor))
		ColorNormalizeMax(directColor);
	else
	{
		Vec3Set(directColor, 0, 0, 0);
	}
	float diffuseFraction = Map_FloatForKey(entity, "diffusefraction");
	if (Map_VectorForKey(entity, "sundiffusecolor", diffuseColor))
		ColorNormalizeMax(diffuseColor);
	else
	{
		Vec3Set(diffuseColor, 0, 0, 0);
	}
	float ambient = Map_FloatForKey(entity, "ambient");
	if (Map_VectorForKey(entity, "_color", mapAmbientColor))
		ColorNormalizeMax(mapAmbientColor);
	else
	{
		Vec3Set(mapAmbientColor, 0, 0, 0);
	}
	if (ambient > sunlight)
	{
		WarningMsg(0, "WARNING: ambient %g > sunlight %g, increasing sunlight to match ambient\n", ambient, sunlight);
		sunlight = ambient;
	}
	if (diffuseFraction < 0 || diffuseFraction > 1)
	{
		WarningMsg(0, "WARNING: clamping diffuseFraction %g to the range [0, 1]\n", diffuseFraction);
		diffuseFraction = I_fclamp(diffuseFraction, 0.0f, 1.0f);
	}
	float diffuse = (sunlight - ambient) * diffuseFraction;
	float direct = sunlight - ambient - diffuse;
	float indirect = radiosity - ambient - diffuse;
	if (direct < 0)
	{
		WarningMsg(0, "WARNING: increasing sunlight %g to %g to match ambient + diffuse\n", sunlight, ambient + diffuse);
		direct = 0;
	}
	if (indirect < 0)
	{
		WarningMsg(0, "WARNING: increasing sunradiosity %g to %g to match ambient + diffuse\n", radiosity, ambient + diffuse);
		indirect = 0;
	}
	for (int channel = 0; channel < 3; ++channel)
	{
		float ambientComponent = mapAmbientColor[channel] * ambient;
		float diffuseComponent = diffuseColor[channel] * diffuse;
		float directComponent = directColor[channel] * direct;
		float radiosityComponent = directColor[channel] * indirect;
		options.ambientColor[channel] = Degamma(ambientComponent);
		float directTotal = directComponent + diffuseComponent;
		if (directTotal == 0)
			options.sunColor[channel] = 0;
		else
			options.sunColor[channel] = (Degamma(directTotal + ambientComponent) - options.ambientColor[channel]) * directComponent / directTotal;
		float radiosityTotal = radiosityComponent + diffuseComponent;
		if (radiosityTotal == 0)
		{
			options.skyColor[channel] = 0;
			options.sunUnscatteredColor[channel] = 0;
		}
		else
		{
			options.skyColor[channel] = (Degamma(radiosityTotal + ambientComponent) - options.ambientColor[channel]) * diffuseComponent / radiosityTotal;
			options.sunUnscatteredColor[channel] = (Degamma(radiosityTotal + ambientComponent) - options.ambientColor[channel]) * radiosityComponent / radiosityTotal;
		}
	}
	float angles[3];
	if (Map_VectorForKey(entity, "sundirection", angles))
		AngleVectors(angles, options.sunDirection, 0, 0);
	options.sunPrimaryLightIndex = primaryLightCount && primaryLights[1].type == 1;
	Vec3Set(entity->origin, 0, 0, 0);
	Map_AddSurfaces(entity, 0);
}
#line 296

/*
=============
Map_BrushModel
=============
*/
static void Map_BrushModel( entity_t *ent, const char *modelName )
{
	int modelIndex;

	modelIndex = atoi( modelName + 1 );
	if ( modelIndex <= 0 )
	{
		WarningMsg( 1, "Entity %i has bad brush model %s\n", ent - entities, modelName );
		return;
	}
	Map_AddSurfaces( ent, modelIndex );
}

/*
=============
XModelAlloc
=============
*/
void *XModelAlloc(int size)
{
	void *buffer = new (std::nothrow) char[size];
	if (!buffer)
		ErrorMsg("Out of memory allocating %i bytes for an xmodel", size);
	memset(buffer, 0, size);
	return buffer;
}

/*
=============
Map_MiscModel
=============
*/
static void Map_MiscModel(entity_t *entity, bool scriptModel)
{
	if (Map_IntForKey(entity, "spawnflags") & 6)
		return;

	const char *modelName = Map_ValueForKey(entity, "model");
	if (!modelName)
		return;
	if (Com_IsLegacyXModelName(modelName))
		modelName += 7;

	char shadowName[128];
	strcpy(shadowName, "shadow_");
	strcat(shadowName, modelName);
	XModel *model = XModelPrecache(shadowName, XModelAlloc, XModelAlloc);
	if (!model)
	{
		model = XModelPrecache(modelName, XModelAlloc, XModelAlloc);
		if (!model)
		{
			WarningMsg(1, "failed to load misc_model '%s'\n", modelName);
			return;
		}
	}

	orientation_t orientation;
	Map_GetEntityOrientation(entity, &orientation);
	float scale = Map_FloatForKey(entity, "modelscale");
	if (scale == 0.0f)
		scale = 1.0f;

	float modelScale[3] = {scale, scale, scale};
	AddStaticModelCollision(model, modelScale, &orientation, scriptModel);

	float mins[3], maxs[3];
	R_GetXModelBounds(model, orientation.axis, mins, maxs);
	float center[3];
	Vec3Avg(mins, maxs, center);
	Vec3Mad(orientation.origin, scale, center, center);
	AddStaticModelLightGridSample(center);

	float localSamples[8][3], worldSamples[8][3];
	float scaledSample[3];
	unsigned int sampleCount = R_GetXModelSamplePoints(model, localSamples, 8);
	for (unsigned int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex)
	{
		Vec3Scale(localSamples[sampleIndex], scale, scaledSample);
		OrientationPosToWorldPos(&orientation, scaledSample, worldSamples[sampleIndex]);
	}

	float extent[3];
	Vec3Sub(maxs, mins, extent);
	float traceLength = Vec3Length(extent) * scale;
	AddStaticModelToGroundLitList(entity, worldSamples, sampleCount, center, traceLength, orientation.axis[2]);
}

/*
=============
Map_Light
=============
*/
static void Map_Light( entity_t *ent )
{
	float origin[3];
	const char *defName;
	float radius;
	float color[3];
	float intensity;
	const char *targetName;
	const entity_t *target;
	float targetOrigin[3];
	float direction[3];
	float distance;
	float fovOuter;
	float fovInner;
	float cosOuter;
	float cosInner;

	if ( Map_IntForKey( ent, "spawnflags" ) & 3 )
		return;
	if ( !Map_VectorForKey( ent, "origin", origin ) )
		return;
	defName = Map_ValueForKey( ent, "def" );
	if ( !defName || !defName[0] )
		defName = "light_point_linear";
	radius = Map_FloatForKey( ent, "radius" );
	if ( radius == 0.0f )
	{
		WarningMsg( 1, "WARNING: ignoring light at (%.0f %.0f %.0f): no 'radius' key\n", origin[0], origin[1], origin[2] );
		return;
	}
	if ( !Map_VectorForKey( ent, "_color", color ) )
	{
		WarningMsg( 1, "WARNING: ignoring light at (%.0f %.0f %.0f): no '_color' key\n", origin[0], origin[1], origin[2] );
		return;
	}
	intensity = Map_FloatForKey( ent, "intensity" );
	if ( intensity <= 0.0f )
		intensity = 1.0f;
	ColorNormalizeMax( color );
	Vec3Scale( color, intensity, color );
	targetName = Map_ValueForKey( ent, "target" );
	if ( !targetName )
	{
		AddPointLight( 0, origin, radius, color, defName );
		return;
	}
	target = Map_FindEntityWithKeyValue( "targetname", targetName );
	if ( !target )
	{
		WarningMsg( 1, "WARNING: ignoring light at (%.0f %.0f %.0f): target entity '%s' not found\n", origin[0], origin[1],
					origin[2], targetName );
		return;
	}
	if ( !Map_VectorForKey( target, "origin", targetOrigin ) )
		return;
	Vec3Sub( origin, targetOrigin, direction );
	distance = Vec3Normalize( direction );
	fovOuter = Map_FloatForKey( ent, "fov_outer" );
	if ( fovOuter == 0.0f )
		cosOuter = distance / sqrt( distance * distance + 4096.0f );
	else
	{
		cosOuter = cosf( (fovOuter * (M_PI / 180.0f)) * 0.5f );
	}
	fovInner = Map_FloatForKey( ent, "fov_inner" );
	cosInner = cosf( (fovInner * (M_PI / 180.0f)) * 0.5f );
	if ( cosInner < cosOuter )
	{
		WarningMsg( 1, "WARNING: ignoring spotlight at (%.0f %.0f %.0f): fov_inner > fov_outer\n", origin[0], origin[1], origin[2] );
		return;
	}
	AddSpotLight( 0, origin, radius, color, defName, direction, cosOuter, cosInner, Map_IntForKey( ent, "exponent" ) );
}

/*
=============
Map_FinishEntity
=============
*/
static void Map_FinishEntity(entity_t *entity)
{
	const char *classname = Map_ValueForKey(entity, "classname");
	if (!classname)
	{
		const char *origin = Map_ValueForKey(entity, "origin");
		if (origin)
			WarningMsg(1, "WARNING: entity at (%s) is missing a classname.\n", origin);
		else
			WarningMsg(1, "WARNING: entity is missing a classname.\n");
		return;
	}
	if (!stricmp(classname, "worldspawn"))
	{
		Map_WorldSpawn(entity);
		return;
	}
	if (!stricmp(classname, "misc_model"))
	{
		Map_MiscModel(entity, false);
		return;
	}
	if (!stricmp(classname, "script_model"))
	{
		Map_MiscModel(entity, true);
		return;
	}
	if (!stricmp(classname, "light"))
	{
		Map_Light(entity);
		return;
	}
	const char *model = Map_ValueForKey(entity, "model");
	if (model && model[0] == '*')
		Map_BrushModel(entity, model);
}

/*
=============
Map_FinishEntities
=============
*/
/* Dead-code reconstruction (not original source): Map_FinishEntities. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 520
static void Map_FinishEntities()
{
	for (int entity = 0; entity < num_entities; ++entity)
		Map_FinishEntity(&entities[entity]);
}

/*
=============
Map_AddPrimaryLights
=============
*/
static void Map_AddPrimaryLights()
{
	for (int index = 0; index < primaryLightCount; ++index)
	{
		const DiskPrimaryLight *light = &primaryLights[index];
		if (light->type == 3)
			AddPointLight(index, light->origin, light->radius, light->color, light->defName);
		else if (light->type == 2)
		{
			AddSpotLight(index, light->origin, light->radius, light->color, light->defName,
			             light->dir, light->cosHalfFovOuter, light->cosHalfFovInner, light->exponent);
		}
	}
}

/*
=============
Map_LoadMaterials
=============
*/
static void Map_LoadMaterials( void )
{
	int materialIndex;
	const char *name;

	for ( materialIndex = 0; materialIndex < numShaders; materialIndex++ )
	{
		name = dshaders[materialIndex].material;
		if ( name[0] != '*' && strcmp( name, "noshader" ) && !RegisterMaskedMaterial( name, 4 ) )
			WarningMsg( 1, "couldn't load material '%s'\n", name );
	}
}

/*
=============
Map_Read
=============
*/
bool Map_Read( const char *name )
{
	LoadBspFile( name, 0 );
	ParseEntities();
	InitGeometry();
	Map_LoadMaterials();
	Map_FinishEntities();
	Map_AddPrimaryLights();
	InitLightingSamples();
	Map_ReadPolyFile( name );
	return true;
}

/*
=============
Map_Write
=============
*/
void Map_Write( const char *name )
{
	UnparseEntities();
	WriteBspFile( name );
}

