/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007).

Distributed under the terms in
COPYING (GPL version 3 or later, with id Software's additional terms).
===========================================================================
*/

#ifndef Q3MAP_Q_SHARED_VECTORS_H
#define Q3MAP_Q_SHARED_VECTORS_H

#include "q_shared.h"

#define VectorSet( v, x, y, z ) ( (v)[0] = (x), (v)[1] = (y), (v)[2] = (z) )

float GetLeanFraction( float f );
void AddLeanToPosition( float *pos, float yaw, float leanFrac, float leanDist, float scale );


typedef enum
{
	CSPFT_STRING,
	CSPFT_STRING_MAX_STRING_CHARS,
	CSPFT_STRING_MAX_QPATH,
	CSPFT_STRING_MAX_OSPATH,
	CSPFT_INT,
	CSPFT_QBOOLEAN,
	CSPFT_FLOAT,
	CSPFT_MILLISECONDS,
	CSPFT_NUM_BASE_FIELD_TYPES
} csParseFieldType_t;

typedef struct cspField_t
{
	const char *szName;
	int iOffset;
	int iFieldType;
} cspField_t;

#endif
