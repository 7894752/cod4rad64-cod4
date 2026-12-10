/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007).

Distributed under the terms in
COPYING (GPL version 3 or later, with id Software's additional terms).
===========================================================================
*/

// q_round.h -- biased x87 float to int rounding helpers
//
// The bias constants are 0.5 - 2^-30 (floor, ceil) and 2^-30 (nearest); fistp
// rounds with the current mode (round to nearest even), so these are not C casts.

#ifndef Q_ROUND_H
#define Q_ROUND_H

#ifdef _WIN64
#include <math.h>

__inline int FloorToInt( float value ) {
	return (int)floor( value );
}

__inline int FastRound( const float x ) {
	return (int)floor( x + 0.5f );
}

__inline int CeilToInt( float value ) {
	return (int)ceil( value );
}
#else
__inline int FloorToInt( float value ) {
	double bias = 0.49999999906867743;
	int result;
	__asm {
		fld value
		fsub bias
		fistp result
	}
	return result;
}

__inline int FastRound( const float x ) {
	int result;
	double bias = 9.31322574615478515625e-10;
	__asm {
		fld x
		fadd bias
		fistp result
	}
	return result;
}
__inline int CeilToInt( float value ) {
	double bias = 0.49999999906867743;
	int result;
	__asm {
		fld value
		fadd bias
		fistp result
	}
	return result;
}
#endif

#endif
