/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - unaligned little-endian reads from model files.
===========================================================================
*/
#ifndef CONSUMEDATA_H
#define CONSUMEDATA_H

#include <string.h>

/*
=============
ConsumeShort
=============
*/
inline short ConsumeShort( const unsigned char **pos )
{
	union
	{
		unsigned char b[sizeof( short )];
		short s;
	} u;

	memcpy( u.b, *pos, sizeof( short ) );
	*pos += sizeof( short );
	return u.s;
}

/*
=============
ModelReadUnsignedShort
=============
*/
inline unsigned short ModelReadUnsignedShort( const unsigned char **pos )
{
	union
	{
		unsigned char b[sizeof( unsigned short )];
		unsigned short s;
	} u;

	memcpy( u.b, *pos, sizeof( unsigned short ) );
	*pos += sizeof( unsigned short );
	return u.s;
}

/*
=============
ConsumeLong
=============
*/
inline int ConsumeLong( const unsigned char **pos )
{
	union
	{
		unsigned char b[sizeof( int )];
		int i;
	} u;

	memcpy( u.b, *pos, sizeof( int ) );
	*pos += sizeof( int );
	return u.i;
}

/*
=============
ConsumeFloat
=============
*/
inline float ConsumeFloat( const unsigned char **pos )
{
	union
	{
		unsigned char b[sizeof( float )];
		float f;
	} u;

	memcpy( u.b, *pos, sizeof( float ) );
	*pos += sizeof( float );
	return u.f;
}

#endif
