/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
#include "cmdline.h"
#include "threads.h"

QuantumThreadGlobals threadGlob;

/*
=============
ForEachQuantumWorkerThread
=============
*/
static DWORD __stdcall ForEachQuantumWorkerThread(void *parameter)
{
	int workerIndex = (int)parameter;
	for (LONG quantum = InterlockedExchangeAdd(&threadGlob.nextQuantum, 1);
	     quantum < threadGlob.quantumCount;
	     quantum = InterlockedExchangeAdd(&threadGlob.nextQuantum, 1))
	{
		threadGlob.function(quantum, workerIndex);
		if (!workerIndex)
		{
			SetProgress(quantum + 1, threadGlob.quantumCount);
		}
	}
	return 0;
}

/*
=============
ForEachQuantumMultiThreaded
=============
*/
static void ForEachQuantumMultiThreaded(QuantumFunction function, int threadCount)
{
	DWORD threadIds[MAX_QUANTUM_THREADS];
	HANDLE handles[MAX_QUANTUM_THREADS];
	for (int index = 0; index < THREAD_LOCK_COUNT; ++index)
		threadGlob.locks[index] = 0;
	threadGlob.nextQuantum = 0;
	threadGlob.function = function;
	for (int index = 0; index < threadCount; ++index)
		handles[index] = CreateThread(0, 0, ForEachQuantumWorkerThread, (void *)index, 0, &threadIds[index]);
	WaitForMultipleObjects(threadCount, handles, TRUE, INFINITE);
}

/*
=============
ForEachQuantumSingleThreaded
=============
*/
static void ForEachQuantumSingleThreaded(QuantumFunction function)
{
	for (int quantum = 0; quantum < threadGlob.quantumCount; ++quantum)
	{
		function(quantum, 0);
		UpdateProgress(1);
	}
}

/*
=============
ForEachQuantum
=============
*/
void ForEachQuantum(int count, QuantumFunction function, int threadCount)
{
	threadGlob.quantumCount = count;
	SetProgress(0, count);
	threadGlob.threadCount = threadCount;
	if (threadCount == 1)
		ForEachQuantumSingleThreaded(function);
	else
		ForEachQuantumMultiThreaded(function, threadCount);
}

/*
=============
ThreadLockIndex
=============
*/
/* Dead-code reconstruction (not original source): ThreadLockIndex. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 85
static int ThreadLockIndex(const void *key)
{
	return (unsigned)key % THREAD_LOCK_COUNT;
}

/*
=============
AcquireThreadLock
=============
*/
void AcquireThreadLock(const void *key)
{
	if (threadGlob.threadCount != 1)
	{
		volatile LONG *lock = &threadGlob.locks[ThreadLockIndex(key)];
		while (InterlockedCompareExchange(lock, 1, 0))
			Sleep(0);
	}
}

/*
=============
ReleaseThreadLock
=============
*/
void ReleaseThreadLock(const void *key)
{
	if (threadGlob.threadCount != 1)
		threadGlob.locks[ThreadLockIndex(key)] = 0;
}
