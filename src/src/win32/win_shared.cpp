/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - Windows platform utilities.
===========================================================================
*/
#line 1
#include <windows.h>
#include "../../common/q_shared.h"
#include <io.h>
#include <direct.h>
#include "../universal/com_memory.h"
#line 7
#define MAX_OSPATH 256
typedef int fileHandle_t;

int FS_Read( void *buffer, int len, fileHandle_t f );
int FS_Seek( fileHandle_t f, long offset, int origin );
bool Com_FilterPath( const char *filter, const char *name, int casesensitive );
int I_stricmpwild( const char *wild, const char *s );
#define MAX_FOUND_FILES     8192

DWORD_PTR s_threadAffinityMask;
int marker_win_shared;
static const char fileSearchPattern[] = "%s\\*";


#line 19 "\\projects\\cod2src\\src\\win32\\win_shared.cpp"
/*
==============
Sys_Mkdir
==============
*/
void Sys_Mkdir( const char *path ) {
	_mkdir( path );
}

/*
=============
Sys_RemoveDir
=============
*/
/* Dead-code reconstruction (not original source): Sys_RemoveDir. Recursively removes a directory
   and its contents. The binary contains an unreferenced copy of this function; its original name is
   not known. */
int Sys_RemoveDir(const char *directory)
{
	_finddata_t findinfo;
	char filename[MAX_OSPATH];
	int len = (int)strlen(directory);
	char last = directory[len - 1];
	bool trailingSlash = last == '\\' || last == '/';
	Com_sprintf(filename, sizeof(filename), trailingSlash ? "%s*" : "%s\\*", directory, findinfo.name);
	intptr_t findhandle = _findfirst(filename, &findinfo);
	if (findhandle != -1)
	{
		bool failed = false;
		do
		{
			if (findinfo.name[0] == '.' &&
			    (!findinfo.name[1] || (findinfo.name[1] == '.' && !findinfo.name[2])))
				continue;
			Com_sprintf(filename, sizeof(filename), trailingSlash ? "%s%s" : "%s\\%s", directory, findinfo.name);
			if (findinfo.attrib & _A_SUBDIR)
				failed = !Sys_RemoveDir(filename);
			else
				failed = remove(filename) == -1;
			if (failed)
				break;
		} while (_findnext(findhandle, &findinfo) != -1);
		_findclose(findhandle);
		if (failed)
			return 0;
	}
	return _rmdir(directory) != -1;
}

#line 28
/*
==============
Sys_Cwd
==============
*/
const char *Sys_Cwd( void ) {
	static char cwd[MAX_OSPATH];

	_getcwd( cwd, sizeof( cwd ) - 1 );
	cwd[MAX_OSPATH - 1] = 0;

	return cwd;
}

/*
==============
Sys_DefaultCDPath
==============
*/
const char *Sys_DefaultCDPath( void ) {
	return "";
}

/*
=============
Sys_DefaultHomePath
=============
*/
const char *Sys_DefaultHomePath( void ) {
	return NULL;
}

/*
=============
Sys_DefaultInstallPath
=============
*/
const char *Sys_DefaultInstallPath( void )
{
	static char exePath[MAX_OSPATH];
	HMODULE module;
	int len;

	if ( !exePath[0] )
	{
		module = GetModuleHandleA( NULL );
		len = GetModuleFileNameA( module, exePath, sizeof( exePath ) );
		if ( len == sizeof( exePath ) )
			len = sizeof( exePath ) - 1;
		while ( len )
		{
			if ( exePath[len] == '\\' || exePath[len] == '/' || exePath[len] == ':' )
				break;
			len--;
		}
		exePath[len] = 0;
	}
	return exePath;
}

/*
=============
Sys_ListFilteredFiles
=============
*/
static void Sys_ListFilteredFiles(HunkUser *user, const char *basedir, const char *subdirs, const char *filter, char **list, int *numfiles)
{
	_finddata_t findinfo;
	char search[256], filename[256];
	if (*numfiles >= MAX_FOUND_FILES - 1)
		return;
	if (strlen(subdirs))
		Com_sprintf(search, sizeof(search), "%s\\%s\\*", basedir, subdirs);
	else
		Com_sprintf(search, sizeof(search), "%s\\*", basedir);
	int findhandle = _findfirst(search, &findinfo);
	if (findhandle == -1)
		return;
	do
	{
		if ((findinfo.attrib & _A_SUBDIR) &&
		    (!I_stricmp(findinfo.name, ".") || !I_stricmp(findinfo.name, "..") || !I_stricmp(findinfo.name, "CVS")))
			continue;
		if (*numfiles >= MAX_FOUND_FILES - 1)
		{
			_findclose(findhandle);
			return;
		}
		if (subdirs)
			Com_sprintf(filename, sizeof(filename), "%s\\%s", subdirs, findinfo.name);
		else
			Com_sprintf(filename, sizeof(filename), "%s", findinfo.name);
		if (Com_FilterPath(filter, filename, 0))
		{
			list[*numfiles] = Hunk_CopyString(user, filename);
			(*numfiles)++;
		}
	} while (_findnext(findhandle, &findinfo) != -1);
	_findclose(findhandle);
}

/*
=============
HasFileExtension
=============
*/
static bool HasFileExtension(const char *name, const char *extension)
{
	char match[256];
	Com_sprintf(match, sizeof(match), "*.%s", extension);
	return I_stricmpwild(match, name) == 0;
}

/* Enumerate files or subdirectories, with an optional filename filter. */
/*
=============
Sys_ListFiles
=============
*/
char **Sys_ListFiles(const char *directory, const char *extension,
							 const char *filter, int *numfiles, int wantsubs)
{
	char search[256];
	char *list[MAX_FOUND_FILES];
	_finddata_t findinfo;
	int count;
	int directoryFlag;

	if (filter)
	{
		HunkUser *user = Hunk_UserCreate(0x20000, "Sys_ListFiles", false, false, TRACK_MISC_SWAP);
		count = 0;
		Sys_ListFilteredFiles(user, directory, "", filter, list, &count);
		list[count] = 0;
		*numfiles = count;
		if (!count)
		{
			Hunk_UserDestroy(user);
			return 0;
		}
		char **listCopy = (char **)Hunk_UserAlloc(user, (count + 2) * sizeof(char *), 4);
		*listCopy = (char *)user;
		listCopy++;
		int i;
		for (i = 0; i < count; ++i)
			listCopy[i] = list[i];
		listCopy[i] = 0;
		return listCopy;
	}

	if (!extension)
		extension = "";
	if (extension[0] != '/' || extension[1])
		directoryFlag = _A_SUBDIR;
	else
	{
		extension = "";
		directoryFlag = 0;
	}
	if (*extension)
		Com_sprintf(search, sizeof(search), "%s\\*.%s", directory, extension);
	else
		Com_sprintf(search, sizeof(search), "%s\\*", directory);
	count = 0;
	int findhandle = _findfirst(search, &findinfo);
	if (findhandle == -1)
	{
		*numfiles = 0;
		return 0;
	}

	HunkUser *user = Hunk_UserCreate(0x20000, "Sys_ListFiles", false, false, TRACK_MISC_SWAP);
	do
	{
		if ((!wantsubs && (directoryFlag ^ (findinfo.attrib & _A_SUBDIR))) || (wantsubs && (findinfo.attrib & _A_SUBDIR)))
		{
			if (findinfo.attrib & _A_SUBDIR)
			{
				if (!I_stricmp(findinfo.name, ".") || !I_stricmp(findinfo.name, "..") || !I_stricmp(findinfo.name, "CVS"))
					continue;
			}
			if (*extension && !HasFileExtension(findinfo.name, extension))
				continue;
			list[count++] = Hunk_CopyString(user, findinfo.name);
			if (count == MAX_FOUND_FILES - 1)
				break;
		}
	} while (_findnext(findhandle, &findinfo) != -1);
	list[count] = 0;
	_findclose(findhandle);
	*numfiles = count;
	if (!count)
	{
		Hunk_UserDestroy(user);
		return 0;
	}
	char **listCopy = (char **)Hunk_UserAlloc(user, (count + 2) * sizeof(char *), 4);
	*listCopy = (char *)user;
	listCopy++;
	int i;
	for (i = 0; i < count; ++i)
		listCopy[i] = list[i];
	listCopy[i] = 0;
	return listCopy;
}

/* Release every owned filename and the pointer list. */
/*
=============
Sys_FreeFileList
=============
*/
void Sys_FreeFileList(char **list)
{
	if (list)
		Hunk_UserDestroy((HunkUser *)list[-1]);
}

/* Ignore the special directory entries when testing for usable contents. */
/*
=============
Sys_DirectoryHasContents
=============
*/
int Sys_DirectoryHasContents(const char *directory)
{
	_finddata_t findinfo;
	char search[256];
	Com_sprintf(search, sizeof(search), "%s\\*", directory);
	int findhandle = _findfirst(search, &findinfo);
	if (findhandle == -1)
		return 0;
	do
	{
		if (!(findinfo.attrib & _A_SUBDIR) ||
		    (I_stricmp(findinfo.name, ".") && I_stricmp(findinfo.name, "..") && I_stricmp(findinfo.name, "CVS")))
		{
			_findclose(findhandle);
			return 1;
		}
	} while (_findnext(findhandle, &findinfo) != -1);
	_findclose(findhandle);
	return 0;
}

/*
===============
Sys_InitStreamThread

================
*/
/* Dead-code reconstruction (not original source): Sys_InitStreamThread. Empty release helper. The
   shipped binary contains an unreferenced copy of this function; its original name is not known. */
#line 279
void Sys_InitStreamThread( void ) {
}

/*
===============
Sys_ShutdownStreamThread

================
*/
/* Dead-code reconstruction (not original source): Sys_ShutdownStreamThread. Empty release helper. The
   shipped binary contains an unreferenced copy of this function; its original name is not known. */
#line 288
void Sys_ShutdownStreamThread( void ) {
}

/*
===============
Sys_BeginStreamedFile

================
*/
/* Dead-code reconstruction (not original source): Sys_BeginStreamedFile. Empty release helper. The
   shipped binary contains an unreferenced copy of this function; its original name is not known. */
#line 297
void Sys_BeginStreamedFile( int f, int readAhead ) {
}

/*
===============
Sys_EndStreamedFile

================
*/
/* Dead-code reconstruction (not original source): Sys_EndStreamedFile. Empty release helper. The
   shipped binary contains an unreferenced copy of this function; its original name is not known. */
#line 306
void Sys_EndStreamedFile( int f ) {
}

/*
===============
Sys_StreamedRead

================
*/
/* Dead-code reconstruction (not original source): Sys_StreamedRead. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 315
int Sys_StreamedRead( void *buffer, int size, int count, fileHandle_t f ) {
	return FS_Read( buffer, size * count, f );
}

/*
===============
Sys_StreamSeek

================
*/
/* Dead-code reconstruction (not original source): Sys_StreamSeek. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 325
void Sys_StreamSeek( fileHandle_t f, int offset, int origin ) {
	FS_Seek( f, offset, origin );
}

