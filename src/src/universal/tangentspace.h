#ifndef __TANGENTSPACE_H__
#define __TANGENTSPACE_H__

#define MAX_TANGENT_SPACE_VERTS 0x10000

// strided vertex streams: positions, normals and texture coordinates in, tangents and binormals out
struct TangentSpaceSources
{
	float *xyz;
	float *normal;
	float *st;
	float *tangent;
	float *binormal;
	int xyzStride;
	int normalStride;
	int stStride;
	int tangentStride;
	int binormalStride;
};

void CalculateTangentSpace( const TangentSpaceSources *sources, int vertCount, const unsigned short *indices,
	int indexCount );

#endif
