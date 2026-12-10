/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
#ifndef COM_PACK_H
#define COM_PACK_H
typedef unsigned char byte;
union PackedUnitVec
{
	unsigned packed;
	byte array[4];
};
union PackedTexCoords
{
	unsigned packed;
	unsigned short array[2];
};
union FloatBits
{
	float f;
	int i;
	unsigned u;
	byte b[4];
};

PackedUnitVec Vec3PackUnitVec(const float unitVec[3]);
void Vec3UnpackUnitVec(PackedUnitVec packed, float out[3]);
PackedTexCoords Vec2PackTexCoords(const float v[2]);
void Vec2UnpackTexCoords(PackedTexCoords, float out[2]);

#endif
