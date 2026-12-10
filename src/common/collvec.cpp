#include "../src/universal/com_math.h"
#include "../src/universal/assertive.h"

static void CollVec_ComputePlane( const float *dirA, const float *dirB, const float *start, const float *opposite, const float *end, float *plane )
{
	double normal[3];
	double dist;
	double scale;
	double invScale;

	normal[0] = dirA[1] * dirB[2] - dirA[2] * dirB[1];
	normal[1] = dirA[2] * dirB[0] - dirA[0] * dirB[2];
	normal[2] = dirA[0] * dirB[1] - dirA[1] * dirB[0];
	dist = ( ( start[0] + end[0] ) * normal[0] + ( start[1] + end[1] ) * normal[1] + ( start[2] + end[2] ) * normal[2] ) * 0.5;
	scale = opposite[0] * normal[0] + opposite[1] * normal[1] + opposite[2] * normal[2] - dist;
	assertMsg( scale > 0, va( "scale = %lg", scale ) );
	invScale = 1.0 / scale;
	plane[0] = normal[0] * invScale;
	plane[1] = normal[1] * invScale;
	plane[2] = normal[2] * invScale;
	plane[3] = invScale * dist;
}

void CollVec_ComputeTrianglePlanes( const float *p0, const float *p1, const float *p2, const float *normal, float *plane1,
	float *plane2 )
{
	vec3_t edge1;
	vec3_t edge2;

	Vec3Sub( p1, p0, edge1 );
	Vec3Sub( p2, p0, edge2 );
	CollVec_ComputePlane( normal, edge2, p0, p1, p2, plane1 );
	CollVec_ComputePlane( edge1, normal, p0, p2, p1, plane2 );
}
