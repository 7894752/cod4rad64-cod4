/*
===========================================================================
cod2rad - quantum worker scheduling and address-keyed locks.
===========================================================================
*/
#ifndef THREADS_H
#define THREADS_H

#include <windows.h>

enum
{
	THREAD_LOCK_COUNT = 1021,
#ifdef _WIN64
	MAX_QUANTUM_THREADS = 8
#else
	MAX_QUANTUM_THREADS = 4
#endif
};

typedef void (*QuantumFunction)( int quantum, int thread );

struct QuantumThreadGlobals
{
	int threadCount;
	volatile LONG locks[THREAD_LOCK_COUNT];
	QuantumFunction function;
	volatile LONG nextQuantum;
	int quantumCount;
};

extern QuantumThreadGlobals threadGlob;


void AcquireThreadLock( const void *key );
void ReleaseThreadLock( const void *key );
void ForEachQuantum( int count, QuantumFunction function, int threadCount );

#endif
