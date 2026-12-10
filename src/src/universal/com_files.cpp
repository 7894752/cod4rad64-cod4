#line 1 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "../../common/q_shared.h"
#include "../../common/con_channels.h"
#line 8
#include "assertive.h"
#include "com_memory.h"
#include "dvar.h"
#include "../../libs/zlib/unzip_layout.h"
int marker_com_files;
#define MAX_OSPATH				256
#define MAX_ZPATH				256
#define FS_MAX_FOUND_FILES			8192
#define FILE_LIST_HUNK_SIZE 0x20000
#define MAX_MAIN_FILE_HANDLES	49
#define MAX_STREAM_FILE_HANDLES	13
#define MAX_FILE_HANDLES		(1 + MAX_MAIN_FILE_HANDLES + MAX_STREAM_FILE_HANDLES + 1 + 1)
#define MAX_IWD_FILES			1024
#define MAXPRINTMSG				4096
#define PATH_SEP				'\\'
#include "../qcommon/com_fileAccess.h"
#line 26
#define UNZ_OK					0

typedef struct unz_s *unzFile;

extern "C" {
unzFile unzOpen( const char *path );
unzFile unzReOpen( const char *path, unzFile file );
int unzClose( unzFile file );
int unzGetGlobalInfo( unzFile file, unz_global_info *pglobal_info );
int unzGoToFirstFile( unzFile file );
int unzGoToNextFile( unzFile file );
int unzGetCurrentFileInfo( unzFile file, unz_file_info *pfile_info, char *szFileName, unsigned long fileNameBufferSize,
	void *extraField, unsigned long extraFieldBufferSize, char *szComment, unsigned long commentBufferSize );
int unzGetCurrentFileInfoPosition( unzFile file, unsigned long *pos );
int unzSetCurrentFileInfoPosition( unzFile file, unsigned long pos );
int unzOpenCurrentFile( unzFile file );
int unzReadCurrentFile( unzFile file, void *buf, unsigned len );
int unzCloseCurrentFile( unzFile file );
long unztell( unzFile file );
}

void Sys_Mkdir( const char *path );
bool Sys_IsMainThread( void );
const char *Sys_DefaultCDPath( void );
const char *Sys_DefaultHomePath( void );
const char *Sys_Cwd( void );
char **Sys_ListFiles( const char *directory, const char *extension, const char *filter, int *numfiles, int wantsubs );
void Sys_FreeFileList( char **list );
int Sys_DirectoryHasContents( const char *dir );
bool I_islower( int c );
char *I_strlwr( char *s );
bool Com_FilterPath( const char *filter, const char *name, int casesensitive );
void Com_Memset( void *dest, int val, int count );


enum FsThread
{
	FS_THREAD_MAIN = 0,
	FS_THREAD_STREAM = 1,
	FS_THREAD_DATABASE = 2,
	FS_THREAD_BACKEND = 3
};
struct fileInIwd_s
{
	unsigned long pos;
	char *name;
	fileInIwd_s *next;
};

struct iwd_t
{
	char iwdFilename[MAX_OSPATH];
	char iwdBasename[MAX_OSPATH];
	char iwdGamename[MAX_OSPATH];
	unzFile handle;
	volatile long hasOpenFile;
#line 81
	int numFiles;
	bool referenced;
	int hashSize;
	fileInIwd_s **hashTable;
	fileInIwd_s *buildBuffer;
};

struct directory_t
{
	char path[MAX_OSPATH];
	char gamedir[MAX_OSPATH];
};

struct searchpath_s
{
	searchpath_s *next;
	iwd_t *iwd;
	directory_t *dir;
	int bLocalized;
	int language;
};

union qfile_gus
{
	FILE *o;
	unzFile z;
};

struct qfile_us
{
	qfile_gus file;
	int iwdIsClone;
};

struct fileHandleData_t
{
	qfile_us handleFiles;
	int handleSync;
	int fileSize;
	int zipFilePos;
	iwd_t *zipFile;
	int streamed;
	char name[MAX_ZPATH];
};

char fs_gamedir[MAX_OSPATH];
static const dvar_s *fs_debug;
static const dvar_s *fs_copyfiles;
static const dvar_s *fs_cdpath;
static const dvar_s *fs_basepath;
static const dvar_s *fs_basegame;
const dvar_s *fs_gameDirVar;
const dvar_s *fs_ignoreLocalized;
static const dvar_s *fs_homepath;
static searchpath_s *fs_searchpaths = NULL;
static fileHandleData_t fsh[MAX_FILE_HANDLES];
static int fs_loadStack;
static int fs_iwdFileCount = 0;
int com_fileAccessed;
static const char *default_config;
static char lastValidBase[MAX_OSPATH];
static char lastValidGame[MAX_OSPATH];

void FS_ClearIwdReferences( void );

/*
=============
FS_Initialized
=============
*/
int FS_Initialized( void )
{
	return fs_searchpaths != NULL;
}

/* Dead-code reconstruction (not original source): FS_AllocMem. Allocates temporary filesystem buffer
   via Hunk_AllocateTempMemoryInternal; called by FS_ReadFile and retained standalone under /Gy-.
   The shipped binary contains an unreferenced copy of this function; its original name is not
   known. */
static void *FS_AllocMem( int bytes )
{
	return Hunk_AllocateTempMemoryInternal( bytes );
}

/* Dead-code reconstruction (not original source): FS_FreeMem. Releases temporary filesystem buffer via
   Hunk_FreeTempMemory; called by FS_FreeFile and retained standalone under /Gy-. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
static void FS_FreeMem( void *buf )
{
	Hunk_FreeTempMemory( buf );
}

/*
=============
FS_CheckFileSystemStarted
=============
*/
void FS_CheckFileSystemStarted( void )
{
	if ( !fs_searchpaths )
		Com_Error( ERR_FATAL, "Filesystem call made without initialization\n" );
}

/*
=============
FS_LoadStack
=============
*/
int FS_LoadStack( void )
{
	return fs_loadStack;
}

/*
=============
FS_UseSearchPath
=============
*/
int FS_UseSearchPath( const searchpath_s *pSearch )
{
	return !pSearch->bLocalized || !fs_ignoreLocalized->current.enabled;
}

/*
=============
FS_LanguageHasAssets
=============
*/
int FS_LanguageHasAssets( int iLanguage )
{
	searchpath_s *pSearch;

	for ( pSearch = fs_searchpaths; pSearch; pSearch = pSearch->next )
	{
		if ( pSearch->bLocalized && pSearch->language == iLanguage )
			return 1;
	}
	return 0;
}

/*
=============
FS_HashFileName
=============
*/
long FS_HashFileName( const char *fname, int hashSize )
{
	int i;
	long hash;
	int letter;

	hash = 0;
	i = 0;
	while ( fname[i] != '\0' )
	{
		letter = tolower( fname[i] );
		if ( letter == '.' )
			break;
		if ( letter == '\\' )
			letter = '/';
		hash += letter * (i + 119);
		i++;
	}
	hash = (hash ^ (hash >> 10) ^ (hash >> 20));
	hash &= (hashSize - 1);
	return hash;
}

/*
=============
FS_HandleForFile
=============
*/
#line 505
int FS_HandleForFile( FsThread thread )
{
	int i;
	int first;
	int count;

	switch ( thread )
	{
	case FS_THREAD_MAIN:
#line 850
		assert( Sys_IsMainThread() );
		first = 1;
		count = MAX_MAIN_FILE_HANDLES;
		break;
	case FS_THREAD_STREAM:
		first = 1 + MAX_MAIN_FILE_HANDLES;
		count = MAX_STREAM_FILE_HANDLES;
		break;
	case FS_THREAD_BACKEND:
		first = 1 + MAX_MAIN_FILE_HANDLES;
		count = MAX_STREAM_FILE_HANDLES;
		break;
	default:
#line 866
		vassert( thread == FS_THREAD_DATABASE, "%i, %i", thread, FS_THREAD_DATABASE );
		assert( Sys_IsMainThread() );
		first = 1 + MAX_MAIN_FILE_HANDLES + MAX_STREAM_FILE_HANDLES;
		count = 1;
		break;
	}
	for ( i = 0; i < count; i++ )
	{
		if ( !fsh[first + i].handleFiles.file.o )
			return first + i;
	}
#line 881
	assert( thread == FS_THREAD_MAIN );
	for ( i = 1; i < MAX_FILE_HANDLES; i++ )
		Com_Printf( CON_CHANNEL_FILES, "FILE %2i: '%s'\n", i, fsh[i].name );
	Com_Error( ERR_DROP, "FS_HandleForFile: none free" );
	return -1;
#line 531
}

#line 537
/*
=============
FS_FileForHandle
=============
*/
FILE *FS_FileForHandle( int f )
{
#line 898
	assertWithInt( f > 0 && f < MAX_FILE_HANDLES, f );
	assert( !fsh[f].zipFile );
	assert( fsh[f].handleFiles.file.o );
	return fsh[f].handleFiles.file.o;
#line 548
}

/*
=============
FS_filelength
=============
*/
#line 579
int FS_filelength( int f )
{
	int pos;
	int end;
	FILE *h;

#line 914 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
	assert( f );
#line 586 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
	FS_CheckFileSystemStarted();
	if ( fsh[f].zipFile )
		return fsh[f].handleFiles.file.z->cur_file_info.uncompressed_size;
	h = FS_FileForHandle( f );
	pos = ftell( h );
	fseek( h, 0, SEEK_END );
	end = ftell( h );
	fseek( h, pos, SEEK_SET );
	return end;
}

/*
=============
FS_ReplaceSeparators
=============
*/
void FS_ReplaceSeparators( char *path )
{
	char *src;
	char *dst;
	bool wasSep;

	wasSep = false;
	for ( src = path, dst = path; *src; src++ )
	{
		if ( *src == '/' || *src == '\\' )
		{
			if ( !wasSep )
			{
				wasSep = true;
				*dst++ = PATH_SEP;
			}
		}
		else
		{
			wasSep = false;
			*dst++ = *src;
		}
	}
	*dst = 0;
}

/*
=============
FS_BuildOSPathForThread
=============
*/
#line 656
static void FS_BuildOSPathForThread( const char *base, const char *game, const char *qpath, char ospath[], FsThread thread )
{
	int lenBase;
	int lenGame;
	int lenQPath;

#line 995
	assert( base );
	assert( qpath );
	assert( ospath );
	if ( !game || !game[0] )
		game = fs_gamedir;
	lenBase = strlen( base );
	lenGame = strlen( game );
	lenQPath = strlen( qpath );
	if ( lenBase + 1 + lenGame + 1 + lenQPath >= MAX_OSPATH )
	{
		if ( thread != FS_THREAD_MAIN )
		{
			*ospath = 0;
			return;
		}
		Com_Error( ERR_FATAL, "FS_BuildOSPath: os path length exceeded\n" );
	}
	memcpy( ospath, base, lenBase );
	ospath[lenBase] = '/';
	memcpy( ospath + lenBase + 1, game, lenGame );
	ospath[lenBase + 1 + lenGame] = '/';
	memcpy( ospath + lenBase + 1 + lenGame + 1, qpath, lenQPath + 1 );
	FS_ReplaceSeparators( ospath );
#line 685
}

/*
=============
FS_BuildOSPath
=============
*/
void FS_BuildOSPath( const char *base, const char *game, const char *qpath, char ospath[] )
{
	FS_BuildOSPathForThread( base, game, qpath, ospath, FS_THREAD_MAIN );
}

/*
=============
FS_CreatePath
=============
*/
int FS_CreatePath( char *OSPath )
{
	char *ofs;

	if ( strstr( OSPath, ".." ) || strstr( OSPath, "::" ) )
	{
		Com_PrintWarning( CON_CHANNEL_FILES, "WARNING: refusing to create relative path \"%s\"\n", OSPath );
		return 1;
	}
	for ( ofs = OSPath + 1; *ofs; ofs++ )
	{
		if ( *ofs == PATH_SEP )
		{
			*ofs = 0;
			Sys_Mkdir( OSPath );
			*ofs = PATH_SEP;
		}
	}
	return 0;
}

/*
=============
FS_FileExists
=============
*/
int FS_FileExists( const char *file )
{
	FILE *f;
	char testpath[MAX_OSPATH];

	FS_BuildOSPath( fs_homepath->current.string, fs_gamedir, file, testpath );
	f = fopen( testpath, "rb" );
	if ( f )
	{
		fclose( f );
		return 1;
	}
	return 0;
}

/*
=============
FS_CopyFile
=============
*/
void FS_CopyFile( char *fromOSPath, char *toOSPath )
{
	FILE *f;
	int len;
	long pos;
	byte *buf;

	f = fopen( fromOSPath, "rb" );
	if ( !f )
		return;
	pos = ftell( f );
	fseek( f, 0, SEEK_END );
	len = ftell( f );
	fseek( f, pos, SEEK_SET );
	buf = (byte *)malloc( len );
	if ( fread( buf, 1, len, f ) != len )
		Com_Error( ERR_FATAL, "Short read in FS_CopyFile()\n" );
	fclose( f );
	if ( FS_CreatePath( toOSPath ) )
	{
		free( buf );
		return;
	}
	f = fopen( toOSPath, "wb" );
	if ( !f )
	{
		free( buf );
		return;
	}
	if ( fwrite( buf, 1, len, f ) != len )
		Com_Error( ERR_FATAL, "Short write in FS_CopyFile()\n" );
	fclose( f );
	free( buf );
}

/*
=============
FS_Remove
=============
*/
void FS_Remove( const char *osPath )
{
	remove( osPath );
}

#line 795
/*
=============
FS_Rename
=============
*/
void FS_Rename( const char *from, const char *to )
{
	char from_ospath[MAX_OSPATH];
	char to_ospath[MAX_OSPATH];

	FS_CheckFileSystemStarted();
	FS_BuildOSPath( fs_homepath->current.string, fs_gamedir, from, from_ospath );
	FS_BuildOSPath( fs_homepath->current.string, fs_gamedir, to, to_ospath );
	if ( fs_debug->current.integer )
		Com_Printf( CON_CHANNEL_FILES, "FS_Rename: %s --> %s\n", from_ospath, to_ospath );
	if ( rename( from_ospath, to_ospath ) )
	{
		FS_Remove( to_ospath );
		if ( rename( from_ospath, to_ospath ) )
		{
			FS_CopyFile( from_ospath, to_ospath );
			FS_Remove( from_ospath );
		}
	}
}

/*
=============
FS_FCloseFile
=============
*/
void FS_FCloseFile( int h )
{
	FS_CheckFileSystemStarted();
#line 1221
	assert( !fsh[h].streamed );
	if ( fsh[h].zipFile )
	{
		unzCloseCurrentFile( fsh[h].handleFiles.file.z );
		if ( fsh[h].handleFiles.iwdIsClone )
		{
			unzClose( fsh[h].handleFiles.file.z );
		}
		else
		{
#line 1233
			assert( fsh[h].zipFile->hasOpenFile );
			fsh[h].zipFile->hasOpenFile = 0;
		}
		Com_Memset( &fsh[h], 0, sizeof( fsh[h] ) );
		return;
	}
	if ( h )
		fclose( FS_FileForHandle( h ) );
	Com_Memset( &fsh[h], 0, sizeof( fsh[h] ) );
#line 840
}

/*
=============
FS_FCloseLogFile
=============
*/
void FS_FCloseLogFile( int h )
{
	FS_FCloseFile( h );
}
#line 837


/*
=============
FS_GetHandleAndOpenFile
=============
*/
static int FS_GetHandleAndOpenFile( const char *filename, const char *ospath )
{
	FILE *fp;
	int f;

	fp = fopen( ospath, "wb" );
	if ( !fp )
		return 0;
	f = FS_HandleForFile( FS_THREAD_MAIN );
	fsh[f].zipFile = NULL;
	fsh[f].handleFiles.file.o = fp;
	I_strncpyz( fsh[f].name, filename, sizeof( fsh[f].name ) );
	fsh[f].handleSync = 0;
	return f;
}

/*
=============
FS_FOpenFileWrite
=============
*/
int FS_FOpenFileWrite( const char *filename )
{
	char ospath[MAX_OSPATH];

	FS_CheckFileSystemStarted();
	FS_BuildOSPath( fs_homepath->current.string, fs_gamedir, filename, ospath );
	if ( fs_debug->current.integer )
		Com_Printf( CON_CHANNEL_FILES, "FS_FOpenFileWrite: %s\n", ospath );
	if ( FS_CreatePath( ospath ) )
		return 0;
	return FS_GetHandleAndOpenFile( filename, ospath );
}

/*
=============
FS_FOpenTextFileWrite
=============
*/
int FS_FOpenTextFileWrite( const char *filename )
{
	char ospath[MAX_OSPATH];
	int f;

	FS_CheckFileSystemStarted();
	f = FS_HandleForFile( FS_THREAD_MAIN );
	fsh[f].zipFile = NULL;
	FS_BuildOSPath( fs_homepath->current.string, fs_gamedir, filename, ospath );
	if ( fs_debug->current.integer )
		Com_Printf( CON_CHANNEL_FILES, "FS_FOpenFileWrite: %s\n", ospath );
	if ( FS_CreatePath( ospath ) )
		return 0;
	fsh[f].handleFiles.file.o = fopen( ospath, "w+t" );
	I_strncpyz( fsh[f].name, filename, sizeof( fsh[f].name ) );
	fsh[f].handleSync = 0;
	if ( !fsh[f].handleFiles.file.o )
		f = 0;
	return f;
}

/*
=============
FS_FOpenFileAppend
=============
*/
int FS_FOpenFileAppend( const char *filename )
{
	char ospath[MAX_OSPATH];
	int f;

	FS_CheckFileSystemStarted();
	f = FS_HandleForFile( FS_THREAD_MAIN );
	fsh[f].zipFile = NULL;
	I_strncpyz( fsh[f].name, filename, sizeof( fsh[f].name ) );
	FS_BuildOSPath( fs_homepath->current.string, fs_gamedir, filename, ospath );
	if ( fs_debug->current.integer )
		Com_Printf( CON_CHANNEL_FILES, "FS_FOpenFileAppend: %s\n", ospath );
	if ( FS_CreatePath( ospath ) )
		return 0;
	fsh[f].handleFiles.file.o = fopen( ospath, "at" );
	fsh[f].handleSync = 0;
	if ( !fsh[f].handleFiles.file.o )
		f = 0;
	return f;
}

/*
=============
FS_FilenameCompare
=============
*/
int FS_FilenameCompare( const char *s1, const char *s2 )
{
	int c1;
	int c2;

	do
	{
		c1 = *s1++;
		c2 = *s2++;
		if ( I_islower( c1 ) )
			c1 -= ('a' - 'A');
		if ( I_islower( c2 ) )
			c2 -= ('a' - 'A');
		if ( c1 == '\\' || c1 == ':' )
			c1 = '/';
		if ( c2 == '\\' || c2 == ':' )
			c2 = '/';
		if ( c1 != c2 )
			return -1;
	} while ( c1 );
	return 0;
}

/*
=============
FS_FileCompare
=============
*/
int FS_FileCompare( const char *s1, const char *s2 )
{
	FILE *f1, *f2;
	unsigned int len1, len2, i;
	long pos;
	byte *b1, *b2, *p1, *p2;

	f1 = fopen( s1, "rb" );
	if ( !f1 )
		Com_Error( ERR_FATAL, "FS_FileCompare: %s does not exist\n", s1 );
	f2 = fopen( s2, "rb" );
	if ( !f2 )
	{
		fclose( f1 );
		return 0;
	}
	pos = ftell( f1 );
	fseek( f1, 0, SEEK_END );
	len1 = ftell( f1 );
	fseek( f1, pos, SEEK_SET );
	pos = ftell( f2 );
	fseek( f2, 0, SEEK_END );
	len2 = ftell( f2 );
	fseek( f2, pos, SEEK_SET );
	if ( len1 != len2 )
	{
		fclose( f1 );
		fclose( f2 );
		return 0;
	}
	b1 = (byte *)Z_MallocInternal( len1 );
	if ( fread( b1, 1, len1, f1 ) != len1 )
		Com_Error( ERR_FATAL, "Short read in FS_FileCompare()\n" );
	fclose( f1 );
	b2 = (byte *)Z_MallocInternal( len2 );
	if ( fread( b2, 1, len2, f2 ) != len2 )
		Com_Error( ERR_FATAL, "Short read in FS_FileCompare()\n" );
	fclose( f2 );
	p1 = b1;
	p2 = b2;
	for ( i = 0; i < len1; i++, p1++, p2++ )
	{
		if ( *p1 != *p2 )
		{
			free( b1 );
			free( b2 );
			return 0;
		}
	}
	free( b1 );
	free( b2 );
	return 1;
}

/*
=============
FS_ShiftedStrStr
=============
*/
/* Dead-code reconstruction (not original source): FS_ShiftedStrStr. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1021
const char *FS_ShiftedStrStr( const char *string, const char *substring, int shift )
{
	char buf[MAX_OSPATH];
	int i;

	for ( i = 0; substring[i]; i++ )
		buf[i] = substring[i] + shift;
	buf[i] = '\0';
	return strstr( string, buf );
}

/*
=============
FS_IsBackupSubStr
=============
*/
static bool FS_IsBackupSubStr( const char *filenameSubStr )
{
	if ( filenameSubStr[0] == '.' && filenameSubStr[1] == '.' )
		return true;
	if ( filenameSubStr[0] == ':' && filenameSubStr[1] == ':' )
		return true;
	return false;
}

/*
=============
FS_IsSeparator
=============
*/
inline bool FS_IsSeparator( char c )
{
	return c == '/' || c == '\\';
}

/*
=============
FS_SanitizeFilename
=============
*/
#line 1263
static bool FS_SanitizeFilename( const char *filename, char sanitizedName[], int sanitizedNameSize )
{
	int srcIndex;
	int dstIndex;

#line 1627 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
	assert( filename );
	assert( sanitizedName );
	assertWithInt( sanitizedNameSize > 0, sanitizedNameSize );

#line 1275
	for ( srcIndex = 0; FS_IsSeparator( filename[srcIndex] ); srcIndex++ )
		;
	dstIndex = 0;
	while ( filename[srcIndex] )
	{
		if ( FS_IsBackupSubStr( &filename[srcIndex] ) )
			return false;
		if ( filename[srcIndex] != '.' || (filename[srcIndex + 1] && !FS_IsSeparator( filename[srcIndex + 1] )) )
		{
			if ( dstIndex + 1 >= sanitizedNameSize )
			{
#line 1645 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
				assertMsg( dstIndex + 1 < sanitizedNameSize, va( "%i + 1 > %i", dstIndex, sanitizedNameSize ) );
				return false;
			}
			if ( !FS_IsSeparator( filename[srcIndex] ) )
				sanitizedName[dstIndex] = filename[srcIndex];
			else
			{
				sanitizedName[dstIndex] = '/';
				while ( FS_IsSeparator( filename[srcIndex + 1] ) )
					srcIndex++;
			}
			dstIndex++;
		}
		srcIndex++;
	}
	if ( dstIndex > srcIndex )
#line 1660 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
		Assert_MyHandler( __FILE__, __LINE__, 1, "dstIndex <= srcIndex\n\t%i, %i", dstIndex, srcIndex );
	sanitizedName[dstIndex] = '\0';
	return true;
}

/*
=============
FS_FilesAreLoadedGlobally
=============
*/
static bool FS_FilesAreLoadedGlobally( const char *filename )
{
	const char *extensions[8];
	int filenameLen;
	int extIndex;

	extensions[0] = ".hlsl";
	extensions[1] = ".txt";
	extensions[2] = ".cfg";
	extensions[3] = ".levelshots";
	extensions[4] = ".menu";
	extensions[5] = ".arena";
	extensions[6] = ".str";
	extensions[7] = "";
	filenameLen = strlen( filename );
	for ( extIndex = 0; *extensions[extIndex]; extIndex++ )
	{
		if ( !I_stricmp( &filename[filenameLen - strlen( extensions[extIndex] )], extensions[extIndex] ) )
			return true;
	}
	return false;
}

/*
=============
FS_FOpenFileReadForThread
=============
*/
#line 1344
static int FS_FOpenFileReadForThread( const char *filename, int *file, FsThread thread )
{
	bool unpure = false;
	searchpath_s *search;
	directory_t *dir;
	iwd_t *iwd;
	fileInIwd_s *iwdFile;
	long hash;
	FILE *filetemp;
	file_in_zip_read_info_s *ziptemp;
	unz_s *zfi;
	char netpath[MAX_OSPATH];
	char copypath[MAX_OSPATH];
	char sanitizedName[MAX_OSPATH];

	hash = 0;
#line 1719
	assert( filename );
	FS_CheckFileSystemStarted();
	if ( !FS_SanitizeFilename( filename, sanitizedName, sizeof( sanitizedName ) ) )
	{
		if ( file )
			*file = 0;
		return -1;
	}
	if ( !file )
	{
		for ( search = fs_searchpaths; search; search = search->next )
		{
			if ( !FS_UseSearchPath( search ) )
				continue;
			if ( search->iwd )
				hash = FS_HashFileName( sanitizedName, search->iwd->hashSize );
			if ( search->iwd && search->iwd->hashTable[hash] )
			{
				iwd = search->iwd;
				iwdFile = iwd->hashTable[hash];
				do
				{
					if ( !FS_FilenameCompare( iwdFile->name, sanitizedName ) )
						return 1;
					iwdFile = iwdFile->next;
				} while ( iwdFile );
			}
			else if ( search->dir )
			{
				dir = search->dir;
				FS_BuildOSPathForThread( dir->path, dir->gamedir, sanitizedName, netpath, thread );
				filetemp = fopen( netpath, "rb" );
				if ( filetemp )
				{
					fclose( filetemp );
					return 1;
				}
			}
		}
		return -1;
	}
	*file = FS_HandleForFile( thread );
	for ( search = fs_searchpaths; search; search = search->next )
	{
		if ( !FS_UseSearchPath( search ) )
			continue;
		iwd = search->iwd;
		if ( iwd )
			hash = FS_HashFileName( sanitizedName, iwd->hashSize );
		if ( iwd && iwd->hashTable[hash] )
		{
			iwdFile = iwd->hashTable[hash];
			do
			{
				if ( !FS_FilenameCompare( iwdFile->name, sanitizedName ) )
				{
					if ( !iwd->referenced && !FS_FilesAreLoadedGlobally( sanitizedName ) )
						iwd->referenced = true;
					long wasOpen = iwd->hasOpenFile;
					if ( !wasOpen )
						iwd->hasOpenFile = 1;
					if ( wasOpen == 1 )
					{
						fsh[*file].handleFiles.iwdIsClone = 1;
						fsh[*file].handleFiles.file.z = unzReOpen( iwd->iwdFilename, iwd->handle );
						if ( !fsh[*file].handleFiles.file.z )
						{
							if ( thread != FS_THREAD_MAIN )
							{
								FS_FCloseFile( *file );
								*file = 0;
								return -1;
							}
							Com_Error( ERR_FATAL, "Couldn't reopen %s", iwd->iwdFilename );
						}
					}
					else
					{
						fsh[*file].handleFiles.iwdIsClone = 0;
						fsh[*file].handleFiles.file.z = iwd->handle;
					}
					I_strncpyz( fsh[*file].name, sanitizedName, sizeof( fsh[*file].name ) );
					fsh[*file].zipFile = iwd;
					zfi = fsh[*file].handleFiles.file.z;
					filetemp = zfi->file;
					ziptemp = zfi->pfile_in_zip_read;
					unzSetCurrentFileInfoPosition( iwd->handle, iwdFile->pos );
					Com_Memcpy( zfi, iwd->handle, sizeof( unz_s ) );
					zfi->file = filetemp;
					zfi->pfile_in_zip_read = ziptemp;
					unzOpenCurrentFile( fsh[*file].handleFiles.file.z );
					fsh[*file].zipFilePos = iwdFile->pos;
					if ( fs_debug->current.integer && thread == FS_THREAD_MAIN )
						Com_Printf( CON_CHANNEL_FILES, "FS_FOpenFileRead: %s (found in '%s')\n", sanitizedName, iwd->iwdFilename );
					return zfi->cur_file_info.uncompressed_size;
				}
				iwdFile = iwdFile->next;
			} while ( iwdFile );
		}
		else if ( search->dir )
		{
			dir = search->dir;
			FS_BuildOSPathForThread( dir->path, dir->gamedir, sanitizedName, netpath, thread );
			fsh[*file].handleFiles.file.o = fopen( netpath, "rb" );
			if ( !fsh[*file].handleFiles.file.o )
				continue;
			I_strncpyz( fsh[*file].name, sanitizedName, sizeof( fsh[*file].name ) );
			fsh[*file].zipFile = NULL;
			if ( fs_debug->current.integer && thread == FS_THREAD_MAIN )
				Com_Printf( CON_CHANNEL_FILES, "FS_FOpenFileRead: %s (found in '%s/%s')\n", sanitizedName, dir->path, dir->gamedir );
			if ( fs_copyfiles->current.enabled && !I_stricmp( dir->path, fs_cdpath->current.string ) )
			{
				FS_BuildOSPathForThread( fs_basepath->current.string, dir->gamedir, sanitizedName, copypath, thread );
				FS_CopyFile( netpath, copypath );
			}
			return FS_filelength( *file );
		}
	}
	if ( fs_debug->current.integer && thread == FS_THREAD_MAIN )
		Com_Printf( CON_CHANNEL_FILES, "Can't find %s\n", filename );
	if ( unpure )
		Com_Error( ERR_DROP, "EXE_UNPURECLIENTDETECTED\n%s", filename );
	*file = 0;
	return -1;
#line 1473
}

/*
=============
FS_FOpenFileReadStream
=============
*/
int FS_FOpenFileReadStream( const char *filename, int *file )
{
	return FS_FOpenFileReadForThread( filename, file, FS_THREAD_STREAM );
}

/*
=============
FS_FOpenFileReadDatabase
=============
*/
int FS_FOpenFileReadDatabase( const char *filename, int *file )
{
	return FS_FOpenFileReadForThread( filename, file, FS_THREAD_DATABASE );
}
#line 1484


/*
=============
FS_FOpenFileRead
=============
*/
int FS_FOpenFileRead( const char *filename, int *file )
{
	com_fileAccessed = 1;
	return FS_FOpenFileReadForThread( filename, file, FS_THREAD_MAIN );
}

/*
=============
FS_FOpenFileReadCurrentThread
=============
*/
int FS_FOpenFileReadCurrentThread( const char *filename, int *file )
{
	if ( Sys_IsMainThread() )
		return FS_FOpenFileReadForThread( filename, file, FS_THREAD_MAIN );
	Com_PrintError( CON_CHANNEL_ERROR, "FS_FOpenFileReadCurrentThread for an unknown thread\n" );
	if ( file )
		*file = 0;
	return -1;
}
#line 1496


/*
=============
FS_TouchFile
=============
*/
int FS_TouchFile( const char *name )
{
	int f;

	FS_FOpenFileRead( name, &f );
	if ( !f )
		return 0;
	FS_FCloseFile( f );
	return 1;
}

/*
=============
FS_ShortOSFilePath
=============
*/
/* Dead-code reconstruction (not original source): FS_ShortOSFilePath. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1519
const char *FS_ShortOSFilePath( const char *filename )
{
	searchpath_s *search;
	directory_t *dir;
	FILE *fp;
	char ospath[MAX_OSPATH];

	for ( search = fs_searchpaths; search; search = search->next )
	{
		if ( !FS_UseSearchPath( search ) )
			continue;
		dir = search->dir;
		if ( dir )
		{
			FS_BuildOSPath( dir->path, dir->gamedir, filename, ospath );
			fp = fopen( ospath, "rb" );
			if ( fp )
			{
				fclose( fp );
				return va( "%s/%s", dir->gamedir, filename );
			}
		}
	}
	return NULL;
}

/*
=============
FS_Delete
=============
*/
#line 1725
int FS_Delete( const char *filename )
{
	char ospath[MAX_OSPATH];

	FS_CheckFileSystemStarted();
#line 2135
	assert( filename );
#line 1731
	if ( !filename[0] )
		return 0;
	FS_BuildOSPath( fs_homepath->current.string, fs_gamedir, filename, ospath );
	return remove( ospath ) != -1;
}

/*
=============
FS_MakeReadOnly
=============
*/
#line 1759
/* Dead-code reconstruction (not original source): FS_MakeReadOnly. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 1759
int FS_MakeReadOnly( const char *filename, int readOnly )
{
	char ospath[MAX_OSPATH];
	DWORD oldAttributes;
	DWORD newAttributes;

	FS_CheckFileSystemStarted();
#line 2171
	assert( filename && filename[0] );
#line 1767
	FS_BuildOSPath( fs_homepath->current.string, fs_gamedir, filename, ospath );
	oldAttributes = GetFileAttributesA( ospath );
	if ( !readOnly )
		newAttributes = oldAttributes & ~FILE_ATTRIBUTE_READONLY;
	else
		newAttributes = oldAttributes | FILE_ATTRIBUTE_READONLY;
	if ( newAttributes == oldAttributes )
		return 0;
	SetFileAttributesA( ospath, newAttributes );
	return 1;
}

/*
=============
FS_Read
=============
*/
int FS_Read( void *buffer, int len, int f )
{
	int block;
	int remaining;
	int read;
	byte *buf;
	int tries;
	FILE *file;

	FS_CheckFileSystemStarted();
	if ( !f )
		return 0;
	if ( fsh[f].zipFile )
		return unzReadCurrentFile( fsh[f].handleFiles.file.z, buffer, len );
	file = FS_FileForHandle( f );
	buf = (byte *)buffer;
	remaining = len;
	tries = 0;
	while ( remaining )
	{
		block = remaining;
		read = fread( buf, 1, block, file );
		if ( read == 0 )
		{
			if ( !tries )
				tries = 1;
			else
				return len - remaining;
		}
		if ( read == -1 )
		{
			if ( f >= 1 + MAX_MAIN_FILE_HANDLES && f < 1 + MAX_MAIN_FILE_HANDLES + MAX_STREAM_FILE_HANDLES )
				return -1;
			Com_Error( ERR_FATAL, "FS_Read: -1 bytes read" );
		}
		remaining -= read;
		buf += read;
	}
	return len;
}

/*
=============
FS_Write
=============
*/
int FS_Write( const void *buffer, int len, int h )
{
	int block;
	int remaining;
	int written;
	byte *buf;
	int tries;
	FILE *f;

	FS_CheckFileSystemStarted();
	if ( !h )
		return 0;
	f = FS_FileForHandle( h );
	buf = (byte *)buffer;
	remaining = len;
	tries = 0;
	while ( remaining )
	{
		block = remaining;
		written = fwrite( buf, 1, block, f );
		if ( written == 0 )
		{
			if ( !tries )
				tries = 1;
			else
				return 0;
		}
		if ( written == -1 )
			return 0;
		remaining -= written;
		buf += written;
	}
	if ( fsh[h].handleSync )
		fflush( f );
	return len;
}

/* Dead-code reconstruction (not original source): FS_WriteLog. Forwards log writes directly to
   FS_Write. The shipped binary contains an unreferenced copy of this function; its original name is
   not known. */
int FS_WriteLog( const void *buffer, int len, int h )
{
	return FS_Write( buffer, len, h );
}

/*
=============
FS_Printf
=============
*/
void FS_Printf( int h, const char *fmt, ... )
{
	va_list argptr;
	char msg[MAXPRINTMSG];

	va_start( argptr, fmt );
	_vsnprintf( msg, sizeof( msg ), fmt, argptr );
	va_end( argptr );
	FS_Write( msg, strlen( msg ), h );
}

/*
=============
FS_Seek
=============
*/
#line 1964
int FS_Seek( int f, long offset, int origin )
{
	int iZipPos;
	int iZipOffset;
	FILE *file;

	FS_CheckFileSystemStarted();
#line 2555
	assert( !fsh[f].streamed );
#line 1972
	if ( fsh[f].zipFile )
	{
		if ( !offset && origin == FS_SEEK_SET )
		{
			unzSetCurrentFileInfoPosition( fsh[f].handleFiles.file.z, fsh[f].zipFilePos );
			return unzOpenCurrentFile( fsh[f].handleFiles.file.z );
		}
		if ( !offset && origin == FS_SEEK_CUR )
			return 0;
		iZipPos = unztell( fsh[f].handleFiles.file.z );

		if ( origin == FS_SEEK_CUR )
		{
#line 2576
			assert( offset != 0 );
			if ( offset < 0 )
			{
				unzSetCurrentFileInfoPosition( fsh[f].handleFiles.file.z, fsh[f].zipFilePos );
				unzOpenCurrentFile( fsh[f].handleFiles.file.z );
				iZipOffset = offset + iZipPos;
			}
			else
			{
				iZipOffset = offset;
			}
		}
		else if ( origin == FS_SEEK_END )
		{
			if ( offset + FS_filelength( f ) < iZipPos )
			{
				unzSetCurrentFileInfoPosition( fsh[f].handleFiles.file.z, fsh[f].zipFilePos );
				unzOpenCurrentFile( fsh[f].handleFiles.file.z );
				iZipOffset = offset + FS_filelength( f );
			}
			else
			{
				iZipOffset = offset - iZipPos + FS_filelength( f );
			}
		}
		else if ( origin == FS_SEEK_SET )
		{
			if ( offset < iZipPos )
			{
				unzSetCurrentFileInfoPosition( fsh[f].handleFiles.file.z, fsh[f].zipFilePos );
				unzOpenCurrentFile( fsh[f].handleFiles.file.z );
				iZipOffset = offset;
			}
			else
			{
				iZipOffset = offset - iZipPos;
			}
		}

		else
		{
#line 2620
			assertFail( va( "Bad origin %i in FS_Seek", origin ) );
			return -1;
		}
		return unzReadCurrentFile( fsh[f].handleFiles.file.z, NULL, iZipOffset ) ? 0 : -1;
	}
	file = FS_FileForHandle( f );
	return FileWrapper_Seek( file, offset, origin );
}

extern "C" int FS_ReadFile( const char *qpath, void **buffer )
{
	int h;
	byte *buf;
	int len;

	FS_CheckFileSystemStarted();
	if ( !qpath || !qpath[0] )
		Com_Error( ERR_FATAL, "FS_ReadFile with empty name\n" );
	buf = NULL;
	len = FS_FOpenFileRead( qpath, &h );
	if ( !h )
	{
		if ( buffer )
			*buffer = NULL;
		return -1;
	}
	if ( !buffer )
	{
		FS_FCloseFile( h );
		return len;
	}
	fs_loadStack++;
	buf = (byte *)FS_AllocMem( len + 1 );
	*buffer = buf;
	FS_Read( buf, len, h );
	buf[len] = 0;
	FS_FCloseFile( h );
	return len;
}

/*
=============
FS_ResetFiles
=============
*/
void FS_ResetFiles( void )
{
	fs_loadStack = 0;
}

#line 2157
extern "C" void FS_FreeFile( void *buffer )
{
	FS_CheckFileSystemStarted();
#line 2748 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
	assert( buffer );
#line 2161 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
	fs_loadStack--;
	FS_FreeMem( buffer );
}

/*
=============
FS_WriteFile
=============
*/
#line 2766
int FS_WriteFile( const char *qpath, const void *buffer, int size )
{
	int f;
	int actualSize;

	FS_CheckFileSystemStarted();
	assert( qpath );
	assert( buffer );
	f = FS_FOpenFileWrite( qpath );
	if ( !f )
	{
		Com_Printf( CON_CHANNEL_FILES, "Failed to open %s\n", qpath );
		return 0;
	}
	actualSize = FS_Write( buffer, size, f );
	FS_FCloseFile( f );
	if ( actualSize == size )
		return 1;
	FS_Delete( qpath );
	return 0;
}

/*
=============
FS_GetFileOsPath
=============
*/
#line 2214
int FS_GetFileOsPath( const char *filename, char *ospath )
{
	searchpath_s *search;
	FILE *fp;
	char sanitizedName[MAX_OSPATH];

#line 2808
	assert( filename );
	assert( ospath );
#line 2222
	if ( !FS_SanitizeFilename( filename, sanitizedName, sizeof( sanitizedName ) ) )
		return -1;
	for ( search = fs_searchpaths; search; search = search->next )
	{
		if ( FS_UseSearchPath( search ) && !search->iwd )
		{
			FS_BuildOSPath( search->dir->path, search->dir->gamedir, sanitizedName, ospath );
			fp = fopen( ospath, "rb" );
			if ( fp )
			{
				fclose( fp );
				return 0;
			}
		}
	}
	return -1;
}

/*
=============
FS_OpenFileOverwrite
=============
*/
#line 2841
int FS_OpenFileOverwrite( const char *qpath )
{
	char ospath[MAX_OSPATH];
	DWORD attributes;

	FS_CheckFileSystemStarted();
	assert( qpath );
	if ( FS_GetFileOsPath( qpath, ospath ) < 0 )
	{
		Com_Error( ERR_DROP, "FS_FOpenFileOverWrite: Failed to open %s for writing.  It either does not exist or is in a iwd file.", qpath );
		return 0;
	}
	if ( fs_debug->current.integer )
		Com_Printf( CON_CHANNEL_FILES, "FS_FOpenFileOverWrite: %s\n", ospath );
	attributes = GetFileAttributesA( ospath );
	if ( (attributes & ~FILE_ATTRIBUTE_READONLY) != attributes )
		SetFileAttributesA( ospath, attributes & ~FILE_ATTRIBUTE_READONLY );
	return FS_GetHandleAndOpenFile( qpath, ospath );
}

/*
=============
FS_LoadZipFile
=============
*/
iwd_t *FS_LoadZipFile( char *zipfile, const char *basename )
{
	fileInIwd_s *buildBuffer;
	iwd_t *pack;
	unzFile uf;
	int err;
	unz_global_info gi;
	char filename_inzip[MAX_ZPATH];
	unz_file_info file_info;
	unsigned int i;
	unsigned int len;
	long hash;
	int fs_numHeaderLongs;
	int *fs_headerLongs;
	char *namePtr;

	fs_numHeaderLongs = 0;
	uf = unzOpen( zipfile );
	err = unzGetGlobalInfo( uf, &gi );
	if ( err != UNZ_OK )
		return NULL;
	fs_iwdFileCount += gi.number_entry;
	len = 0;
	unzGoToFirstFile( uf );
	for ( i = 0; i < gi.number_entry; i++ )
	{
		err = unzGetCurrentFileInfo( uf, &file_info, filename_inzip, sizeof( filename_inzip ), NULL, 0, NULL, 0 );
		if ( err != UNZ_OK )
			break;
		len += strlen( filename_inzip ) + 1;
		unzGoToNextFile( uf );
	}
	buildBuffer = (fileInIwd_s *)Z_MallocInternal( ( gi.number_entry * sizeof( fileInIwd_s ) ) + len );
	namePtr = ((char *)buildBuffer) + gi.number_entry * sizeof( fileInIwd_s );
	fs_headerLongs = (int *)Z_MallocInternal( gi.number_entry * sizeof( int ) );
	for ( i = 1; i <= MAX_IWD_FILES; i <<= 1 )
	{
		if ( i > gi.number_entry )
			break;
	}
	pack = (iwd_t *)Z_MallocInternal( sizeof( iwd_t ) + i * sizeof( fileInIwd_s * ) );
	pack->hashSize = i;
	pack->hashTable = (fileInIwd_s **)( ((char *)pack) + sizeof( iwd_t ) );
	for ( i = 0; i < pack->hashSize; i++ )
		pack->hashTable[i] = NULL;
	I_strncpyz( pack->iwdFilename, zipfile, sizeof( pack->iwdFilename ) );
	I_strncpyz( pack->iwdBasename, basename, sizeof( pack->iwdBasename ) );
	if ( strlen( pack->iwdBasename ) > 4 && !I_stricmp( pack->iwdBasename + strlen( pack->iwdBasename ) - 4, ".iwd" ) )
		pack->iwdBasename[strlen( pack->iwdBasename ) - 4] = 0;
	pack->handle = uf;
	pack->numFiles = gi.number_entry;
	pack->hasOpenFile = 0;
	unzGoToFirstFile( uf );
	for ( i = 0; i < gi.number_entry; i++ )
	{
		err = unzGetCurrentFileInfo( uf, &file_info, filename_inzip, sizeof( filename_inzip ), NULL, 0, NULL, 0 );
		if ( err != UNZ_OK )
			break;
		if ( file_info.uncompressed_size > 0 )
			fs_headerLongs[fs_numHeaderLongs++] = LittleLong( file_info.crc );
		I_strlwr( filename_inzip );
		hash = FS_HashFileName( filename_inzip, pack->hashSize );
		buildBuffer[i].name = namePtr;
		strcpy( buildBuffer[i].name, filename_inzip );
		namePtr += strlen( filename_inzip ) + 1;
		unzGetCurrentFileInfoPosition( uf, &buildBuffer[i].pos );
		buildBuffer[i].next = pack->hashTable[hash];
		pack->hashTable[hash] = &buildBuffer[i];
		unzGoToNextFile( uf );
	}
	Z_FreeInternal( fs_headerLongs );
	pack->buildBuffer = buildBuffer;
	return pack;
}

/*
=============
FS_ReturnPath
=============
*/
static int FS_ReturnPath( const char *zname, char *zpath, int *depth )
{
	int len;
	int at;
	int newdep;

	newdep = 0;
	zpath[0] = 0;
	len = 0;
	at = 0;
	while ( zname[at] != 0 )
	{
		if ( zname[at] == '/' || zname[at] == '\\' )
		{
			len = at;
			newdep++;
		}
		at++;
	}
	strcpy( zpath, zname );
	zpath[len] = 0;
	if ( len + 1 == at )
		newdep--;
	*depth = newdep;
	return len;
}

/*
=============
FS_AddFileToList
=============
*/
static int FS_AddFileToList( HunkUser *user, const char *name, const char *list[FS_MAX_FOUND_FILES], int nfiles )
{
	int i;

	if ( nfiles == FS_MAX_FOUND_FILES - 1 )
		return nfiles;
	for ( i = 0; i < nfiles; i++ )
	{
		if ( !I_stricmp( name, list[i] ) )
			return nfiles;
	}
	list[nfiles] = Hunk_CopyString( user, name );
	nfiles++;
	return nfiles;
}

enum FsLocationMask
{
	FS_LOC_MAIN = 1,
	FS_LOC_DEV = 2,
	FS_LOC_TEMP = 4,
	FS_LOC_RAW = 8,
	FS_LOC_RAW_SHARED = 16,
	FS_LOC_DEVRAW = 32,
	FS_LOC_ALL = FS_LOC_MAIN | FS_LOC_DEV | FS_LOC_TEMP | FS_LOC_RAW | FS_LOC_RAW_SHARED | FS_LOC_DEVRAW
};

/*
=============
FS_ListFilteredFiles
=============
*/
#line 2520
const char **FS_ListFilteredFiles( searchpath_s *searchPath, const char *path, const char *extension, const char *filter, int behavior, int *numfiles, int allocTrackType )
{
	int nfiles;
	searchpath_s *search;
	int i;
	int pathLength;
	int extensionLength;
	int length;
	int pathDepth;
	int temp;
	iwd_t *iwd;
	fileInIwd_s *buildBuffer;
	char zpath[MAX_ZPATH];
	char sanitizedPath[MAX_OSPATH];
	bool isDirSearch;

	FS_CheckFileSystemStarted();
	if ( !path )
	{
		*numfiles = 0;
		return NULL;
	}
	if ( !extension )
		extension = "";
	if ( !FS_SanitizeFilename( path, sanitizedPath, sizeof( sanitizedPath ) ) )
	{
		*numfiles = 0;
		return NULL;
	}
	isDirSearch = I_stricmp( extension, "/" ) == 0;
	pathLength = strlen( sanitizedPath );
	if ( pathLength && (sanitizedPath[pathLength - 1] == '\\' || sanitizedPath[pathLength - 1] == '/') )
		pathLength--;
	extensionLength = strlen( extension );
	nfiles = 0;
	FS_ReturnPath( sanitizedPath, zpath, &pathDepth );
	if ( sanitizedPath[0] )
		pathDepth++;
	HunkUser *user = Hunk_UserCreate( FILE_LIST_HUNK_SIZE, "FS_ListFilteredFiles", false, false, TRACK_MISC_SWAP );
	const char **list = (const char **)Hunk_UserAlloc( user, ( FS_MAX_FOUND_FILES + 1 ) * sizeof( *list ), 4 );
	*list++ = (const char *)user;
	for ( search = searchPath; search; search = search->next )
	{
		if ( !FS_UseSearchPath( search ) )
			continue;
		if ( search->iwd )
		{
			char *name;
			int zpathLen;
			int depth;

			iwd = search->iwd;
			buildBuffer = iwd->buildBuffer;
			for ( i = 0; i < iwd->numFiles; i++ )
			{
				name = buildBuffer[i].name;
				if ( filter )
				{
					if ( !Com_FilterPath( filter, name, 0 ) )
						continue;
					nfiles = FS_AddFileToList( user, name, list, nfiles );
				}
				else
				{
					zpathLen = FS_ReturnPath( name, zpath, &depth );
					if ( depth != pathDepth || pathLength > zpathLen || (pathLength > 0 && name[pathLength] != '/') || I_strnicmp( name, sanitizedPath, pathLength ) )
						continue;
					if ( isDirSearch )
					{
#line 3190 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
						sanityCheck( extensionLength == 1 );
						sanityCheck( extension[0] == '/' && extension[1] == '\0' );
						if ( name[strlen( name ) - 1] != '/' )
							continue;
					}
					else if ( extensionLength )
					{
						length = I_strlen( name );
						if ( length <= extensionLength )
							continue;
						if ( name[length - extensionLength - 1] != '.' )
							continue;
						if ( I_stricmp( name + length - extensionLength, extension ) )
							continue;
					}
					temp = pathLength;
					if ( pathLength )
						temp++;
					if ( isDirSearch )
					{
						char dirName[MAX_QPATH];
						strcpy( dirName, &name[temp] );
						dirName[strlen( dirName ) - 1] = 0;
						nfiles = FS_AddFileToList( user, dirName, list, nfiles );
					}
					else
					{
						nfiles = FS_AddFileToList( user, &name[temp], list, nfiles );
					}
				}
			}
		}
		else if ( search->dir )
		{
			char *name;
			char netpath[MAX_OSPATH];
			int numSysFiles;
			char **sysFiles;

			FS_BuildOSPath( search->dir->path, search->dir->gamedir, sanitizedPath, netpath );
			sysFiles = Sys_ListFiles( netpath, extension, filter, &numSysFiles, isDirSearch );
			for ( i = 0; i < numSysFiles; i++ )
			{
				name = sysFiles[i];
				nfiles = FS_AddFileToList( user, name, list, nfiles );
			}
			Sys_FreeFileList( sysFiles );
		}
	}
	*numfiles = nfiles;
	if ( !nfiles )
	{
		Hunk_UserDestroy( user );
		return NULL;
	}
	list[nfiles] = NULL;
	return list;
}

extern "C" const char **FS_ListFiles( const char *path, const char *extension, int behavior, int *numfiles, int allocTrackType )
{
	return FS_ListFilteredFiles( fs_searchpaths, path, extension, NULL, behavior, numfiles, allocTrackType );
}

/*
=============
FS_CheckLocation
=============
*/
static bool FS_CheckLocation( const char *path, int location )
{
	if ( location == FS_LOC_ALL )
		return true;
	if ( (location & FS_LOC_MAIN) && !I_strncmp( path, "main", 4 ) )
		return true;
	if ( (location & FS_LOC_DEV) && !I_strncmp( path, "dev", 3 ) )
		return true;
	if ( (location & FS_LOC_TEMP) && !I_strncmp( path, "temp", 4 ) )
		return true;
	if ( (location & FS_LOC_RAW) && !I_strncmp( path, "raw", 3 ) )
		return true;
	if ( (location & FS_LOC_RAW_SHARED) && !I_strncmp( path, "raw_shared", 10 ) )
		return true;
	if ( (location & FS_LOC_DEVRAW) && !I_strncmp( path, "devraw", 6 ) )
		return true;
	return false;
}

#line 2743
extern "C" const char **FS_ListFilteredFilesInLocation( const char *path, const char *extension, const char *filter, int behavior, int *numfiles, int location, int allocTrackType )
{
	searchpath_s *search;
	searchpath_s *lastSearch;
	searchpath_s *firstSearch;
	const char *pathDir;
	const char **fileList;
	HunkUser *user;

	user = Hunk_UserCreate( FILE_LIST_HUNK_SIZE, "FS_ListFilteredFilesInLocation", false, false, TRACK_MISC_SWAP );

	firstSearch = NULL;
	lastSearch = NULL;
	for ( search = fs_searchpaths; search; search = search->next )
	{
		if ( search->dir )
			pathDir = search->dir->gamedir;
		else if ( search->iwd )
			pathDir = search->iwd->iwdGamename;
		else
			pathDir = NULL;
#line 3359 "C:\\trees\\cod3\\cod3src\\src\\universal\\com_files.cpp"
		assert( pathDir );
		if ( FS_CheckLocation( pathDir, location ) )
		{
			if ( firstSearch )
			{
				lastSearch->next = (searchpath_s *)Hunk_UserAlloc( user, sizeof( searchpath_s ), 4 );
				lastSearch = lastSearch->next;
			}
			else
			{
				firstSearch = (searchpath_s *)Hunk_UserAlloc( user, sizeof( searchpath_s ), 4 );
				lastSearch = firstSearch;
			}
			lastSearch->next = NULL;
			lastSearch->dir = search->dir;
			lastSearch->language = search->language;
			lastSearch->bLocalized = search->bLocalized;
			lastSearch->iwd = search->iwd;
		}
	}
	fileList = FS_ListFilteredFiles( firstSearch, path, extension, filter, behavior, numfiles, allocTrackType );
	Hunk_UserDestroy( user );
	return fileList;
}

extern "C" void FS_FreeFileList( const char **list, int allocTrackType )
{
	if ( list )
		Hunk_UserDestroy( (HunkUser *)list[-1] );
}

/*
=============
FS_GetFileList
=============
*/
int FS_GetFileList( const char *path, const char *extension, int behavior, char *listbuf, int bufsize )
{
	int nFiles;
	int i;
	int nTotal;
	int nLen;
	const char **pFiles;

	*listbuf = 0;
	nFiles = 0;
	nTotal = 0;
	pFiles = FS_ListFilteredFiles( fs_searchpaths, path, extension, NULL, behavior, &nFiles, TRACK_MISC_SWAP );
	for ( i = 0; i < nFiles; i++ )
	{
		nLen = strlen( pFiles[i] ) + 1;
		if ( nTotal + nLen + 1 >= bufsize )
		{
			nFiles = i;
			break;
		}
		strcpy( listbuf, pFiles[i] );
		listbuf += nLen;
		nTotal += nLen;
	}
	FS_FreeFileList( pFiles, TRACK_MISC_SWAP );
	return nFiles;
}


/*
=============
FS_ConvertPath
=============
*/
void FS_ConvertPath( char *s )
{
	while ( *s )
	{
		if ( *s == '\\' || *s == ':' )
			*s = '/';
		s++;
	}
}

/*
=============
FS_PathCmp
=============
*/
int FS_PathCmp( const char *s1, const char *s2 )
{
	int c1;
	int c2;

	do
	{
		c1 = *s1++;
		c2 = *s2++;
		if ( I_islower( c1 ) )
			c1 -= ('a' - 'A');
		if ( I_islower( c2 ) )
			c2 -= ('a' - 'A');
		if ( c1 == '\\' || c1 == ':' )
			c1 = '/';
		if ( c2 == '\\' || c2 == ':' )
			c2 = '/';
		if ( c1 < c2 )
			return -1;
		if ( c1 > c2 )
			return 1;
	} while ( c1 );
	return 0;
}

/*
=============
FS_SortFileList
=============
*/
void FS_SortFileList( const char **filelist, int numfiles )
{
	int i;
	int j;
	int k;
	int numsortedfiles;
	const char **sortedlist;

	sortedlist = (const char **)Z_MallocInternal( ( numfiles + 1 ) * sizeof( *sortedlist ) );
	sortedlist[0] = NULL;
	numsortedfiles = 0;
	for ( i = 0; i < numfiles; i++ )
	{
		for ( j = 0; j < numsortedfiles; j++ )
		{
			if ( FS_PathCmp( filelist[i], sortedlist[j] ) < 0 )
				break;
		}
		for ( k = numsortedfiles; k > j; k-- )
			sortedlist[k] = sortedlist[k - 1];
		sortedlist[j] = filelist[i];
		numsortedfiles++;
	}
	Com_Memcpy( filelist, sortedlist, numfiles * sizeof( *filelist ) );
	Z_FreeInternal( sortedlist );
}

/*
=============
FS_DisplayPath
=============
*/
void FS_DisplayPath( int bLanguageCull )
{
	searchpath_s *s;
	int i;

	if ( fs_ignoreLocalized->current.enabled )
		Com_Printf( CON_CHANNEL_FILES, "    localized assets are being ignored\n" );
	Com_Printf( CON_CHANNEL_FILES, "Current search path:\n" );
	for ( s = fs_searchpaths; s; s = s->next )
	{
		if ( bLanguageCull && !FS_UseSearchPath( s ) )
			continue;
		if ( s->iwd )
			Com_Printf( CON_CHANNEL_FILES, "%s (%i files)\n", s->iwd->iwdFilename, s->iwd->numFiles );
		else
			Com_Printf( CON_CHANNEL_FILES, "%s/%s\n", s->dir->path, s->dir->gamedir );
	}
	Com_Printf( CON_CHANNEL_FILES, "\nFile Handles:\n" );
	for ( i = 1; i < MAX_FILE_HANDLES; i++ )
	{
		if ( fsh[i].handleFiles.file.o )
			Com_Printf( CON_CHANNEL_FILES, "handle %i: %s\n", i, fsh[i].name );
	}
}

/*
=============
FS_FullPath_f
=============
*/
/* Dead-code reconstruction (not original source): FS_FullPath_f. This filesystem command displays all
   search paths for the tool. The shipped binary contains an unreferenced copy of this function; its
   original name is not known. */
#line 3537
void FS_FullPath_f( void )
{
	FS_DisplayPath( 0 );
}

/*
=============
FS_Path_f
=============
*/
/* Dead-code reconstruction (not original source): FS_Path_f. This filesystem command displays all
   search paths for the tool. The shipped binary contains an unreferenced copy of this function; its
   original name is not known. */
#line 3547
void FS_Path_f( void )
{
	FS_DisplayPath( 0 );
}

/*
=============
IwdFileLanguage
=============
*/
static const char *IwdFileLanguage( const char *iwdFileName )
{
	enum { IWD_LANGUAGE_NAME_CAPACITY = 64 };
	static char languageName[2][IWD_LANGUAGE_NAME_CAPACITY];
	static int languageIndex;
	int i;

	languageIndex ^= 1;
	if ( strlen( iwdFileName ) < 10 )
	{
		languageName[languageIndex][0] = 0;
	}
	else
	{
		i = 10;
		memset( languageName[languageIndex], 0, sizeof( languageName[languageIndex] ) );
		for ( ; i < IWD_LANGUAGE_NAME_CAPACITY && iwdFileName[i] && isalpha( iwdFileName[i] ); i++ )
			languageName[languageIndex][i - 10] = iwdFileName[i];
	}
	return languageName[languageIndex];
}

/*
=============
iwdsort
=============
*/
static int iwdsort( const void *a, const void *b )
{
	const char *aa;
	const char *bb;
	const char *languageA;
	const char *languageB;

	aa = *(const char **)a;
	bb = *(const char **)b;
	if ( !I_strncmp( aa, "          ", sizeof( "          " ) - 1 ) && !I_strncmp( bb, "          ", sizeof( "          " ) - 1 ) )
	{
		languageA = IwdFileLanguage( aa );
		languageB = IwdFileLanguage( bb );
		if ( !I_stricmp( languageA, "english" ) )
		{
			if ( I_stricmp( languageB, "english" ) )
				return -1;
		}
		else if ( !I_stricmp( languageB, "english" ) )
		{
			return 1;
		}
	}
	return FS_PathCmp( aa, bb );
}

/*
=============
FS_AddSearchPath
=============
*/
static void FS_AddSearchPath( searchpath_s *search )
{
	searchpath_s **pSearch;

	pSearch = &fs_searchpaths;
	if ( search->bLocalized )
	{
		while ( *pSearch && !(*pSearch)->bLocalized )
			pSearch = &(*pSearch)->next;
	}
	search->next = *pSearch;
	*pSearch = search;
}

/*
=============
FS_AddIwdFilesForGameDirectory
=============
*/
void FS_AddIwdFilesForGameDirectory( const char *path, const char *dir )
{
	char ospath[MAX_OSPATH];
	char **iwdfiles;
	int numfiles;
	char *sorted[MAX_IWD_FILES];
	int i;
	int isLocalized;
	const char *language;
	iwd_t *iwd;
	searchpath_s *search;

	FS_BuildOSPath( path, dir, "", ospath );
	ospath[strlen( ospath ) - 1] = 0;
	iwdfiles = Sys_ListFiles( ospath, "iwd", NULL, &numfiles, 0 );
	if ( numfiles > MAX_IWD_FILES )
	{
		Com_PrintWarning( CON_CHANNEL_FILES, "WARNING: Exceeded max number of iwd files in %s/%s (%1/%1)\n", path, dir, numfiles, MAX_IWD_FILES );
		numfiles = MAX_IWD_FILES;
	}
	for ( i = 0; i < numfiles; i++ )
	{
		sorted[i] = iwdfiles[i];
		if ( !I_strncmp( sorted[i], "localized_", sizeof( "localized_" ) - 1 ) )
			memcpy( sorted[i], "          ", sizeof( "          " ) - 1 );
	}
	qsort( sorted, numfiles, 4, iwdsort );
	for ( i = 0; i < numfiles; i++ )
	{
		if ( !I_strncmp( sorted[i], "          ", sizeof( "          " ) - 1 ) )
		{
			memcpy( sorted[i], "localized_", sizeof( "localized_" ) - 1 );
			isLocalized = 1;
			language = IwdFileLanguage( sorted[i] );
			if ( !*language )
			{
				Com_PrintWarning( CON_CHANNEL_FILES, "WARNING: Localized assets iwd file %s/%s/%s has invalid name (no language specified). Proper naming convention is: localized_[language]_iwd#.iwd\n", path, dir, sorted[i] );
				continue;
			}
			if ( I_stricmp( language, "english" ) )
				continue;
		}
		else
		{
			isLocalized = 0;
		}
		FS_BuildOSPath( path, dir, sorted[i], ospath );
		iwd = FS_LoadZipFile( ospath, sorted[i] );
		if ( !iwd )
			continue;
		strcpy( iwd->iwdGamename, dir );
		search = (searchpath_s *)Z_MallocInternal( sizeof( searchpath_s ) );
		search->iwd = iwd;
		search->bLocalized = isLocalized;
		search->language = 0;
		FS_AddSearchPath( search );
	}
	Sys_FreeFileList( iwdfiles );
}

/*
=============
FS_AddGameDirectory
=============
*/
#line 3897
static void FS_AddGameDirectory( const char *path, const char *dir, int bLanguageDirectory, int iLanguage )
{
	searchpath_s *sp;
	searchpath_s *search;
	char ospath[MAX_OSPATH];
	char newdir[MAX_QPATH];

	if ( bLanguageDirectory )
		Com_sprintf( newdir, sizeof( newdir ), "%s/%s", dir, "english" );
	else
		I_strncpyz( newdir, dir, sizeof( newdir ) );
	for ( sp = fs_searchpaths; sp; sp = sp->next )
	{
		if ( sp->dir && !I_stricmp( sp->dir->path, path ) && !I_stricmp( sp->dir->gamedir, newdir ) )
		{
			if ( sp->bLocalized != bLanguageDirectory )
				Com_PrintWarning( CON_CHANNEL_FILES, "WARNING: game folder %s/%s added as both localized & non-localized. Using folder as %s\n", path, newdir, sp->bLocalized ? "localized" : "non-localized" );
			if ( sp->bLocalized && sp->language != iLanguage )
				Com_PrintWarning( CON_CHANNEL_FILES, "WARNING: game folder %s/%s re-added as localized folder with different language\n", path, newdir );
			return;
		}
	}
	if ( bLanguageDirectory )
	{
		FS_BuildOSPath( path, newdir, "", ospath );
		ospath[strlen( ospath ) - 1] = 0;
		if ( !Sys_DirectoryHasContents( ospath ) )
			return;
	}
	else
	{
		I_strncpyz( fs_gamedir, newdir, sizeof( fs_gamedir ) );
	}
	search = (searchpath_s *)Z_MallocInternal( sizeof( searchpath_s ) );
	search->dir = (directory_t *)Z_MallocInternal( sizeof( directory_t ) );
	I_strncpyz( search->dir->path, path, sizeof( search->dir->path ) );
	I_strncpyz( search->dir->gamedir, newdir, sizeof( search->dir->gamedir ) );
	assert( bLanguageDirectory || (!bLanguageDirectory && !iLanguage) );
	search->bLocalized = bLanguageDirectory;
	search->language = iLanguage;
	FS_AddSearchPath( search );
	FS_AddIwdFilesForGameDirectory( path, newdir );
}

/*
=============
FS_AddLocalizedGameDirectory
=============
*/
static void FS_AddLocalizedGameDirectory( const char *path, const char *dir )
{
	FS_AddGameDirectory( path, dir, 1, 0 );
	FS_AddGameDirectory( path, dir, 0, 0 );
}

/*
=============
FS_ShutdownSearchPaths
=============
*/
static void FS_ShutdownSearchPaths( searchpath_s *p )
{
	searchpath_s *next;

	while ( p )
	{
		next = p->next;
		if ( p->iwd )
		{
			unzClose( p->iwd->handle );
			Z_FreeInternal( p->iwd->buildBuffer );
			Z_FreeInternal( p->iwd );
		}
		if ( p->dir )
			Z_FreeInternal( p->dir );
		Z_FreeInternal( p );
		p = next;
	}
}

/*
=============
FS_Shutdown
=============
*/
void FS_Shutdown( int closemfp )
{
	int i;

	for ( i = 1; i < MAX_FILE_HANDLES; i++ )
	{
		if ( fsh[i].fileSize )
			FS_FCloseFile( i );
	}
	FS_ShutdownSearchPaths( fs_searchpaths );
	fs_searchpaths = NULL;
}

/*
=============
FS_RegisterDvars
=============
*/
void FS_RegisterDvars( void )
{
	const char *homePath;

	fs_debug = Dvar_RegisterInt( "fs_debug", 0, 0, 2, 0, "Enable file system debugging information" );
	fs_copyfiles = Dvar_RegisterBool( "fs_copyfiles", false, DVAR_INIT, "Copy all used files to another location" );
	fs_cdpath = Dvar_RegisterString( "fs_cdpath", Sys_DefaultCDPath(), DVAR_INIT, "CD path" );
	fs_basepath = Dvar_RegisterString( "fs_basepath", Sys_Cwd(), DVAR_CHANGEABLE_RESET | DVAR_INIT, "Base game path" );
	fs_basegame = Dvar_RegisterString( "fs_basegame", "", DVAR_INIT, "Base game name" );
	fs_gameDirVar = Dvar_RegisterString( "fs_game", "", DVAR_INIT | DVAR_SYSTEMINFO | DVAR_SERVERINFO, "Game Name" );
	fs_ignoreLocalized = Dvar_RegisterBool( "fs_ignoreLocalized", false, DVAR_CHEAT | DVAR_LATCH, "Ignore localized files" );
	homePath = Sys_DefaultHomePath();
	if ( !homePath || !homePath[0] )
		homePath = fs_basepath->reset.string;
	fs_homepath = Dvar_RegisterString( "fs_homepath", homePath, DVAR_INIT, "Game home path" );
}

/*
=============
FS_Startup
=============
*/
void FS_Startup( const char *gameName )
{
	Com_Printf( CON_CHANNEL_FILES, "----- FS_Startup -----\n" );
	FS_RegisterDvars();
	if ( fs_basepath->current.string[0] )
	{
		FS_AddLocalizedGameDirectory( fs_basepath->current.string, "devraw_shared" );
		FS_AddLocalizedGameDirectory( fs_basepath->current.string, "devraw" );
		FS_AddLocalizedGameDirectory( fs_basepath->current.string, "raw_shared" );
		FS_AddLocalizedGameDirectory( fs_basepath->current.string, "raw" );
	}
	if ( fs_homepath->current.string[0] )
	{
		FS_AddLocalizedGameDirectory( fs_homepath->current.string, "devraw_shared" );
		FS_AddLocalizedGameDirectory( fs_homepath->current.string, "devraw" );
		FS_AddLocalizedGameDirectory( fs_homepath->current.string, "raw_shared" );
		FS_AddLocalizedGameDirectory( fs_homepath->current.string, "raw" );
	}
	if ( fs_cdpath->current.string[0] )
	{
		FS_AddLocalizedGameDirectory( fs_cdpath->current.string, "devraw_shared" );
		FS_AddLocalizedGameDirectory( fs_cdpath->current.string, "devraw" );
		FS_AddLocalizedGameDirectory( fs_cdpath->current.string, "raw_shared" );
		FS_AddLocalizedGameDirectory( fs_cdpath->current.string, "raw" );
		FS_AddLocalizedGameDirectory( fs_cdpath->current.string, gameName );
	}
	if ( fs_basepath->current.string[0] )
	{
		FS_AddLocalizedGameDirectory( fs_basepath->current.string, va( "%s_shared", gameName ) );
		FS_AddLocalizedGameDirectory( fs_basepath->current.string, gameName );
	}
	if ( fs_basepath->current.string[0] && I_stricmp( fs_homepath->current.string, fs_basepath->current.string ) )
	{
		FS_AddLocalizedGameDirectory( fs_basepath->current.string, va( "%s_shared", gameName ) );
		FS_AddLocalizedGameDirectory( fs_homepath->current.string, gameName );
	}
	if ( fs_basegame->current.string[0] && !I_stricmp( gameName, "main" ) && I_stricmp( fs_basegame->current.string, gameName ) )
	{
		if ( fs_cdpath->current.string[0] )
			FS_AddLocalizedGameDirectory( fs_cdpath->current.string, fs_basegame->current.string );
		if ( fs_basepath->current.string[0] )
			FS_AddLocalizedGameDirectory( fs_basepath->current.string, fs_basegame->current.string );
		if ( fs_homepath->current.string[0] && I_stricmp( fs_homepath->current.string, fs_basepath->current.string ) )
			FS_AddLocalizedGameDirectory( fs_homepath->current.string, fs_basegame->current.string );
	}
	if ( fs_gameDirVar->current.string[0] && !I_stricmp( gameName, "main" ) && I_stricmp( fs_gameDirVar->current.string, gameName ) )
	{
		if ( fs_cdpath->current.string[0] )
			FS_AddLocalizedGameDirectory( fs_cdpath->current.string, fs_gameDirVar->current.string );
		if ( fs_basepath->current.string[0] )
			FS_AddLocalizedGameDirectory( fs_basepath->current.string, fs_gameDirVar->current.string );
		if ( fs_homepath->current.string[0] && I_stricmp( fs_homepath->current.string, fs_basepath->current.string ) )
			FS_AddLocalizedGameDirectory( fs_homepath->current.string, fs_gameDirVar->current.string );
	}
	FS_Path_f();
	Dvar_ClearModified( fs_gameDirVar );
	Com_Printf( CON_CHANNEL_FILES, "----------------------\n" );
	Com_Printf( CON_CHANNEL_FILES, "%d files in iwd files\n", fs_iwdFileCount );
}

/*
=============
FS_ClearIwdReferences
=============
*/
void FS_ClearIwdReferences( void )
{
	searchpath_s *search;

	for ( search = fs_searchpaths; search; search = search->next )
	{
		if ( search->iwd )
			search->iwd->referenced = false;
	}
}

/*
=============
FS_InitFilesystem
=============
*/
const char *FS_CheckDefaultCfg( void )
{
	if ( FS_ReadFile( "default.cfg", NULL ) > 0 )
		return "default.cfg";
	return NULL;
}

/* Dead-code reconstruction (not original source): FS_HasDefaultCfg. Tests whether default.cfg is present via FS_CheckDefaultCfg.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
bool FS_HasDefaultCfg( void )
{
	return FS_CheckDefaultCfg() != NULL;
}

void FS_InitFilesystem( void )
{
	FS_Startup( "main" );
	if ( !FS_CheckDefaultCfg() )
		Com_Error( ERR_FATAL, "Couldn't load %s.  Make sure Call of Duty is run from the correct folder.", "default.cfg" );
	I_strncpyz( lastValidBase, fs_basepath->current.string, sizeof( lastValidBase ) );
	I_strncpyz( lastValidGame, fs_gameDirVar->current.string, sizeof( lastValidGame ) );
}

/*
=============
FS_Restart
=============
*/
#line 3896
void FS_Restart( int localClientNum, int checksumFeed )
{
	FS_Shutdown( 0 );
	FS_ClearIwdReferences();
	FS_Startup( "main" );
	if ( FS_ReadFile( "default.cfg", NULL ) <= 0 )
	{
		if ( lastValidBase[0] )
		{
			Dvar_SetString( fs_basepath, lastValidBase );
			Dvar_SetString( fs_gameDirVar, lastValidGame );
			lastValidBase[0] = 0;
			lastValidGame[0] = 0;
			FS_Restart( localClientNum, checksumFeed );
			Com_Error( ERR_DROP, "Invalid game folder\n" );
		}
		Com_Error( ERR_FATAL, "Couldn't load %s.  Make sure Call of Duty is run from the correct folder.", "default.cfg" );
	}
	I_strncpyz( lastValidBase, fs_basepath->current.string, sizeof( lastValidBase ) );
	I_strncpyz( lastValidGame, fs_gameDirVar->current.string, sizeof( lastValidGame ) );
}


/*
=============
FS_ConditionalRestart
=============
*/
int FS_ConditionalRestart( int localClientNum, int checksumFeed )
{
	if ( fs_gameDirVar->modified )
	{
		FS_Restart( localClientNum, checksumFeed );
		return 1;
	}
	return 0;
}

/*
=============
FS_FOpenFileByMode
=============
*/
int FS_FOpenFileByMode( const char *qpath, int *f, fsMode_t mode )
{
	int r;
	int sync;

	sync = 0;
	r = 6969;
	switch ( mode )
	{
	case FS_READ:
		r = FS_FOpenFileRead( qpath, f );
		break;
	case FS_WRITE:
		*f = FS_FOpenFileWrite( qpath );
		r = 0;
		if ( *f == 0 )
			r = -1;
		break;
	case FS_APPEND_SYNC:
		sync = 1;
	case FS_APPEND:
		*f = FS_FOpenFileAppend( qpath );
		r = 0;
		if ( *f == 0 )
			r = -1;
		break;
	default:
		Com_Error( ERR_FATAL, "FSH_FOpenFile: bad mode" );
		break;
	}

	if ( !f )
		return r;

	if ( *f )
	{
		fsh[*f].fileSize = r;
		fsh[*f].streamed = 0;
	}
	fsh[*f].handleSync = sync;
	return r;
}

/*
=============
FS_FTell
=============
*/
int FS_FTell( int f )
{
	if ( fsh[f].zipFile )
		return unztell( fsh[f].handleFiles.file.z );
	return ftell( FS_FileForHandle( f ) );
}

/*
=============
FS_Flush
=============
*/
void FS_Flush( int f )
{
	fflush( FS_FileForHandle( f ) );
}

/*
=============
Com_GetBspFilename
=============
*/
void Com_GetBspFilename( char *filename, int size, const char *mapname )
{
	Com_sprintf( filename, size, "maps/%s.d3dbsp", mapname );
}

/*
=============
FS_ListFilesInLocation
=============
*/
const char **FS_ListFilesInLocation( const char *path, const char *extension, int behavior, int *numfiles, int lookInFlags, int allocTrackType )
{
	return FS_ListFilteredFilesInLocation( path, extension, NULL, behavior, numfiles, lookInFlags, allocTrackType );
}
