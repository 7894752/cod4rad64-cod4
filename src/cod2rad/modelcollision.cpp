/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - static model collision for shadow traces.
===========================================================================
*/
#include "cmdline.h"
#include "../src/universal/com_math.h"
#include "../src/universal/assertive.h"
#include "../common/q_shared.h"
#include "../src/qcommon/cm_tracebox.h"
#include "../cod2map/aabbtree.h"
#include "../common/bspfile.h"
#include "maskedmaterial.h"
#include "../src/xanim/dobj.h"
#include "../src/gfx_d3d/r_xsurface.h"
#include "../src/universal/surfaceflags.h"
#include "geometry.h"
#include "modelcollision.h"
#include "trace.h"
#include <new>

#define MODEL_COLLISION_TREE_NODES	1024

struct ModelCollisionAabbTree
{
	float bounds[2][3];
	int triangleCount;
	ModelCollisionTri *triangles;
	int childCount;
	ModelCollisionAabbTree *children;
};

struct ModelCollisionMesh
{
	const XModel *model;
	ModelCollisionAabbTree *tree;
	ModelCollisionMesh *next;
};

struct ModelCollision
{
	const ModelCollisionMesh *mesh;
	const void *instanceInfo[4];
	float origin[3];
	float inverseAxis[3][3];
	float mins[3];
	float maxs[3];
	bool flipped;
	ModelCollision *next;
};

struct ModelCollisionPartition
{
	int axis;
	float distance;
	int modelCount;
	ModelCollision *models;
};

struct ModelCollisionGlobals
{
	ModelCollisionMesh *meshes;
	float maxZ;
	ModelCollision *unfiltered;
	ModelCollisionPartition nodes[MODEL_COLLISION_TREE_NODES - 1];	// complete binary tree: 2^10 - 1 nodes
};

ModelCollisionGlobals modelCollisionGlob;

void GetRotatedBounds( const float bounds[2][3], const float origin[3], const float axis[3][3], float rotatedBounds[2][3] );
void CollVec_ComputeTrianglePlanes( const float *p0, const float *p1, const float *p2, const float *normal, float *plane1,
									float *plane2 );

/*
=============
InitModelCollisionTree_r
=============
*/
static void InitModelCollisionTree_r(int index, const float mins[2], const float maxs[2])
{
	float splitBounds[2];
	int axis;
	float distance;

	if ( index > ARRAY_COUNT( modelCollisionGlob.nodes ) )
		return;
	axis = maxs[0] - mins[0] < maxs[1] - mins[1];
	distance = ( mins[axis] + maxs[axis] ) * 0.5f;
	modelCollisionGlob.nodes[index].axis = axis;
	modelCollisionGlob.nodes[index].distance = distance;
	splitBounds[axis] = distance;
	splitBounds[1 - axis] = maxs[1 - axis];
	InitModelCollisionTree_r( 2 * index + 1, mins, splitBounds );
	splitBounds[1 - axis] = mins[1 - axis];
	InitModelCollisionTree_r( 2 * index + 2, splitBounds, maxs );
}

/*
=============
FilterModelCollisionIntoTree
=============
*/
static void FilterModelCollisionIntoTree( ModelCollision *model )
{
	unsigned int index;
	ModelCollisionPartition *node;

	if ( modelCollisionGlob.maxZ < model->maxs[2] )
		modelCollisionGlob.maxZ = model->maxs[2];
	index = 0;
	modelCollisionGlob.nodes[0].modelCount++;
	node = modelCollisionGlob.nodes;
	do
	{
		if ( model->maxs[node->axis] < node->distance - 0.001f )
			index = 2 * index + 1;
		else if ( model->mins[node->axis] > node->distance + 0.001f )
			index = 2 * index + 2;
		else
			break;
		node = &modelCollisionGlob.nodes[index];
		node->modelCount++;
	}
	while ( 2 * index + 2 < MODEL_COLLISION_TREE_NODES - 1 );
	model->next = node->models;
	node->models = model;
}

/*
=============
BuildModelCollision
=============
*/
void BuildModelCollision( const float mins[3], const float maxs[3] )
{
	ModelCollision *model;
	ModelCollision *next;

	InitModelCollisionTree_r( 0, mins, maxs );
	model = modelCollisionGlob.unfiltered;
	modelCollisionGlob.maxZ = -131072.0f;
	while ( model )
	{
		next = model->next;
		FilterModelCollisionIntoTree( model );
		model = next;
	}
	modelCollisionGlob.unfiltered = NULL;
}

#line 156
/*
=============
BuildStaticModelCollTree
=============
*/
static ModelCollisionAabbTree *BuildStaticModelCollTree( int triCount, ModelCollisionTri triangles[], float mins[][3], float maxs[][3] )
{
	GenericAabbTree treeNodes[8192];
	GenericAabbTreeOptions options;
	int nodeCount;
	ModelCollisionAabbTree *tree;
	int nodeIndex;
	int triIndex;

	options.itemCount = triCount;
	options.items = triangles;
	options.itemSize = sizeof( ModelCollisionTri );
	options.reorderBounds = 1;
	options.mins = mins;
	options.maxs = maxs;
	options.nodes = treeNodes;
	options.maxNodes = ARRAY_COUNT( treeNodes );
	options.minItemsPerLeaf = 16;
	options.maxLeafItems = 32;
	nodeCount = BuildAabbTree( &options );
	tree = new (std::nothrow) ModelCollisionAabbTree[nodeCount];
	if ( !tree )
		ErrorMsg( "Couldn't allocate %i bytes for model collision AABB tree", sizeof( ModelCollisionAabbTree ) * nodeCount );
	for ( nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++ )
	{
#line 180 "C:\\trees\\cod3\\cod3src\\cod2rad\\modelcollision.cpp"
		assert( treeNodes[nodeIndex].firstItem >= 0 );
		assert( treeNodes[nodeIndex].firstItem + treeNodes[nodeIndex].itemCount <= triCount );
		tree[nodeIndex].triangleCount = treeNodes[nodeIndex].itemCount;
		tree[nodeIndex].triangles = &triangles[treeNodes[nodeIndex].firstItem];
		tree[nodeIndex].childCount = treeNodes[nodeIndex].childCount;
		tree[nodeIndex].children = &tree[treeNodes[nodeIndex].firstChild];
		ClearBounds( tree[nodeIndex].bounds[0], tree[nodeIndex].bounds[1] );
		for ( triIndex = treeNodes[nodeIndex].firstItem; triIndex < treeNodes[nodeIndex].firstItem + treeNodes[nodeIndex].itemCount; triIndex++ )
			ExpandBounds( mins[triIndex], maxs[triIndex], tree[nodeIndex].bounds[0], tree[nodeIndex].bounds[1] );
	}
	return tree;
}

/*
=============
BuildStaticModelCollisionTri
=============
*/
static void BuildStaticModelCollisionTri(const MaskedMaterial *material, const unsigned short indices[3], const float positions[][3], const float texcoords[][2], ModelCollisionTri *triangle, float mins[3], float maxs[3])
{
	Vec3Copy(positions[indices[0]], triangle->origin);
	Vec3Sub(triangle->origin, positions[indices[1]], triangle->edge0);
	Vec3Sub(triangle->origin, positions[indices[2]], triangle->edge1);
	triangle->material = material;
	Vec2Copy(texcoords[indices[0]], triangle->uv[0]);
	Vec2Copy(texcoords[indices[1]], triangle->uv[1]);
	Vec2Copy(texcoords[indices[2]], triangle->uv[2]);
	Vec3Copy(positions[indices[0]], mins);
	Vec3Copy(positions[indices[0]], maxs);
	AddPointToBounds(positions[indices[1]], mins, maxs);
	AddPointToBounds(positions[indices[2]], mins, maxs);
}

/*
=============
BuildStaticModelCollisionMesh
=============
*/
/* Dead-code reconstruction (not original source): AllowsModelCollision. Tests material shadow-
   collision flags and alpha masks; inlined at call sites, leaving an unreferenced copy. Its
   original name is not known. */
unsigned char MaskedMaterial::AllowsModelCollision() const
{
	if ((material->toolFlags & MATERIAL_TOOLFLAG_ALPHA_TEST_MASK) != MATERIAL_TOOLFLAG_ALPHA_TEST_DISABLE && !alphaMask)
		return false;
	if (material->surfaceFlags & SURF_NOCASTSHADOW)
		return false;
	if (!(material->contents & (CONTENTS_SOLID | CONTENTS_FOLIAGE | CONTENTS_CLIPSHOT)))
		return false;
	return true;
}

const ModelCollisionMesh *BuildStaticModelCollisionMesh(const XModel *xmodel)
{
	ModelCollisionMesh *mesh = new (std::nothrow) ModelCollisionMesh;
	if (!mesh)
		ErrorMsg("Out of memory for model collision mesh (%i bytes)", sizeof(*mesh));
	mesh->model = xmodel;
	mesh->tree = 0;
	mesh->next = modelCollisionGlob.meshes;
	modelCollisionGlob.meshes = mesh;
	if (XModelBad(xmodel))
		return mesh;
	DObjModel_s part;
	part.model = (XModel *)xmodel;
	part.boneName = 0;
	part.ignoreCollision = false;
	__declspec(align(16)) DObj_s object;
	DObjCreate(&part, 1, 0, (char *)&object, 0);
	__declspec(align(16)) DObjAnimMat pose[DOBJ_MAX_PARTS];
	DObjCreateSkel(&object, (char *)pose, 0);
	int requested[4];
	memset(requested, 0xff, sizeof(requested));
	DObjCalcSkel(&object, requested);
	char lods[32];
	memset(lods, 0, sizeof(lods));
	int surfCount = DObjGetSurfaces(&object, requested, lods);
    int used = 0;
#line 276 "C:\\trees\\cod3\\cod3src\\cod2rad\\modelcollision.cpp"
    assertMsg(surfCount == XModelGetSurfCount( xmodel, 0 ), va("model name: '%s'", XModelGetName(xmodel)));

	const MaskedMaterial *materials[DOBJ_MAX_SURFS];
	unsigned int index = 0;
	for (; index < surfCount; ++index)
	{
		const char *materialName = DObjGetSurfaceName(&object, 0, index, 0);
		materials[index] = RegisterMaskedMaterial(materialName, 2);
		if (!materials[index]->AllowsModelCollision())
			materials[index] = 0;
		else
			used += XSurfaceGetNumTris(DObjGetSurface(&object, 0, index, 0));
	}
	if (!used)
	{
		DObjFree(&object);
		return mesh;
	}
	ModelCollisionTri *triangles = new (std::nothrow) ModelCollisionTri[used];
	if (!triangles)
		ErrorMsg("Out of memory for model collision triangles (%i bytes for %i tris)", sizeof(*triangles) * used, used);
	float (*bounds)[3] = new (std::nothrow) float[2 * used][3];
	if (!bounds)
		ErrorMsg("Out of memory for model collision triangle bounds (%i bytes for %i tris)", sizeof(*bounds) * 2 * used, used);
	float (*maxs)[3] = bounds + used;
	float positions[32768][3], texcoords[32768][2];
	unsigned short indices[32704];
	used = 0;
	for (index = 0; index < surfCount; ++index)
	{
		if (!materials[index])
			continue;
		XSurface *surface = DObjGetSurface(&object, 0, index, 0);
		XSurfaceGetTris(surface, indices, 0);
		XSurfaceGetVerts(surface, positions[0], texcoords[0], 0);
		int count = XSurfaceGetNumTris(surface);
		// Skip the trailing degenerate triangle.
		if (indices[count * 3 - 3] == indices[count * 3 - 2])
			--count;
		const MaskedMaterial *mat = materials[index];
		for (int triangle = 0; triangle < count; ++triangle)
			BuildStaticModelCollisionTri(mat, indices + 3 * triangle, positions, texcoords, triangles + used + triangle, bounds[used + triangle], maxs[used + triangle]);
		used += count;
	}
	mesh->tree = BuildStaticModelCollTree(used, triangles, bounds, maxs);
	delete[] bounds;
	DObjFree(&object);
	return mesh;
}

/*
=============
FindStaticModelCollisionMesh
=============
*/
/* Dead-code reconstruction (not original source): FindStaticModelCollisionMesh. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
#line 330
const ModelCollisionMesh *FindStaticModelCollisionMesh(const XModel *model)
{
	const ModelCollisionMesh *mesh;

	for ( mesh = modelCollisionGlob.meshes; mesh; mesh = mesh->next )
	{
		if ( mesh->model == model )
			return !mesh->tree ? NULL : mesh;
	}
	mesh = BuildStaticModelCollisionMesh( model );
	return !mesh->tree ? NULL : mesh;
}

#line 333
/*
=============
AddStaticModelCollision
=============
*/
void AddStaticModelCollision(const XModel *model, const float scale[3], const orientation_t *orientation, bool flipped)
{
	const ModelCollisionMesh *mesh = FindStaticModelCollisionMesh(model);
	if (!mesh)
		return;
	float axis[3][3], absBounds[2][3];
	Vec3Scale(orientation->axis[0], scale[0], axis[0]);
	Vec3Scale(orientation->axis[1], scale[1], axis[1]);
	Vec3Scale(orientation->axis[2], scale[2], axis[2]);
	GetRotatedBounds(mesh->tree->bounds, orientation->origin, axis, absBounds);
	if (!options.modelShadows)
		return;
#line 363 "C:\\trees\\cod3\\cod3src\\cod2rad\\modelcollision.cpp"
	iassert(absBounds[1][0] - absBounds[0][0] >= 0);
	iassert(absBounds[1][1] - absBounds[0][1] >= 0);
	iassert(absBounds[1][2] - absBounds[0][2] >= 0);
	ModelCollision *instance = new (std::nothrow) ModelCollision;
	if (!instance)
		ErrorMsg("Out of memory on static model instance");
	instance->next = modelCollisionGlob.unfiltered;
	modelCollisionGlob.unfiltered = instance;
	instance->mesh = mesh;
	instance->flipped = flipped;
	Vec3Copy(orientation->origin, instance->origin);
	MatrixInverse(axis, instance->inverseAxis);
	Vec3Copy(absBounds[0], instance->mins);
	Vec3Copy(absBounds[1], instance->maxs);
}

/*
=============
TraceModelCollisionTree_r
=============
*/
static void TraceModelCollisionTree_r(const ModelCollisionAabbTree *tree, bool flipped, TraceWork *work)
{
	if (CM_TraceBox(&work->input, tree->bounds[0], tree->bounds[1], work->out.fraction))
		return;
	if (tree->childCount)
	{
		for (int child = 0; child < tree->childCount; ++child)
			TraceModelCollisionTree_r(tree->children + child, flipped, work);
	}
	else
		for (int triangle = 0; triangle < tree->triangleCount; ++triangle)
			SweepPointThroughModelTriangle(tree->triangles + triangle, flipped, work);
}

/*
=============
TraceModelList
=============
*/
static void TraceModelList(const ModelCollision *models, TraceWork *work)
{
	TraceInput original = work->input;
	for (const ModelCollision *instance = models; instance; instance = instance->next)
	{
		if (CM_TraceBox(&original, instance->mins, instance->maxs, work->out.fraction))
			continue;
		const float (*axis)[3] = instance->inverseAxis;
		float point[3];
		Vec3Sub(original.start, instance->origin, point);
		MatrixTransformVector(point, axis, work->input.start);
		Vec3Sub(original.end, instance->origin, point);
		MatrixTransformVector(point, instance->inverseAxis, work->input.end);
		Vec3Sub(work->input.end, work->input.start, work->input.delta);
		CM_CalcTraceExtents(&work->input);
		if (original.supersampleAlpha)
		{
			TraceInput &input = work->input;
			MatrixTransformVector(original.sampleCross0, instance->inverseAxis, input.sampleCross0);
			MatrixTransformVector(original.sampleCross1, instance->inverseAxis, input.sampleCross1);
		}
		TraceModelCollisionTree_r(instance->mesh->tree, instance->flipped, work);
	}
	work->input = original;
}

#line 452
/*
=============
TraceStaticModels_r
=============
*/
static void TraceStaticModels_r(int index, const float start[3], const float end[3], TraceWork *work)
{
	if (start[2] >= modelCollisionGlob.maxZ && end[2] >= modelCollisionGlob.maxZ)
		return;
	for (;;)
	{
		const ModelCollisionPartition *node = &modelCollisionGlob.nodes[index];
		if (!node->modelCount)
			return;
		if (node->models)
			TraceModelList(node->models, work);
		if ((unsigned int)(2 * index + 2) >= 1023)
			return;
		if (start[node->axis] <= node->distance && end[node->axis] <= node->distance)
			index = 2 * index + 1;
		else if (start[node->axis] >= node->distance && end[node->axis] >= node->distance)
			index = 2 * index + 2;
		else
		{
			#line 475 "C:\\trees\\cod3\\cod3src\\cod2rad\\modelcollision.cpp"
			sanityCheck( end[node->axis] - start[node->axis] != 0 );
			float fraction = (node->distance - start[node->axis]) / (end[node->axis] - start[node->axis]);
			float middle[3];
			for (int component = 0; component < 3; ++component)
				middle[component] = start[component] + fraction * (end[component] - start[component]);
			middle[node->axis] = node->distance;
			if (start[node->axis] < node->distance)
			{
				TraceStaticModels_r(2 * index + 1, start, middle, work);
				TraceStaticModels_r(2 * index + 2, middle, end, work);
			}
			else
			{
				TraceStaticModels_r(2 * index + 2, start, middle, work);
				TraceStaticModels_r(2 * index + 1, middle, end, work);
			}
			return;
		}
	}
}

/*
=============
TraceStaticModels
=============
*/
void TraceStaticModels(TraceWork *work)
{
	float start[3], end[3];
	Vec3Copy(work->input.start, start);
	const float fraction = work->out.fraction;
	Vec3Lerp(work->input.start, work->input.end, fraction, end);
	TraceStaticModels_r(0, start, end, work);
}
