#include "../../common/con_channels.h"
#line 1 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
#line 1 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
#include <windows.h>
#include <stddef.h>
#include "../../common/q_shared.h"
#include "assertive.h"
#include "dvar.h"
#include "com_memory.h"
#include "../../common/con_channels.h"
typedef int psize_int;
#line 10
#define HUNK_MAGIC				0x89537892
#define HUNK_FREE_MAGIC			0x89537893
#define HUNK_MAX_ALIGNEMT		4096
#define FILE_HASH_SIZE			1024

struct fileData_s
{
	void *data;
	fileData_s *next;
	unsigned char type;
	char name[1];
};

struct hunkUsed_t
{
	int permanent;
	int temp;
};

struct hunkHeader_t
{
	unsigned int magic;
	int size;
	int dummy[2];
};

bool Sys_IsMainThread( void );
bool Sys_IsRenderThread( void );
long FS_HashFileName( const char *fname, int hashSize );
int FS_LoadStack( void );
void Com_Memset( void *dest, int val, int count );
int Sys_Milliseconds( void );
static int s_hunkTotal;
static HunkUser *g_debugUser;
static fileData_s *com_hunkData;
static fileData_s *com_fileDataHashTable[FILE_HASH_SIZE];
const struct dvar_s *com_dedicated = NULL;
static int g_largeLocalPos;
static unsigned char *s_hunkData = NULL;
static unsigned char *s_origHunkData = NULL;
static hunkUsed_t hunk_low;
static hunkUsed_t hunk_high;

void *Z_VirtualReserve( int size )
{
    void *buf;
#line 154 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assertWithInt( size > 0, size );
    buf = VirtualAlloc( NULL, size, MEM_RESERVE, PAGE_READWRITE );
#line 212 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assert( buf );
    return buf;
}

static int Z_TryVirtualCommitInternal( void *ptr, int size )
{
#line 288 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assertWithInt( size >= 0, size );
    return VirtualAlloc( ptr, size, MEM_COMMIT, PAGE_READWRITE ) != NULL;
}

void Z_VirtualDecommitInternal( void *ptr, int size )
{
#line 320 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assertWithInt( size >= 0, size );
    VirtualFree( ptr, size, MEM_DECOMMIT );
}

void Z_VirtualFreeInternal( void *ptr )
{
	VirtualFree( ptr, 0, MEM_RELEASE );
}

void *Z_TryVirtualAllocInternal( int size )
{
    void *buf = Z_VirtualReserve( size );
    if ( Z_TryVirtualCommitInternal( buf, size ) )
        return buf;
    Z_VirtualFreeInternal( buf );
    return NULL;
}

void Z_VirtualCommitInternal( void *ptr, int size )
{
    if ( !Z_TryVirtualCommitInternal( ptr, size ) )
    {
#line 423 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
        assertFail( va( "Z_VirtualCommit: failed to allocate %d bytes", size ) );
        Com_Printf( CON_CHANNEL_SYSTEM, "Z_VirtualCommit: failed to allocate %d bytes\n", size );
        Com_Error( ERR_FATAL, "Z_VirtualCommit: EXE_ERR_OUT_OF_MEMORY" );
    }
}

void Z_FreeInternal( void *ptr )
{
	free( ptr );
}

/*
=============
Z_FreeInternal
=============
*/


/*
=============
Z_VirtualFreeInternal
=============
*/


/*
=============
Z_VirtualDecommitInternal
=============
*/


/*
=============
Z_MallocFailed
=============
*/
#line 220
static void Z_MallocFailed( int size )
{
#line 590
	assertFail( va( "Z_Malloc: failed to allocate %d bytes", size ) );
	Com_PrintError( CON_CHANNEL_SYSTEM, "Z_Malloc: failed to allocate %d bytes\n", size );
	Com_Error( ERR_FATAL, "Z_Malloc: EXE_ERR_OUT_OF_MEMORY" );
}

/*
=============
Z_TryMallocGarbageInternal
=============
*/
/* Dead-code reconstruction (not original source): Z_TryMallocGarbageInternal. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
#line 600
static void *Z_TryMallocGarbageInternal( int size )
{
	return malloc( size );
}

/*
=============
Z_TryMallocInternal
=============
*/
/* Dead-code reconstruction (not original source): Z_TryMallocInternal. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 610
void *Z_TryMallocInternal( int size )
{
	void *buf;

	buf = Z_TryMallocGarbageInternal( size );
	if ( buf )
		Com_Memset( buf, 0, size );
	return buf;
}

/*
=============
Z_MallocInternal
=============
*/
void *Z_MallocInternal( int size )
{
	void *buf;

	buf = Z_TryMallocInternal( size );
	if ( !buf )
		Z_MallocFailed( size );
	return buf;
}

/*
=============
Z_MallocGarbageInternal
=============
*/
/* Dead-code reconstruction (not original source): Z_MallocGarbageInternal. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 640
void *Z_MallocGarbageInternal( int size )
{
	void *buf;

	buf = Z_TryMallocGarbageInternal( size );
	if ( !buf )
		Z_MallocFailed( size );
	return buf;
}

/*
=============
Z_TryVirtualAllocInternal
=============
*/


/*
=============
Z_VirtualAllocInternal
=============
*/
#line 519
void *Z_VirtualAllocInternal( int size )
{
	void *buf;

	buf = Z_TryVirtualAllocInternal( size );
	if ( !buf )
	{
#line 930
		assertFail( va( "Z_VirtualAlloc: failed to allocate %d bytes", size ) );
		Com_Printf( CON_CHANNEL_SYSTEM, "Z_VirtualAlloc: failed to allocate %d bytes\n", size );
		Com_Error( ERR_FATAL, "Z_VirtualAlloc: EXE_ERR_OUT_OF_MEMORY" );
	}
	return buf;
}

/*
=============
Z_VirtualReserveInternal
=============
*/


#line 547
/*
=============
Z_VirtualCommitInternal
=============
*/


/*
=============
CopyStringInternal
=============
*/
const char *CopyStringInternal( const char *in )
{
	char *out;

#line 966
	assert( in );
	out = (char *)Z_MallocInternal( strlen( in ) + 1 );
	strcpy( out, in );
	return out;
}

/*
=============
ReplaceStringInternal
=============
*/
void ReplaceStringInternal( const char **str, const char *in )
{
	unsigned int len;
	char *out;

#line 984
	assert( str );
	assert( in );
	len = strlen( in );
	if ( *str )
		Z_FreeInternal( (void *)*str );
	out = (char *)Z_MallocInternal( len + 1 );
	*str = out;
	strcpy( out, in );
}

/*
=============
FreeStringInternal
=============
*/
void FreeStringInternal( const char *str )
{
#line 1003
	assert( str );
	Z_FreeInternal( (void *)str );
}

#line 732
/* Dead-code reconstruction (not original source).
   Published page-touch routine, corroborated by original memory-access bounds
   and checksum output. Its inclusion here is inferred. */

void Hunk_Clear( void );
void Hunk_CheckTempMemoryClear( void );
void Hunk_CheckTempMemoryHighClear( void );

/*
=============
Com_InitHunkMemory
=============
*/
#line 799
void Com_InitHunkMemory( void )
{
#line 1253
	assert( Sys_IsMainThread() );
	assert( !s_hunkData );

	if ( FS_LoadStack() )
		Com_Error( ERR_FATAL, "Hunk initialization failed. File system load stack not zero" );

	s_hunkTotal = 192 * 1024 * 1024;
	s_hunkData = (unsigned char *)VirtualAlloc( NULL, s_hunkTotal, MEM_COMMIT, PAGE_READWRITE );
	if ( !s_hunkData )
		Com_Error( ERR_FATAL, va( "EXE_ERR_HUNK_ALLOC_FAILED%i", s_hunkTotal / ( 1024 * 1024 ) ) );
	s_origHunkData = s_hunkData;

	Hunk_Clear();
}

/*
=============
Com_FreeHunkMemory
=============
*/
#line 877
void Com_FreeHunkMemory( void )
{
#line 1339 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1342
	assert( s_hunkData );
	memset( com_fileDataHashTable, 0, sizeof( com_fileDataHashTable ) );
#line 1346
	assert( s_origHunkData );

	VirtualFree( s_origHunkData, 0, MEM_RELEASE );
	s_origHunkData = NULL;
	s_hunkData = NULL;
	s_hunkTotal = 0;
	memset( &hunk_low, 0, sizeof( hunk_low ) );
	memset( &hunk_high, 0, sizeof( hunk_high ) );
}

/*
=============
Hunk_FindDataForFileInternal
=============
*/
static void *Hunk_FindDataForFileInternal( int type, const char *name, int hash )
{
	fileData_s *searchFileData;

	for ( searchFileData = com_fileDataHashTable[hash]; searchFileData; searchFileData = searchFileData->next )
	{
		if ( searchFileData->type == type && !I_stricmp( searchFileData->name, name ) )
			return searchFileData->data;
	}
	return NULL;
}

/*
=============
Hunk_FindDataForFile
=============
*/
void *Hunk_FindDataForFile( int type, const char *name )
{
	int hash;

	hash = FS_HashFileName( name, FILE_HASH_SIZE );
	return Hunk_FindDataForFileInternal( type, name, hash );
}

/*
=============
Hunk_DataOnHunk
=============
*/
#line 939
int Hunk_DataOnHunk( void *data )
{
#line 1424 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 942 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
#line 1425 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( s_hunkData );
#line 943 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"

	if ( data < s_hunkData )
		return 0;
	return data < s_hunkData + s_hunkTotal;
}

#line 954
/*
=============
Hunk_SetDataForFile
=============
*/
const char *Hunk_SetDataForFile( int type, const char *name, void *data, void *( *alloc )( int size ) )
{
	fileData_s *fileData;
	int hash;

#line 1447 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 965 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"

	hash = FS_HashFileName( name, FILE_HASH_SIZE );
#line 1450 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( !Hunk_FindDataForFileInternal( type, name, hash ) );
#line 968 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"

#line 974
	fileData = (fileData_s *)alloc( strlen( name ) + offsetof( fileData_s, name ) + 1 );
	fileData->data = data;
	fileData->type = type;
#line 1460 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( type == fileData->type );
#line 978 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	strcpy( fileData->name, name );
	fileData->next = com_fileDataHashTable[hash];
	com_fileDataHashTable[hash] = fileData;
	return fileData->name;
}

#line 986
/*
=============
Hunk_AddData
=============
*/
void Hunk_AddData( int type, void *data, void *( *alloc )( int size ) )
{
	fileData_s *fileData;

#line 1478 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 996 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"

#line 1002
	fileData = (fileData_s *)alloc( offsetof( fileData_s, name ) );
	fileData->data = data;
	fileData->type = type;
#line 1488 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( type == fileData->type );
#line 1006 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	fileData->next = com_hunkData;
	com_hunkData = fileData;
}

#line 1012
/*
=============
Hunk_OverrideDataForFile
=============
*/
void Hunk_OverrideDataForFile( int type, const char *name, void *data )
{
	int hash;
	fileData_s *searchFileData;

#line 1506 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1023 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"

#line 1028
	hash = FS_HashFileName( name, FILE_HASH_SIZE );
	for ( searchFileData = com_fileDataHashTable[hash]; searchFileData; searchFileData = searchFileData->next )
	{
		if ( searchFileData->type == type && !I_stricmp( searchFileData->name, name ) )
		{
			searchFileData->data = data;
			return;
		}
	}
#line 1521 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assertFail( "Hunk_OverrideDataForFile: could not find data" );
#line 1038 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
}

#line 1043
/*
=============
Hunk_ClearDataFor
=============
*/
static void Hunk_ClearDataFor( fileData_s **pFileData, unsigned char *low, unsigned char *high )
{
	fileData_s *fileData;

#line 1537 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1053 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	while ( *pFileData )
	{
		fileData = *pFileData;
		if ( (unsigned char *)fileData < low || (unsigned char *)fileData >= high )
			pFileData = &fileData->next;
		else
			*pFileData = fileData->next;
	}
}

/*
=============
Hunk_ClearData
=============
*/
#line 1097
void Hunk_ClearData( void )
{
	unsigned char *low;
	unsigned char *high;
	unsigned int hash;

#line 1586 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1104 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	low = s_hunkData + hunk_low.permanent;
	high = s_hunkData + s_hunkTotal - hunk_high.permanent;
	for ( hash = 0; hash < FILE_HASH_SIZE; hash++ )
		Hunk_ClearDataFor( &com_fileDataHashTable[hash], low, high );
	Hunk_ClearDataFor( &com_hunkData, low, high );
}

enum XAssetType
{
	ASSET_TYPE_XMODEL = 3,
};

union XAssetHeader
{
	void *data;
};

struct AssetList
{
	int assetCount;
	int maxCount;
	XAssetHeader *assets;
};

/*
=============
Hunk_EnumDataFor
=============
*/
static void Hunk_EnumDataFor( fileData_s *fileData, int type, void ( *func )( XAssetHeader, void * ), void *inData )
{
	XAssetHeader header;

	for ( ; fileData; fileData = fileData->next )
	{
		if ( fileData->type == type )
		{
			switch ( fileData->type )
			{
			case 5:
				header.data = fileData->data;
				func( header, inData );
				break;
			}
		}
	}
}

/*
=============
DB_EnumXAssets_LoadObj
=============
*/
static void DB_EnumXAssets_LoadObj( XAssetType type, void ( *func )( XAssetHeader, void * ), void *inData );
static void Hunk_AddAsset( XAssetHeader asset, void *data );

/*
=============
DB_GetAllXAssetOfType_LoadObj
=============
*/
static int DB_GetAllXAssetOfType_LoadObj( XAssetType type, XAssetHeader *assets, int maxCount )
{
	AssetList assetList;

	assetList.assets = assets;
	assetList.assetCount = 0;
	assetList.maxCount = maxCount;
	DB_EnumXAssets_LoadObj( type, Hunk_AddAsset, &assetList );
	return assetList.assetCount;
}

/*
=============
DB_GetAllXAssetOfType
=============
*/
int DB_GetAllXAssetOfType( XAssetType type, XAssetHeader *assets, int maxCount )
{
	return DB_GetAllXAssetOfType_LoadObj( type, assets, maxCount );
}

static void DB_EnumXAssets_LoadObj( XAssetType type, void ( *func )( XAssetHeader, void * ), void *inData )
{
	unsigned int hash;
	int fileType;

	switch ( type )
	{
	case ASSET_TYPE_XMODEL:
		fileType = 5;
		break;
	default:
		return;
	}

	for ( hash = 0; hash < FILE_HASH_SIZE; hash++ )
		Hunk_EnumDataFor( com_fileDataHashTable[hash], fileType, func, inData );
}

/*
=============
Hunk_AddAsset
=============
*/
static void Hunk_AddAsset( XAssetHeader asset, void *data )
{
	AssetList *assetList;

#line 1698 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( data );
	assetList = (AssetList *)data;
#line 1702 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( assetList->assetCount < assetList->maxCount );
	assetList->assets[assetList->assetCount++] = asset;
}

/*
=============
DB_EnumXAssets
=============
*/
void DB_EnumXAssets( XAssetType type, void ( *func )( XAssetHeader, void * ), void *inData )
{
	DB_EnumXAssets_LoadObj( type, func, inData );
}
/*
=============
Hunk_SetMark
=============
*/
#line 1209
int Hunk_SetMark( void )
{
#line 1742 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1212
	Hunk_CheckTempMemoryHighClear();
	return hunk_high.permanent;
}

#line 1219
/*
=============
Hunk_ClearToMark
=============
*/
void Hunk_ClearToMark( int mark )
{
#line 1763 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1227
	Hunk_CheckTempMemoryHighClear();
	hunk_high.temp = mark;
	hunk_high.permanent = mark;
	Hunk_ClearData();
}

#line 1239
/*
=============
Hunk_SetMarkLow
=============
*/
int Hunk_SetMarkLow( void )
{
#line 1795 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1247
	Hunk_CheckTempMemoryClear();
	return hunk_low.permanent;
}

#line 1254
/*
=============
Hunk_ClearToMarkLow
=============
*/
void Hunk_ClearToMarkLow( int mark )
{
#line 1816 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1262
	Hunk_CheckTempMemoryClear();
	hunk_low.temp = mark;
	hunk_low.permanent = mark;
	Hunk_ClearData();
}

/*
=============
Hunk_Clear
=============
*/
void Hunk_Clear( void )
{
#line 1849
	assert( Sys_IsMainThread() );
	hunk_low.permanent = 0;
	hunk_low.temp = 0;
	hunk_high.permanent = 0;
	hunk_high.temp = 0;
	Hunk_ClearData();
}

#line 1301
/*
=============
Hunk_Used
=============
*/
int Hunk_Used( void )
{
#line 1879 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() || Sys_IsRenderThread() );
#line 1309 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	return hunk_low.permanent + hunk_high.permanent;
}

/*
=============
Hunk_AllocInternal
=============
*/
#line 1331
void *Hunk_AllocInternal( int size )
{
#line 1904 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1334
	return Hunk_AllocAlignInternal( size, 32 );
}

/*
=============
Hunk_AllocAlignInternal
=============
*/
#line 1362
void *Hunk_AllocAlignInternal( int size, int alignment )
{
	unsigned char *buf;

#line 1942 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1367
#line 1943 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( s_hunkData );
#line 1368

#line 1374
#line 1950 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( !(alignment & (alignment - 1)) );
#line 1375
#line 1951 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( alignment <= HUNK_MAX_ALIGNEMT );
#line 1376

#line 1392
	alignment--;

	Hunk_CheckTempMemoryHighClear();
	hunk_high.permanent = ( hunk_high.permanent + size + alignment ) & ~alignment;
	hunk_high.temp = hunk_high.permanent;
	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error( ERR_DROP, "Hunk_AllocAlign failed on %i bytes (total %i MB, low %i MB, high %i MB)", size,
			s_hunkTotal / ( 1024 * 1024 ), hunk_low.temp / ( 1024 * 1024 ), hunk_high.temp / ( 1024 * 1024 ) );
	}
	buf = s_hunkData + s_hunkTotal - hunk_high.permanent;
#line 1978 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( !(((psize_int)buf) & alignment) );
#line 1404
	memset( buf, 0, size );
	return buf;
}

#line 1416
/*
=============
Hunk_AllocateTempMemoryHighInternal
=============
*/
void *Hunk_AllocateTempMemoryHighInternal( int size )
{
	unsigned char *buf;

#line 2017 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1426 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
#line 2018 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( s_hunkData );
#line 1427 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"

#line 1438
	hunk_high.temp = ( hunk_high.temp + size + 15 ) & ~15;
	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error( ERR_DROP, "Hunk_AllocateTempMemoryHigh: failed on %i bytes (total %i MB, low %i MB, high %i MB)", size,
			s_hunkTotal / ( 1024 * 1024 ), hunk_low.temp / ( 1024 * 1024 ), hunk_high.temp / ( 1024 * 1024 ) );
	}
	buf = s_hunkData + s_hunkTotal - hunk_high.temp;
#line 2041 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( !(((psize_int)buf) & 15) );
#line 1446 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	return buf;
}

#line 1456
/*
=============
Hunk_ClearTempMemoryHigh
=============
*/
void Hunk_ClearTempMemoryHigh( void )
{
#line 2073 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1464 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	hunk_high.temp = hunk_high.permanent;
}

/*
=============
Hunk_AllocLowInternal
=============
*/
#line 1490
void *Hunk_AllocLowInternal( int size )
{
#line 2114 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1493
	return Hunk_AllocLowAlignInternal( size, 32 );
}

/*
=============
Hunk_AllocLowAlignInternal
=============
*/
#line 1521
void *Hunk_AllocLowAlignInternal( int size, int alignment )
{
	unsigned char *buf;

#line 2152 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1526
#line 2153 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( s_hunkData );
#line 1527

#line 1533
#line 2160 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( !(alignment & (alignment - 1)) );
#line 1534
#line 2161 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( alignment <= HUNK_MAX_ALIGNEMT );
#line 1535

#line 1550
	alignment--;

	Hunk_CheckTempMemoryClear();
	hunk_low.permanent = ( hunk_low.permanent + alignment ) & ~alignment;
	buf = s_hunkData + hunk_low.permanent;
#line 2177 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( !(((psize_int)buf) & alignment) );
#line 1556
	hunk_low.permanent += size;
	hunk_low.temp = hunk_low.permanent;
	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error( ERR_DROP, "Hunk_AllocLowAlign failed on %i bytes (total %i MB, low %i MB, high %i MB)", size,
			s_hunkTotal / ( 1024 * 1024 ), hunk_low.temp / ( 1024 * 1024 ), hunk_high.temp / ( 1024 * 1024 ) );
	}
	memset( buf, 0, size );
	return buf;
}

#line 1571
/*
=============
Hunk_ConvertTempToPermLowInternal
=============
*/
#line 1597
/*
=============
Hunk_AllocateTempMemoryInternal
=============
*/
void *Hunk_AllocateTempMemoryInternal( int size )
{
	void *buf;
	hunkHeader_t *hdr;
	int prevTemp;

#line 2230 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1609 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"

#line 1622
	if ( !s_hunkData )
		return Z_MallocInternal( size );

	assert( s_hunkData );
#line 1625
	size += sizeof( hunkHeader_t );
	prevTemp = hunk_low.temp;
	hunk_low.temp = ( hunk_low.temp + 15 ) & ~15;
	buf = s_hunkData + hunk_low.temp;
	hunk_low.temp += size;
	if ( hunk_low.temp + hunk_high.temp > s_hunkTotal )
	{
		Com_Error( ERR_DROP, "Hunk_AllocateTempMemory: failed on %i bytes (total %i MB, low %i MB, high %i MB), needs %i more hunk bytes", size,
			s_hunkTotal / ( 1024 * 1024 ), hunk_low.temp / ( 1024 * 1024 ), hunk_high.temp / ( 1024 * 1024 ),
			hunk_low.temp + hunk_high.temp - s_hunkTotal );
	}

	hdr = (hunkHeader_t *)buf;
	buf = (void *)( hdr + 1 );
#line 2270 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( !(((psize_int)buf) & 15) );
#line 1640 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	hdr->magic = HUNK_MAGIC;
	hdr->size = hunk_low.temp - prevTemp;
	return buf;
}

#line 1657
/*
=============
Hunk_ReallocateTempMemoryInternal
=============
*/
#line 1690
/*
=============
Hunk_FreeTempMemory
=============
*/
void Hunk_FreeTempMemory( void *buf )
{
	hunkHeader_t *hdr;

#line 2306 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1700

#line 1707
	if ( !s_hunkData )
	{
		Z_FreeInternal( buf );
		return;
	}

	assert( s_hunkData );
#line 2320 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( buf );
#line 1713 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	hdr = ( (hunkHeader_t *)buf ) - 1;
	if ( hdr->magic != HUNK_MAGIC )
		Com_Error( ERR_FATAL, "Hunk_FreeTempMemory: bad magic" );
	hdr->magic = HUNK_FREE_MAGIC;
#line 2329 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( hdr == (void *)( s_hunkData + ((hunk_low.temp - hdr->size + 15) & ~15) ) );
#line 1718
	hunk_low.temp -= hdr->size;
}

#line 1728
/*
=============
Hunk_ClearTempMemory
=============
*/
void Hunk_ClearTempMemory( void )
{
#line 2365 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 2366 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( s_hunkData );
	hunk_low.temp = hunk_low.permanent;
}

#line 1748
/*
=============
Hunk_CheckTempMemoryClear
=============
*/
void Hunk_CheckTempMemoryClear( void )
{
#line 2397 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1756
#line 2398 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( s_hunkData );
#line 1757
#line 2399 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( hunk_low.temp == hunk_low.permanent );
#line 1758
}


/*
=============
Hunk_CheckTempMemoryHighClear
=============
*/
void Hunk_CheckTempMemoryHighClear( void )
{
#line 2410 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1769
#line 2411 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( s_hunkData );
#line 1770
#line 2412 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( hunk_high.temp == hunk_high.permanent );
#line 1771
}

#line 1776
/*
=============
Hunk_HideTempMemory
=============
*/
int Hunk_HideTempMemory( void )
{
	int permanent;

#line 2427 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1786
	permanent = hunk_low.permanent;
	hunk_low.permanent = hunk_low.temp;
	return permanent;
}

#line 1794
/*
=============
Hunk_ShowTempMemory
=============
*/
void Hunk_ShowTempMemory( int permanent )
{
#line 2443 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1802
	Hunk_CheckTempMemoryClear();
	hunk_low.permanent = permanent;
}

#line 1809
/*
=============
Hunk_HideTempMemoryHigh
=============
*/
int Hunk_HideTempMemoryHigh( void )
{
	int permanent;

#line 2460 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1819
	permanent = hunk_high.permanent;
	hunk_high.permanent = hunk_high.temp;
	return permanent;
}

#line 1827
/*
=============
Hunk_ShowTempMemoryHigh
=============
*/
void Hunk_ShowTempMemoryHigh( int permanent )
{
#line 2476 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
	assert( Sys_IsMainThread() );
#line 1835
	Hunk_CheckTempMemoryHighClear();
	hunk_high.permanent = permanent;
}
/* Dead-code reconstruction (not original source).
   A sibling executable preserves these five debug-memory wrapper bodies.
   Original symbols corroborate their allocator interface; inclusion here is inferred. */
typedef unsigned int uint;
struct HunkUser
{
    HunkUser *current;
    HunkUser *next;
    int maxSize;
    int end;
    int pos;
    const char *name;
    bool fixed;
    bool tempMem;
    int type;
    unsigned char buf[1];
};


HunkUser *Hunk_UserCreate( int maxSize, const char *name, bool fixed, bool tempMem, int type );
void Hunk_UserDestroy( HunkUser *user );
void Hunk_UserReset( HunkUser *user );
void *Hunk_UserAlloc( HunkUser *user, int size, int alignment );


/*
=============
Hunk_InitDebugMemory
=============
*/
void Hunk_InitDebugMemory( void )
{
#line 2710 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assert( Sys_IsMainThread() );
    assert( !g_debugUser );
    g_debugUser = Hunk_UserCreate( 0x1000000, "Hunk_InitDebugMemory", false, false, 0 );
}

/*
=============
Hunk_ShutdownDebugMemory
=============
*/
void Hunk_ShutdownDebugMemory( void )
{
#line 2725
    assert( Sys_IsMainThread() );
    assert( g_debugUser );
    Hunk_UserDestroy( g_debugUser );
    g_debugUser = NULL;
}


/*
=============
Hunk_ResetDebugMem
=============
*/
void Hunk_ResetDebugMem( void )
{
#line 2741
    assert( Sys_IsMainThread() );
    assert( g_debugUser );
    Hunk_UserReset( g_debugUser );
}

/*
=============
Hunk_AllocDebugMem
=============
*/
void *Hunk_AllocDebugMem( int size, const char *name )
{
#line 2756
    assert( Sys_IsMainThread() );
    assert( g_debugUser );
    return Hunk_UserAlloc( g_debugUser, size, 4 );
}

#line 2763
/*
=============
Hunk_FreeDebugMem
=============
*/
void Hunk_FreeDebugMem( void *ptr )
{
#line 2771
    assert( Sys_IsMainThread() );
    assert( g_debugUser );
}

/*
=============
Hunk_UserCreate
=============
*/
HunkUser *Hunk_UserCreate( int maxSize, const char *name, bool fixed, bool tempMem, int type )
{
    HunkUser *user;
#line 2801 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assertWithInt( !(maxSize % (4*1024)), maxSize );
    user = (HunkUser *)Z_VirtualReserve( maxSize );
    Z_VirtualCommitInternal( user, offsetof( HunkUser, buf ) );
    user->end = (psize_int)user + maxSize;
    user->pos = (psize_int)user->buf;
#line 2815
    assertWithInt( !(user->pos & 31), user->pos );
    user->maxSize = maxSize;
    user->current = user;
    user->fixed = fixed;
    user->name = name;
    user->tempMem = tempMem;
    user->type = type;
    assert( !user->next );
    return user;
}

/*
=============
Hunk_UserAlloc
=============
*/
void *Hunk_UserAlloc( HunkUser *user, int size, int alignment )
{
    HunkUser *current;
    HunkUser *newCurrent;
    int alignedPos;
    int oldPos;
    int newPos;
    int pos;
#line 2840
    assert( user );
    assertMsg( static_cast< uint >( size ) <= user->maxSize - offsetof( HunkUser, buf ), va( "size: %d, maxSize: %d", size, user->maxSize - offsetof( HunkUser, buf ) ) );
    assert( !(alignment & (alignment - 1)) );
    assert( alignment <= HUNK_MAX_ALIGNEMT );
    alignment--;
    current = user->current;
    for ( ; ; current = newCurrent )
    {
        oldPos = current->pos;
        alignedPos = ( oldPos + alignment ) & ~alignment;
        newPos = alignedPos + size;
        if ( newPos <= current->end )
            break;
        if ( user->fixed )
            Com_Error( ERR_FATAL, "Hunk_UserAlloc: out of memory" );
        newCurrent = Hunk_UserCreate( user->maxSize, user->name, false, user->tempMem, user->type );
        user->current = newCurrent;
        current->next = newCurrent;
    }
    current->pos = newPos;
    pos = ( oldPos + 4095 ) & ~4095;
    if ( pos != ( ( newPos + 4095 ) & ~4095 ) )
    {
#line 2871
        assert( current->pos - pos > 0 );
        Z_VirtualCommitInternal( (void *)pos, current->pos - pos );
    }
    return (void *)alignedPos;
}

/*
=============
Hunk_UserAllocAlign
=============
*/
void *Hunk_UserAllocAlign( HunkUser *user, int size )
{
    return Hunk_UserAlloc( user, size, 1 );
}

/*
=============
Hunk_UserAllocAlignStrict
=============
*/
void *Hunk_UserAllocAlignStrict( HunkUser *user, int size )
{
    return Hunk_UserAlloc( user, size, 1 );
}

/*
=============
Hunk_UserSetPos
=============
*/
void Hunk_UserSetPos( HunkUser *user, void *pos )
{
#line 2958 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assert( user->fixed );
#line 2959 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assert( pos >= user->buf );
#line 2960 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_memory.cpp"
    assert( (psize_int)pos <= user->pos );
    user->pos = (psize_int)pos;
}

/*
=============
Hunk_UserReset
=============
*/
void Hunk_UserReset( HunkUser *user )
{
    int pos;
    if ( user->next )
    {
        Hunk_UserDestroy( user->next );
        user->current = user;
        user->next = NULL;
    }
    pos = ( (psize_int)user->buf + 4095 ) & ~4095;
    if ( pos != ( ( user->pos + 4095 ) & ~4095 ) )
    {
#line 2986
        assert( user->pos - pos > 0 );
        Z_VirtualDecommitInternal( (void *)pos, user->pos - pos );
    }
    user->pos = (psize_int)user->buf;
    memset( user->buf, 0, 4096 - offsetof( HunkUser, buf ) );
}

/*
=============
Hunk_UserDestroy
=============
*/
void Hunk_UserDestroy( HunkUser *user )
{
    HunkUser *current;
    HunkUser *next;
    for ( current = user->next; current; current = next )
    {
        next = current->next;
        Z_VirtualFreeInternal( current );
    }
    Z_VirtualFreeInternal( user );
}


/* Arena strings share the arena lifetime. */
char *Hunk_CopyString(HunkUser *user, const char *in)
{
	int length = (int)strlen(in) + 1;
	char *copy = (char *)Hunk_UserAlloc(user, length, 1);
	strcpy(copy, in);
	return copy;
}

#line 1275

int marker_com_memory;
