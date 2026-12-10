/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - zone and hunk memory (universal/com_memory).

Tool builds omit debug-tracking wrappers and call the *Internal entry points.
===========================================================================
*/

#ifndef __COM_MEMORY_H__
#define __COM_MEMORY_H__

#ifdef __cplusplus
extern "C" {
#endif

#define TRACK_MISC_SWAP 3

void Z_FreeInternal( void *ptr );
void Z_VirtualFreeInternal( void *ptr );
void Z_VirtualDecommitInternal( void *ptr, int size );
void *Z_TryMallocInternal( int size );
void *Z_MallocInternal( int size );
void *Z_MallocGarbageInternal( int size );
void *Z_TryVirtualAllocInternal( int size );
void *Z_VirtualAllocInternal( int size );
void *Z_VirtualReserve( int size );
void Z_VirtualCommitInternal( void *ptr, int size );
const char *CopyStringInternal( const char *in );
void ReplaceStringInternal( const char **str, const char *in );
void FreeStringInternal( const char *str );

void Com_TouchMemory( void );
void Com_InitHunkMemory( void );
void Com_FreeHunkMemory( void );
void *Hunk_FindDataForFile( int type, const char *name );
int Hunk_DataOnHunk( void *data );
const char *Hunk_SetDataForFile( int type, const char *name, void *data, void *( *alloc )( int size ) );
void Hunk_AddData( int type, void *data, void *( *alloc )( int size ) );
void Hunk_OverrideDataForFile( int type, const char *name, void *data );
int Hunk_SetMark( void );
void Hunk_ClearToMark( int mark );
int Hunk_SetMarkLow( void );
void Hunk_ClearToMarkLow( int mark );
void Hunk_Clear( void );
int Hunk_Used( void );
void *Hunk_AllocateTempMemoryHighInternal( int size );
void Hunk_ClearTempMemoryHigh( void );
void *Hunk_AllocateTempMemoryInternal( int size );
void Hunk_FreeTempMemory( void *buf );
void Hunk_ClearTempMemory( void );
void Hunk_CheckTempMemoryClear( void );
void Hunk_CheckTempMemoryHighClear( void );
int Hunk_HideTempMemory( void );
void Hunk_ShowTempMemory( int permanent );
int Hunk_HideTempMemoryHigh( void );
void Hunk_ShowTempMemoryHigh( int permanent );

#ifdef __cplusplus
}

void *Hunk_AllocInternal( int size );
void *Hunk_AllocAlignInternal( int size, int alignment );
void *Hunk_AllocLowInternal( int size );
void *Hunk_AllocLowAlignInternal( int size, int alignment );
struct HunkUser;
HunkUser *Hunk_UserCreate( int maxSize, const char *name, bool fixed, bool tempMem, int type );
void Hunk_UserDestroy( HunkUser *user );
void *Hunk_UserAlloc( HunkUser *user, int size, int alignment );
char *Hunk_CopyString( HunkUser *user, const char *in );
void Hunk_ClearData( void );
void Hunk_ConvertTempToPermLowInternal( void );
void *Hunk_ReallocateTempMemoryInternal( int size );
#endif

#endif
