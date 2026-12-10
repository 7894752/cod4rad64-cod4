/*
===========================================================================
cod2rad (Call of Duty 4 tools, 2007) - light transport between lightmap samples.
===========================================================================
*/
#include "cmdline.h"
#include "../src/universal/com_math.h"
#include "../src/universal/assertive.h"
#include "../common/q_shared.h"
#include "../common/bspfile.h"
#include "../src/universal/surfaceflags.h"
#include "maskedmaterial.h"
#include "geometry.h"
#include "lighting.h"
#include "pointlights.h"
#include "threads.h"
#include "compile.h"
#include <new>
#include <float.h>

typedef unsigned int uint;

struct BlockAllocatorFreeList
{
	unsigned int blocks;
	BlockAllocatorFreeList *next;
};

struct BlockAllocator
{
	unsigned int itemBytes;
	unsigned int blockMask;
	unsigned int blockShift;
	unsigned int smallListCount;
	BlockAllocatorFreeList *largeFree;
	BlockAllocatorFreeList **smallFree;
	unsigned int poolTotal;
	unsigned int used;
	byte *buffer;
};

struct RadiositySample
{
	float direction[3];
	float radius;
};

struct CompileGlobals
{
	int compileLightCount;
	float threadMaxRadiosity[MAX_QUANTUM_THREADS];
	float radiositySampleWeight;
	RadiositySample *radiositySamples;
	BlockAllocator transportAllocators[2][MAX_QUANTUM_THREADS];
	unsigned int pingPongSource;
	unsigned int pingPongDest;
};

static CompileGlobals compileGlob;
static WeightedSample s_workerSamples[MAX_QUANTUM_THREADS][512][124];

static float RadiosityStep( int threads );
static TraceHitResult FindLightingTransferAtPointInDir( const float point[3], const float basis[3][3], int directionIndex, WeightedSample out[], int *count );
void TraceStaticModels( TraceWork *trace );
void CalculateGroundLightingForAllStaticModels( void );
void CalculateLightGrid( int threads );
void SetLightingSampleAreas( int threads );
void SetLightingSampleColors( int threads );
void BuildLightTransfers( int threads );
void BuildCollision( void );
float Vec2DistanceSq( const float p1[2], const float p2[2] );

inline bool IsPowerOf2( unsigned int value )
{
	return (value & (value - 1)) == 0;
}

inline int MinInt( int a, int b ) { return a <= b ? a : b; }
inline int MaxInt( int a, int b ) { return a >= b ? a : b; }

/*
=============
BlockAlloc_Init
=============
*/
static void BlockAlloc_Init(BlockAllocator *blockAlloc, uint blockSize, uint blockGranularity, uint smallListCount, uint poolCount)
{
#line 83 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assert( blockAlloc);
	assert( blockSize * blockGranularity >= sizeof( BlockAllocatorFreeList ));
	assert( blockGranularity > 0 && IsPowerOf2( blockGranularity ));
	assert( (poolCount & (blockGranularity - 1)) == 0);
	assert( poolCount > 0);
	blockAlloc->itemBytes = blockSize;
	blockAlloc->blockMask = blockGranularity - 1;
	blockAlloc->blockShift = 31 - CountLeadingZeros(blockGranularity);
	blockAlloc->smallListCount = smallListCount;
	blockAlloc->largeFree = 0;
	blockAlloc->smallFree = new (std::nothrow) BlockAllocatorFreeList *[smallListCount];
	if (!blockAlloc->smallFree)
		ErrorMsg("Out of memory initializing small lists for custom allocator");
	memset(blockAlloc->smallFree, 0, smallListCount * sizeof(BlockAllocatorFreeList *));
	blockAlloc->poolTotal = poolCount / blockGranularity;
	blockAlloc->used = blockAlloc->poolTotal;
	blockAlloc->buffer = 0;
}

/*
=============
BlockAlloc_Free
=============
*/
/* Dead-code reconstruction (not original source): BlockAlloc_Free. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 107
static void BlockAlloc_Free(BlockAllocator *allocator, BlockAllocatorFreeList *node, uint count)
{
	uint blocks = (count + allocator->blockMask) >> allocator->blockShift;

	if (blocks <= allocator->smallListCount)
	{
		node->next = allocator->smallFree[blocks - 1];
		allocator->smallFree[blocks - 1] = node;
		return;
	}

	node->blocks = blocks;
	node->next = allocator->largeFree;
	allocator->largeFree = node;
}

/*
=============
BlockAlloc_Alloc
=============
*/
static void *BlockAlloc_Alloc(BlockAllocator *blockAlloc, uint count)
{
	uint blockMask = blockAlloc->blockMask;
	uint allocCount = (count + blockMask) >> blockAlloc->blockShift;
	BlockAllocatorFreeList **link;
	BlockAllocatorFreeList *block = 0;
	if (allocCount <= blockAlloc->smallListCount)
	{
		link = &blockAlloc->smallFree[allocCount - 1];
		if (*link)
		{
			block = *link;
			*link = block->next;
			return block;
		}
	}
	else
	{
		for (link = &blockAlloc->largeFree; (block = *link) != 0; link = &block->next)
		{
			if (block->blocks >= allocCount)
				break;
		}
	}
	if (!block)
	{
		uint blockSize = blockMask + 1;
		if (blockAlloc->used + allocCount > blockAlloc->poolTotal)
		{
			uint remaining = blockAlloc->poolTotal - blockAlloc->used;
			if (remaining)
				BlockAlloc_Free(blockAlloc, (BlockAllocatorFreeList *)(blockAlloc->buffer + blockAlloc->used * blockAlloc->itemBytes * blockSize), remaining * blockSize);
			blockAlloc->buffer = new (std::nothrow) byte[blockAlloc->poolTotal * blockAlloc->itemBytes * blockSize];
			if (!blockAlloc->buffer)
				ErrorMsg("Out of memory");
			blockAlloc->used = 0;
		}
#line 186 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
		vassert(allocCount <= blockAlloc->poolTotal, "%i, %i", allocCount, blockAlloc->poolTotal);
		void *allocation = blockAlloc->buffer + blockAlloc->used * blockAlloc->itemBytes * blockSize;
		blockAlloc->used += allocCount;
		return allocation;
	}
	*link = block->next;
	const uint available = block->blocks;
	if (available > allocCount)
	{
		const uint blockSize = blockAlloc->blockMask + 1;
		BlockAllocatorFreeList *remainder = (BlockAllocatorFreeList *)((byte *)block + blockAlloc->itemBytes * blockSize * allocCount);
		const uint freeItems = (available - allocCount) * blockSize;
		BlockAlloc_Free(blockAlloc, remainder, freeItems);
	}
	return block;
}

/*
=============
BlockAlloc_Realloc
=============
*/
static void *BlockAlloc_Realloc(BlockAllocator *allocator, void *oldMemory, uint oldCount, uint additionalCount)
{
	if (!oldCount)
		return BlockAlloc_Alloc(allocator, additionalCount);
	uint oldBlocks = (oldCount + allocator->blockMask) >> allocator->blockShift;
	uint extra = ((oldCount + allocator->blockMask + additionalCount) >> allocator->blockShift) - oldBlocks;
	if (!extra)
		return oldMemory;
	if (oldMemory == allocator->buffer + allocator->itemBytes * (allocator->blockMask + 1) * (allocator->used - oldBlocks) && allocator->used + extra <= allocator->poolTotal)
	{
		allocator->used += extra;
		return oldMemory;
	}
	void *memory = BlockAlloc_Alloc(allocator, oldCount + additionalCount);
	memcpy(memory, oldMemory, oldCount * allocator->itemBytes);
	BlockAlloc_Free(allocator, (BlockAllocatorFreeList *)oldMemory, oldCount);
	return memory;
}

/*
=============
LightingDirectionToBasisWeights
=============
*/
static void LightingDirectionToBasisWeights( const float direction[3], float weights[4] )
{
	float phase;
	float polarAngle;

	phase = atan2( direction[1], direction[0] );
	phase = phase * 0.477464825f - 0.75f;
	if ( phase < 0.0f )
		phase += 3.0f;
	else if ( phase > 3.0f )
		phase -= 3.0f;

	if ( phase < 1.0f )
	{
		weights[1] = 1.0f - phase;
		weights[2] = phase;
		weights[3] = 0.0f;
	}
	else if ( phase < 2.0f )
	{
		weights[1] = 0.0f;
		weights[2] = 2.0f - phase;
		weights[3] = phase - 1.0f;
	}
	else
	{
		weights[1] = phase - 2.0f;
		weights[2] = 0.0f;
		weights[3] = 3.0f - phase;
	}

	polarAngle = acos( direction[2] );
	weights[0] = 1.0f - polarAngle / 0.9553166f;
	if ( weights[0] < 0.0f )
		weights[0] = 0.0f;
	else if ( weights[0] > 1.0f )
		weights[0] = 1.0f;

	weights[1] *= 1.0f - weights[0];
	weights[2] *= 1.0f - weights[0];
	weights[3] *= 1.0f - weights[0];
}

/*
=============
AddLightingForBasisDirs
=============
*/
void AddLightingForBasisDirs(const LightingSampleVars *vars, float out[][3])
{
	float energy[3];
	for (int i = 0; i < options.radiosityTraceCount; ++i)
	{
		if (vars->skyInfluences[i] != 0)
		{
			Vec3Scale(options.skyColor, vars->skyInfluences[i], energy);
			GatherSurfaceIncidentEnergyForLightFromDir(energy, compileGlob.radiositySamples[i].direction, out);
		}
	}
	for (uint i = 0; i < vars->directTransportCount; ++i)
	{
		const DirectLightTransport *transport = &vars->directTransport[i];
		GatherSurfaceIncidentEnergyForLightFromDir(transport->energy, transport->direction, out);
	}
	for (uint i = 0; i < vars->bouncedTransportCount; ++i)
	{
		const LightTransfer *transfer = &vars->bouncedTransport[i];
		const LightingSampleVars *source = GetLightingSampleVarsForIndex(transfer->sampleIndex);
		float reflected[3];
		WeightedTraceProduct(source, reflected);
		Vec3Scale(reflected, transfer->weight, energy);
		GatherSurfaceIncidentEnergyForLightFromDir(energy, compileGlob.radiositySamples[transfer->sampleIndex.fields.directionIndex].direction, out);
	}
}

/*
=============
ApplySkyLightingToSampleVars
=============
*/
void ApplySkyLightingToSampleVars( LightingSampleVars *sampleVars )
{
	for ( int sampleIndex = 0; sampleIndex < options.radiosityTraceCount; ++sampleIndex )
	{
		float cosineWeight = compileGlob.radiositySamples[sampleIndex].direction[2] * sampleVars->skyInfluences[sampleIndex];
		float transferredEnergy[3];
		Vec3Scale( options.skyColor, cosineWeight, transferredEnergy );
#line 355 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
		assertVec3NotNaN( transferredEnergy );
		Vec3Add( sampleVars->incidentLight, transferredEnergy, sampleVars->incidentLight );
		Vec3Add( sampleVars->unscatteredIncidentLight[compileGlob.pingPongDest], transferredEnergy, sampleVars->unscatteredIncidentLight[compileGlob.pingPongDest] );
#line 358 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
		assertVec3NotNaN( sampleVars->unscatteredIncidentLight[compileGlob.pingPongDest] );
	}
}

/*
=============
SampleBasisLightingOnHemisphere
=============
*/
/* Dead-code reconstruction (not original source): SampleBasisLightingOnHemisphere. Evaluates 4-basis incident energy over a hemisphere grid for the unused standalone debug sampler.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
void SampleBasisLightingOnHemisphere( const float incidentEnergy[4][3], float (*samples)[3], int sampleCount )
{
	for ( int row = 0; row < sampleCount; ++row )
	{
		float direction[3];
		direction[1] = (row + 0.5f) / (float)sampleCount * 2.0f - 1.0f;
		for ( int column = 0; column < sampleCount; ++column )
		{
			direction[0] = (column + 0.5f) / (float)sampleCount * 2.0f - 1.0f;
			float radiusSquared = direction[0] * direction[0] + direction[1] * direction[1];
			float heightSquared = 1.0f - radiusSquared;
			if ( heightSquared >= 0.0f )
			{
				float weights[4];
				direction[2] = sqrt( heightSquared );
				LightingDirectionToBasisWeights( direction, weights );
				Vec3Clear( *samples );
				for ( int basisIndex = 0; basisIndex < 4; ++basisIndex )
					Vec3Mad( *samples, weights[basisIndex], incidentEnergy[basisIndex], *samples );
				++samples;
			}
		}
	}
}

/*
=============
AddDirectLightTransport
=============
*/
static void AddDirectLightTransport(int thread, const float energy[3], const float direction[3], LightingSampleVars *sampleVars)
{
	sampleVars->directTransport = (DirectLightTransport *)BlockAlloc_Realloc(&compileGlob.transportAllocators[1][thread], sampleVars->directTransport, sampleVars->directTransportCount, 1);
	DirectLightTransport *transport = &sampleVars->directTransport[sampleVars->directTransportCount];
	Vec3Copy(energy, transport->energy);
	Vec3Copy(direction, transport->direction);
	++sampleVars->directTransportCount;
#line 406 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assert( sampleVars->directTransportCount );
}

/*
=============
AddBouncedLightTransport
=============
*/
static void AddBouncedLightTransport(int thread, WeightedSample *source, LightingSample *destination, int directionIndex, float weight)
{
#line 418 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assertWithFloat( weight >= -1.0e-5f, weight );
	if (weight <= 0)
		return;
	LightingSampleIndex index;
	index.fields.s = source->s;
	index.fields.t = source->t;
	index.fields.lightmapIndex = source->lightmapIndex;
	index.fields.directionIndex = directionIndex;
	LightingSampleVars *vars = destination->vars;
	for (uint i = 0; i < vars->bouncedTransportCount; ++i)
	{
		LightTransfer *transport = &vars->bouncedTransport[i];
		if (transport->sampleIndex.packed == index.packed)
		{
			transport->weight += weight;
			return;
		}
	}
	vars->bouncedTransport = (LightTransfer *)BlockAlloc_Realloc(&compileGlob.transportAllocators[0][thread], vars->bouncedTransport, vars->bouncedTransportCount, 1);
	LightTransfer *transport = &vars->bouncedTransport[vars->bouncedTransportCount];
	transport->sampleIndex = index;
	transport->weight = weight;
	++vars->bouncedTransportCount;
}

/*
=============
FindLightingSamplesAndNormalFromPointInDirWithLength
=============
*/
TraceHitResult FindLightingSamplesAndNormalFromPointInDirWithLength(const float point[3], const float direction[3], float length, bool nearest, WeightedSample *samples, int *sampleCount, float hitPoint[3], float normal[3])
{
	*sampleCount = 0;
	TraceWork trace;
	float start[3], end[3];
	Vec3Mad(point, 0.125f, direction, start);
	Vec3Mad(start, length, direction, end);
	TraceSetup(start, end, 0, 0, &trace);
	TraceWorld(&trace);
	if (!trace.out.uniqueHitCount)
		return TRACE_NO_SAMPLE;
	const TraceHit *last = &trace.out.hits[trace.out.uniqueHitCount - 1];
	if (hitPoint)
	{
		Vec3Lerp(start, end, last->fraction, hitPoint);
	}
	if (normal)
		Vec3Copy(last->geometry.world->normal, normal);
	const LitTriangle *triangle = last->geometry.world;
	if (triangle->material->material->surfaceFlags & SURF_SKY)
	{
		if (direction[2] < 0)
			return TRACE_NO_SAMPLE;
		if (normal)
		{
			TraceStaticModels(&trace);
			if (trace.out.hits[trace.out.uniqueHitCount - 1].geoType == TRACE_HIT_MODEL_GEO)
				return TRACE_NO_SAMPLE;
		}
		return TRACE_SKY;
	}
	if (Vec3Dot(direction, triangle->normal) >= 0)
	{
		if (!triangle->type)
			SetTriangleType((LitTriangle *)triangle);
		return last->geometry.world->type == 1 ? TRACE_BACKFACE_UNDERGROUND : TRACE_BACKFACE_OTHER;
	}
	WeightedSample *out = samples;
	for (uint hitIndex = 0; hitIndex < (uint)trace.out.uniqueHitCount; ++hitIndex)
	{
		const TraceHit *hit = &trace.out.hits[hitIndex];
		const TraceHitGeo &geometry = hit->geometry;
		const LitTriangle *tri = geometry.world;
		if (tri->lightmapIndex == LIGHTMAP_NONE)
			continue;
		float uv[2];
		Vec2Scale(diskGfxVertices[0][tri->indices[0]].lightmap, (1.0f - hit->barycentric[0] - hit->barycentric[1]), uv);
		Vec2Mad(uv, hit->barycentric[0], diskGfxVertices[0][tri->indices[1]].lightmap, uv);
		Vec2Mad(uv, hit->barycentric[1], diskGfxVertices[0][tri->indices[2]].lightmap, uv);
		float scaledUv[2];
		Vec2Scale(uv, 512.0f, scaledUv);
		float hitWeight = GetHitWeightFromSampleMask(hit->sampleMask);
		if (nearest)
		{
			const LitTriangle *sampleTriangle = geometry.world;
			int lightmapIndex = sampleTriangle->lightmapIndex;
			out->lightmapIndex = lightmapIndex;
			out->primaryLightIndex = sampleTriangle->primaryLightIndex;
			int s = (int)floor(scaledUv[0]);
			out->s = MaxInt(0, MinInt(LMAP_WIDTH_MIN - 1, s));
			int t = (int)floor(scaledUv[1]);
			out->t = MaxInt(0, MinInt(LMAP_HEIGHT_MIN - 1, t));
			out->weight = hitWeight;
			out->sample = GetLightingSample(lightmapIndex, out->s, out->t);
			if (out->sample->areaX2 > 0)
				++out;
		}
		else
		{
			int s = (int)floor(scaledUv[0]), t = (int)floor(scaledUv[1]);
			float weights[2][2];
			weights[0][1] = scaledUv[0] - s;
			weights[0][0] = 1 - weights[0][1];
			weights[1][1] = scaledUv[1] - t;
			weights[1][0] = 1 - weights[1][1];
			float weightSum = 0;
			WeightedSample *first = out;
			for (int y = 0; y < 2; ++y)
			{
				if (t + y == LMAP_HEIGHT_MIN || weights[1][y] == 0)
					continue;
#line 549 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
				if ((unsigned int)(t + y) >= LMAP_HEIGHT_MIN)
					Assert_MyHandler(__FILE__, __LINE__, 1, "t doesn't index LMAP_HEIGHT_MIN\n\t%i not in [0, %i)", t + y, LMAP_HEIGHT_MIN);
				for (int x = 0; x < 2; ++x)
				{
					if (s + x == LMAP_WIDTH_MIN || weights[0][x] == 0)
						continue;
#line 556 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
					if ((unsigned int)(s + x) >= LMAP_WIDTH_MIN)
						Assert_MyHandler(__FILE__, __LINE__, 1, "s doesn't index LMAP_WIDTH_MIN\n\t%i not in [0, %i)", s + x, LMAP_WIDTH_MIN);
					WeightedSample *sample = out;
					const LitTriangle *sampleTriangle = geometry.world;
					sample->lightmapIndex = sampleTriangle->lightmapIndex;
					sample->primaryLightIndex = sampleTriangle->primaryLightIndex;
					sample->s = s + x;
					sample->t = t + y;
					sample->weight = weights[0][x] * weights[1][y];
					sample->sample = GetLightingSample(sample->lightmapIndex, sample->s, sample->t);
					if (sample->sample->areaX2 > 0)
					{
						weightSum += out++->weight;
					}
				}
			}
			if (first != out && weightSum * hitWeight < 0.999f)
			{
				float scale = hitWeight / weightSum;
				for (WeightedSample *sample = first; sample != out; ++sample)
					sample->weight *= scale;
			}
		}
	}
	if (out == samples)
		return TRACE_NO_SAMPLE;
	*sampleCount = out - samples;
	return TRACE_LIGHTING_SAMPLES;
}

/*
=============
AddLightInfluence
=============
*/
static void AddLightInfluence( int thread, LightInfluenceType influenceType, const float direction[3], float cosine,
							   const float energy[3], const float unscattered[3], const float axis[3][3],
							   float primaryVisibility, LightingSubSample *subSample )
{
	LightingSampleVars *sampleVars = subSample->sample->vars;
	Vec3Mad( sampleVars->incidentLight, cosine, energy, sampleVars->incidentLight );
	Vec3Mad( sampleVars->unscatteredIncidentLight[compileGlob.pingPongDest], cosine, unscattered, sampleVars->unscatteredIncidentLight[compileGlob.pingPongDest] );
#line 651 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assertVec3NotNaN( sampleVars->unscatteredIncidentLight[compileGlob.pingPongDest] );
	if ( influenceType == LIGHT_INFLUENCE_PRIMARY )
	{
		sampleVars->primaryVisibility[subSample->y][subSample->x] += primaryVisibility;
	}
	else if ( influenceType == LIGHT_INFLUENCE_DIRECT )
	{
		float localDirection[3];
		localDirection[0] = Vec3Dot( axis[0], direction );
		localDirection[1] = Vec3Dot( axis[1], direction );
		localDirection[2] = Vec3Dot( axis[2], direction );
		AddDirectLightTransport( thread, energy, localDirection, sampleVars );
	}
	else
	{
#line 666 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
		assert( influenceType == LIGHT_INFLUENCE_COINCIDENT );
		Vec3Add( energy, sampleVars->coincidentLight, sampleVars->coincidentLight );
	}
}

/*
=============
SunTraceAtPoint
=============
*/
static void SunTraceAtPoint( int thread, int primaryLightIndex, const float point[3], const float cross0[3], const float cross1[3],
							 const float axis[3][3], float weight, float subAreaX2, LightingSubSample *subSample )
{
	TraceWork trace;
#line 688 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assert( subSample );
	assert( subSample->sample );
	assert( subSample->sample->vars );
	assertWithFloat( subAreaX2 > 0, subAreaX2 );
	float cosine = Vec3Dot( axis[2], options.sunDirection );
	if ( cosine <= 0 )
		return;
	float start[3], end[3];
	Vec3Mad( point, 0.125f, axis[2], start );
	Vec3Mad( start, 262144.0f, options.sunDirection, end );
	TraceSetup( start, end, cross0, cross1, &trace );
	TraceWorld( &trace );
	if ( !trace.out.uniqueHitCount )
		return;
	if ( !(trace.out.hits[trace.out.uniqueHitCount - 1].geometry.world->material->material->surfaceFlags & SURF_SKY) )
		return;
	TraceStaticModels( &trace );
#line 710 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assert( trace.out.uniqueHitCount );
	const TraceHit *hit = &trace.out.hits[trace.out.uniqueHitCount - 1];
	float visibility;
	if ( hit->geoType == TRACE_HIT_MODEL_GEO )
	{
		if ( !hit->geometry.modelFlipped )
			return;
		visibility = 0.01f;
	}
	else
	{
		if ( !(hit->geometry.world->material->material->surfaceFlags & SURF_SKY) )
			return;
		visibility = GetHitWeightFromSampleMask( hit->sampleMask );
	}
	LightInfluenceType influenceType = primaryLightIndex == options.sunPrimaryLightIndex ? LIGHT_INFLUENCE_PRIMARY : LIGHT_INFLUENCE_DIRECT;
	float energy[3], unscattered[3];
	Vec3Scale( options.sunColor, visibility * weight, energy );
	Vec3Scale( options.sunUnscatteredColor, visibility * weight, unscattered );
	AddLightInfluence( thread, influenceType, options.sunDirection, cosine, energy, unscattered, axis, visibility * subAreaX2, subSample );
}

/*
=============
LightTraceAtPoint
=============
*/
static void LightTraceAtPoint(int thread, int primaryLightIndex, int lightIndex, const float point[3], const float cross0[3], const float cross1[3], const float axis[3][3], float weight, float area, LightingSubSample *sample)
{
	float color[3], direction[3], cosine;
	LightInfluenceType influence = PointLightEvaluatePoint(primaryLightIndex, lightIndex - 2, point, cross0, cross1, axis[2], direction, color, &cosine);
	if (influence != LIGHT_INFLUENCE_NONE)
	{
		float energy[3];
		Vec3Scale(color, weight, energy);
		AddLightInfluence(thread, influence, direction, cosine, energy, energy, axis, area, sample);
	}
}

static TraceHitResult FindLightingTransferAtPointInDir(const float point[3], const float basis[3][3], int dirIndex, WeightedSample *out, int *count);

/*
=============
FindLightingTransfers
=============
*/
bool FindLightingTransfers(int thread, int primaryLightIndex, const float point[3], const float tangent[3], const float binormal[3], const float basis[3][3], float area, float subArea, LightingSubSample *subSample)
{
	LightingSampleVars *sampleVars = subSample->sample->vars;
	float shifted[3];
#line 773 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assert( sampleVars );
	if (options.relight)
		AcquireThreadLock(sampleVars);
	else
	{
		TraceHitResult results[512];
		int sampleCounts[512];
		bool anyUnderground = false, allBlocked = true;
		int i;
		for (i = 0; i < options.radiosityTraceCount; ++i)
		{
			results[i] = FindLightingTransferAtPointInDir(point, basis, i, s_workerSamples[thread][i], &sampleCounts[i]);
			if (results[i] == TRACE_BACKFACE_UNDERGROUND)
				anyUnderground = true;
			else if (results[i] > TRACE_BACKFACE_OTHER)
				allBlocked = false;
		}
		if (allBlocked)
			return false;
		if (anyUnderground)
		{
			Vec3Mad(point, 0.1f, basis[2], shifted);
			if (IsPointUnderGround(shifted))
				return false;
		}
		AcquireThreadLock(sampleVars);
		float scale = compileGlob.radiositySampleWeight * area;
		for (i = 0; i < options.radiosityTraceCount; ++i)
		{
			if (results[i] == TRACE_SKY)
				sampleVars->skyInfluences[i] += scale;
			else if (results[i] == TRACE_LIGHTING_SAMPLES)
				for (int j = 0; j < sampleCounts[i]; ++j)
					AddBouncedLightTransport(thread, &s_workerSamples[thread][i][j], subSample->sample, i, s_workerSamples[thread][i][j].weight * scale);
		}
	}
	sampleVars->validSubsamples |= 1 << (subSample->x + 2 * subSample->y);
	SunTraceAtPoint(thread, primaryLightIndex, point, tangent, binormal, basis, area, subArea, subSample);
	for (int light = 2; light < compileGlob.compileLightCount; ++light)
		LightTraceAtPoint(thread, primaryLightIndex, light, point, tangent, binormal, basis, area, subArea, subSample);
	ReleaseThreadLock(sampleVars);
	return true;
}

/*
=============
RadiositySampleRadius
=============
*/
static float RadiositySampleRadius( int index )
{
	float radiusSquared;
	int sampleIndex;
	float distSq;

	radiusSquared = 0.999f - sqrt( compileGlob.radiositySamples[index].direction[0] * compileGlob.radiositySamples[index].direction[0]
								   + compileGlob.radiositySamples[index].direction[1] * compileGlob.radiositySamples[index].direction[1] );
	radiusSquared *= radiusSquared;
	for ( sampleIndex = 0; sampleIndex < options.radiosityTraceCount; sampleIndex++ )
	{
		if ( sampleIndex == index )
			continue;
		distSq = Vec2DistanceSq( compileGlob.radiositySamples[index].direction, compileGlob.radiositySamples[sampleIndex].direction ) * 0.25f;
		if ( radiusSquared > distSq )
			radiusSquared = distSq;
	}
	return sqrt( radiusSquared );
}

/*
=============
GenerateRadiositySamples
=============
*/
static void GenerateRadiositySamples()
{
	int sampleIndex;
	RadiositySample *sample;

	compileGlob.radiositySamples = new (std::nothrow) RadiositySample[options.radiosityTraceCount];
	if (!compileGlob.radiositySamples)
		ErrorMsg("Out of memory allocating %i radiosity samples\n", options.radiosityTraceCount);
	UniformPointsOnHemisphere( options.radiosityTraceCount, compileGlob.radiositySamples, sizeof( RadiositySample ) );
	if ( options.radiosityTraceCount == 1 )
	{
		sample = &compileGlob.radiositySamples[0];
		sample->direction[0] = 0.0f;
		sample->direction[1] = 0.0f;
	}
	for ( sampleIndex = 0; sampleIndex < options.radiosityTraceCount; sampleIndex++ )
	{
		sample = &compileGlob.radiositySamples[sampleIndex];
		sample->radius = RadiositySampleRadius( sampleIndex ) * options.jitter;
	}
	compileGlob.radiositySampleWeight = 2.0f / options.radiosityTraceCount;
}

/*
=============
GatherLightToSample
=============
*/
static void GatherLightToSample( LightingSample *toSample, int thread )
{
#line 898 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assert( toSample );
	assert( toSample->vars );
	LightingSampleVars *sampleVars = toSample->vars;
	float *gatheredIncidentLight = sampleVars->unscatteredIncidentLight[compileGlob.pingPongDest];
	Vec3Clear( gatheredIncidentLight );
	for ( unsigned int transportIndex = 0; transportIndex < sampleVars->bouncedTransportCount; ++transportIndex )
	{
		const LightTransfer *transport = &sampleVars->bouncedTransport[transportIndex];
		float cosine = compileGlob.radiositySamples[transport->sampleIndex.fields.directionIndex].direction[2];
		const LightingSampleVars *sourceVars = GetLightingSampleVarsForIndex( transport->sampleIndex );
		float reflected[3];
		Vec3Mul( sourceVars->unscatteredIncidentLight[compileGlob.pingPongSource], sourceVars->color, reflected );
		Vec3Mad( gatheredIncidentLight, cosine * transport->weight, reflected, gatheredIncidentLight );
	}
#line 912 "C:\\trees\\cod3\\cod3src\\cod2rad\\compile.cpp"
	assertVec3NotNaN( gatheredIncidentLight );
	Vec3Add( sampleVars->incidentLight, gatheredIncidentLight, sampleVars->incidentLight );
	float luminance = (gatheredIncidentLight[0] + gatheredIncidentLight[1] + gatheredIncidentLight[2]) * (1.0f / 3.0f);
	if ( compileGlob.threadMaxRadiosity[thread] < luminance )
		compileGlob.threadMaxRadiosity[thread] = luminance;
}

/*
=============
RadiosityStep
=============
*/
static float RadiosityStep(int threads)
{
	compileGlob.pingPongSource = compileGlob.pingPongDest;
	compileGlob.pingPongDest = 1 - compileGlob.pingPongDest;
	memset(compileGlob.threadMaxRadiosity, 0, sizeof(compileGlob.threadMaxRadiosity));
	ForEachUsefulLightingSample(GatherLightToSample, threads);
	for (int i = 1; i < threads; ++i)
		if (compileGlob.threadMaxRadiosity[0] < compileGlob.threadMaxRadiosity[i])
			compileGlob.threadMaxRadiosity[0] = compileGlob.threadMaxRadiosity[i];
	return compileGlob.threadMaxRadiosity[0];
}

/*
=============
Radiosity
=============
*/
static void Radiosity(float threshold, int threads)
{
	float firstEnergy = FLT_MAX;
	int bounce = 0;
	for (;;)
	{
		BeginProgress(va("Radiosity bounce %i...", ++bounce));
		float energy = RadiosityStep(threads);
		EndProgress();
		if (bounce == 1)
			firstEnergy = energy;
		else if (energy > firstEnergy * 2.0f)
		{
			PrintMsg("\n\nAborting radiosity due to a positive feedback loop.\n");
			PrintMsg("This can usually be fixed by changing '-traces' slightly (currently %i).\n", options.radiosityTraceCount);
			PrintMsg("Reducing the radiosity scale can also help this (currently %g).\n", options.radiosityScale);
			return;
		}
		if (!(energy > threshold) || bounce + 1 == options.maxBounces)
			return;
	}
}

/*
=============
InitTransportBuffers
=============
*/
static void InitTransportBuffers(int threads)
{
	uint directBytes = (256 * sizeof(DirectLightTransport) * compileGlob.compileLightCount + 0xFFFFF) & ~0xFFFFF;
	uint bouncedBytes = (options.radiosityTraceCount * options.traceFilter * 256 * sizeof(LightTransfer) + 0xFFFFF) & ~0xFFFFF;
	uint directItems = directBytes / (sizeof(DirectLightTransport) * 8) * 8;
	uint bouncedItems = bouncedBytes / (sizeof(LightTransfer) * 16) * 16;
	for (int i = 0; i < threads; ++i)
	{
		BlockAlloc_Init(&compileGlob.transportAllocators[1][i], sizeof(DirectLightTransport), 8, 32, directItems);
		BlockAlloc_Init(&compileGlob.transportAllocators[0][i], sizeof(LightTransfer), 16, 256, bouncedItems);
	}
}

/*
=============
Compile
=============
*/
void Compile(int threads)
{
	compileGlob.compileLightCount = GetPointLightCount() + 2;
	InitBasisDirs();
	InitBleeding();
	InitTransportBuffers(threads);
	BuildCollision();
	BeginProgress("Calculating sample areas...");
	SetLightingSampleAreas(threads);
	EndProgress();
	LightingSampleAreasFinished();
	BeginProgress("Getting radiosity color for each sample...");
	SetLightingSampleColors(threads);
	EndProgress();
	BeginProgress("Applying radiosity scale...");
	LightingSampleColorsFinished();
	EndProgress();
	GenerateRadiositySamples();
	if (options.relight && LoadForRelight())
	{
		options.saveRelight = false;
		BeginProgress("Building light transport for light sources...");
	}
	else
	{
		options.relight = false;
		BeginProgress("Building light transport for everything...");
	}
	BuildLightTransfers(threads);
	EndProgress();
	if (options.saveRelight)
		SaveForRelight();
	BeginProgress("Normalizing transport weights...");
	NormalizeLightTransfers(threads);
	EndProgress();
	BeginProgress("Seeding sky light...");
	ApplySkyLighting(threads);
	EndProgress();
	if (options.maxBounces > 1)
		Radiosity(0.001f, threads);
	BeginProgress("Finding lightmap bleeding...");
	FindBleeding(threads);
	EndProgress();
	BeginProgress("Building final lightmaps...");
	BuildFinalLightmaps(threads);
	EndProgress();
	BeginProgress("Calculating ground lighting for static models...");
	CalculateGroundLightingForAllStaticModels();
	EndProgress();
	CalculateLightGrid(threads);
}

/*
=============
FindLightingTransferAtPointInDir
=============
*/
static TraceHitResult FindLightingTransferAtPointInDir(const float point[3], const float basis[3][3], int directionIndex, WeightedSample out[], int *count)
{
	const RadiositySample *sample = &compileGlob.radiositySamples[directionIndex];
	float random[2], square;
	do
	{
		random[0] = rand() * (2.0f / RAND_MAX) - 1.0f;
		random[1] = rand() * (2.0f / RAND_MAX) - 1.0f;
		square = random[0] * random[0] + random[1] * random[1];
	} while (square > 1.0f);
	float radius = sample->radius;
	float local[3];
	local[0] = random[0] * radius + sample->direction[0];
	local[1] = random[1] * radius + sample->direction[1];
	float radiusSquared = local[0] * local[0] + local[1] * local[1];
	if (radiusSquared <= 1.0f)
	{
		float zSquared = 1.0f - radiusSquared;
		local[2] = sqrt(zSquared);
	}
	else
	{
		Vec2Normalize(local);
		local[2] = 0.001f;
	}
	bool nearest = options.traceFilter == 1;
	float direction[3];
	Vec3Scale(basis[0], local[0], direction);
	Vec3Mad(direction, local[1], basis[1], direction);
	Vec3Mad(direction, local[2], basis[2], direction);
	return FindLightingSamplesAndNormalFromPointInDirWithLength(point, direction, 262144.0f, nearest, out, count, 0, 0);
}

