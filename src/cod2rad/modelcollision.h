/*
===========================================================================
cod2rad - static model collision for shadow traces.
===========================================================================
*/
#ifndef MODELCOLLISION_H
#define MODELCOLLISION_H

#include "../common/q_shared.h"

struct MaskedMaterial;
struct TraceWork;
struct XModel;

struct ModelCollisionTri
{
	float origin[3];
	float edge0[3];
	float edge1[3];
	const MaskedMaterial *material;
	float uv[3][2];
};

void BuildModelCollision( const float mins[3], const float maxs[3] );
void TraceStaticModels( TraceWork *work );
void AddStaticModelCollision( const XModel *model, const float scale[3], const orientation_t *orientation, bool flipped );

#endif
