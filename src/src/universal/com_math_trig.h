#ifndef COM_MATH_TRIG_H
#define COM_MATH_TRIG_H

/*
=============
FastSinCos
=============
*/
__inline void FastSinCos( float radians, float *sinOut, float *cosOut ) {
#ifdef _WIN64
	*sinOut = sinf( radians );
	*cosOut = cosf( radians );
#else
	__asm {
		push eax
		push ecx
		fld radians
		fsincos
		mov ecx, cosOut
		mov eax, sinOut
		fstp dword ptr [ecx]
		fstp dword ptr [eax]
		pop ecx
		pop eax
	}
#endif
}

#endif
