#ifndef __TEXTUREVECS_H__
#define __TEXTUREVECS_H__

void TextureAxisFromPlane( const vec3_t normal, vec3_t xv, vec3_t yv );
void TextureAxisFromNormal( const vec3_t normal, vec3_t xv, vec3_t yv, int *s, int *t );
void TextureVecsToQuakeParms( const vec3_t planeNormal, float planeDist, float mappingVecs[2][4], float scale[2],
	float shift[2], float *rotate, float *skew );
void QuakeTextureVecs( const vec3_t planeNormal, const float scale[2], const float shift[2], float rotate, float skew,
	float mappingVecs[2][4] );

#endif
