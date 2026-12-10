//
// start of shared cmdlib stuff
//

#include "cmdlib.h"
#include "windows.h"
#include "../../src/universal/assertive.h"
#ifdef WIN32
#include <direct.h>
#endif
typedef enum { qfalse, qtrue } qboolean;
#include "../../common/q_shared.h"
#include "../../common/targetplatform.h"
#define PATHSEPERATOR   '/'

// rad additions
// 11.29.99
PFN_ERR *g_pfnError = NULL;
PFN_PRINTF *g_pfnPrintf = NULL;
PFN_ERR_NUM *g_pfnErrorNum = NULL;
PFN_PRINTF_NUM *g_pfnPrintfNum = NULL;


void Error(const char *pFormat, ...)
{
  if (g_pfnError)
  {
    va_list arg_ptr;
    va_start(arg_ptr, pFormat);
    g_pfnError(pFormat, arg_ptr);
    va_end(arg_ptr);
  }
}

void Printf(const char *pFormat, ...)
{
  if (g_pfnPrintf)
  {
    va_list arg_ptr;
    va_start(arg_ptr, pFormat);
    g_pfnPrintf(pFormat, arg_ptr);
    va_end(arg_ptr);
  }
}

void ErrorNum(int nErr, const char *pFormat, ...)
{
  if (g_pfnErrorNum)
  {
    va_list arg_ptr;
    va_start(arg_ptr, pFormat);
    g_pfnErrorNum(nErr, pFormat, arg_ptr);
    va_end(arg_ptr);
  }
}

void PrintfNum(int nErr, const char *pFormat, ...)
{
  if (g_pfnPrintfNum)
  {
    va_list arg_ptr;
    va_start(arg_ptr, pFormat);
    g_pfnPrintfNum(nErr, pFormat, arg_ptr);
    va_end(arg_ptr);
  }
}

void SetErrorHandler(PFN_ERR pe)
{
  g_pfnError = pe;
}

void SetPrintfHandler(PFN_PRINTF pe)
{
  g_pfnPrintf = pe;
}

void SetErrorHandlerNum(PFN_ERR_NUM pe)
{
  g_pfnErrorNum = pe;
}

void SetPrintfHandler(PFN_PRINTF_NUM pe)
{
  g_pfnPrintfNum = pe;
}

#line 91
// rad end

#define QBLOCK_SIZE 4096
#define BASEDIRNAME "maps"

static void* qblockmalloc(int nSize)
{
	void *b;
  // round up to threshold
  int nAllocSize = nSize % QBLOCK_SIZE;
  if ( nAllocSize > 0)
  {
    nSize += QBLOCK_SIZE - nAllocSize;
  }
	b = malloc(nSize);
	memset (b, 0, nSize);
	return b;
}

/* Dead-code reconstruction (not original source): qmalloc. The shipped binary contains an unreferenced
   copy of this function; its original name is not known. */
#line 110
void* qmalloc (size_t nSize)
{
	void *b;
	b = malloc(nSize + 1);
	memset (b, 0, nSize);
	return b;
}

/*
================
Q_filelength
================
*/
int Q_filelength (FILE *f)
{
	int		pos;
	int		end;

	pos = ftell (f);
	fseek (f, 0, SEEK_END);
	end = ftell (f);
	fseek (f, pos, SEEK_SET);

	return end;
}


// FIXME: need error handler
FILE *SafeOpenWrite (const char *filename)
{
	FILE	*f;

	f = fopen(filename, "wb");

	if (!f)
  {
		Error ("Error opening %s: %s",filename,strerror(errno));
  }

	return f;
}

FILE *SafeOpenRead (const char *filename)
{
	FILE	*f;

	f = fopen(filename, "rb");

	if (!f)
  {
		Error ("Error opening %s: %s",filename,strerror(errno));
  }

	return f;
}


void SafeRead (FILE *f, void *buffer, int count)
{
	size_t	countRead;

#line 176 "C:\\trees\\cod3\\cod3src\\libs\\cmdlib\\cmdlib.cpp"
	assertWithInt( count > 0, count );
	countRead = fread (buffer, 1, count, f);
	if ( countRead != count )
		Error ("File read failure - read %i of %i bytes", countRead, count);
}


void SafeWrite (FILE *f, const void *buffer, int count)
{
	size_t	countWritten;

#line 187 "C:\\trees\\cod3\\cod3src\\libs\\cmdlib\\cmdlib.cpp"
	assertWithInt( count >= 0, count );
	countWritten = fwrite (buffer, 1, count, f);
	if ( countWritten != count )
		Error ("File write failure - wrote %i of %i bytes", countWritten, count);
}

/*
==============
LoadFile
==============
*/
int LoadFile (const char *filename, void **bufferptr)
{
	FILE	*f;
	int    length;
	void    *buffer;

  *bufferptr = NULL;
  
  if (filename == NULL || strlen(filename) == 0)
  {
    return -1;
  }

	f = fopen (filename, "rb");
	if (!f)
	{
		return -1;
	}
	length = Q_filelength (f);
	buffer = qblockmalloc (length+1);
	((char *)buffer)[length] = 0;
	if (length)
		SafeRead (f, buffer, length);
	fclose (f);

	*bufferptr = buffer;
	return length;
}


/*
==============
LoadFileNoCrash

returns -1 length if not present
==============
*/
/* Dead-code reconstruction (not original source): LoadFileNoCrash. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 235
int    LoadFileNoCrash (const char *filename, void **bufferptr)
{
	FILE	*f;
	int    length;
	void    *buffer;

	f = fopen (filename, "rb");
	if (!f)
		return -1;
	length = Q_filelength (f);
	buffer = qmalloc (length+1);
	((char *)buffer)[length] = 0;
	SafeRead (f, buffer, length);
	fclose (f);

	*bufferptr = buffer;
	return length;
}


/*
==============
SaveFile
==============
*/
void    SaveFile (const char *filename, void *buffer, int count)
{
	FILE	*f;

	f = SafeOpenWrite (filename);
	SafeWrite (f, buffer, count);
	fclose (f);
}

void DefaultExtension (char *path, char *extension)
{
	char    *src;
//
// if path doesn't have a .EXT, append extension
// (extension should include the .)
//
	src = path + strlen(path) - 1;

	while (*src != PATHSEPERATOR && src != path)
	{
		if (*src == '.')
			return;                 // it has an extension
		src--;
	}

	strcat (path, extension);
}


void DefaultPath (char *path, char *basepath)
{
	char    temp[128];

	if (path[0] == PATHSEPERATOR)
		return;                   // absolute path location
	strcpy (temp,path);
	strcpy (path,basepath);
	strcat (path,temp);
}

/*
=============
StripFilename
=============
*/
void    StripFilename (char *path)
{
	int             length;

	length = I_strlen(path)-1;
	while (length > 0 && path[length] != PATHSEPERATOR)
		length--;
	path[length] = 0;
}

/*
=============
StripExtension
=============
*/
void    StripExtension (char *path)
{
	int             length;

	length = I_strlen(path)-1;
	while (length > 0 && path[length] != '.')
	{
		length--;
		if (path[length] == '/')
			return;		// no extension
	}
	if (length)
		path[length] = 0;
}

/*
====================
Extract file parts
====================
*/
void ExtractFilePath (const char *path, char *dest)
{
	const char *src;

	src = path + strlen(path) - 1;

//
// back up until a \ or the start
//
	while (src != path && *(src-1) != PATHSEPERATOR)
		src--;

	memcpy (dest, path, src-path);
	dest[src-path] = 0;
}

void ExtractFileName (const char *path, char *dest)
{
	const char *src;

	src = path + strlen(path) - 1;

//
// back up until a \ or the start
//
	while (src != path && *(src-1) != '/' 
		 && *(src-1) != '\\' )
		src--;

	while (*src)
	{
		*dest++ = *src++;
	}
	*dest = 0;
}

void ExtractFileBase (const char *path, char *dest)
{
	const char *src;

	src = path + strlen(path) - 1;

//
// back up until a \ or the start
//
	while (src != path && *(src-1) != '/' 
		 && *(src-1) != '\\' )
		src--;

	while (*src && *src != '.')
	{
		*dest++ = *src++;
	}
	*dest = 0;
}

void ExtractFileExtension (const char *path, char *dest)
{
	const char *src;

	src = path + strlen(path) - 1;

//
// back up until a . or the start
//
	while (src != path && *(src-1) != '.')
		src--;
	if (src == path)
	{
		*dest = 0;	// no extension
		return;
	}

	strcpy (dest,src);
}


extern "C" {
int Q_strncasecmp(const char *, const char *, int);

double I_FloatTime(void);
char *ExpandArg(const char *path);
char *ExpandPath(const char *path);
void qprintf( const char *format, ... );
void _printf( const char *format, ... );
void    StripExtension (char *path);

qboolean verbose = qfalse;

char installDir[1024];

extern "C++" void Swap_Init( void );
void Cvar_Init( void );
void Cvar_Set( const char *var_name, const char *value );
void FS_InitFilesystem( void );
void FS_Shutdown( qboolean closemfp );
void Cvar_Shutdown( void );
void FreeFile( void *buffer );
void ShutdownQ3MapFileSystem( void );

#ifdef WIN32
HWND hwndOut = NULL;
qboolean lookedForServer = qfalse;
#ifndef _WIN64
UINT wm_BroadcastCommand = -1;
#endif
#endif

}

void ConvertDOSToUnixName( char *dst, const char *src )
{
	while ( *src )
	{
		if ( *src == '\\' )
			*dst = '/';
		else
			*dst = *src;
		dst++; src++;
	}
	*dst = 0;
}

/* Dead-code reconstruction (not original source): ConvertUnixToDOSName. Converts '/' to '\\' in path
   strings, analogous to ConvertDOSToUnixName. The shipped binary contains an unreferenced copy of
   this function; its original name is not known. */
void ConvertUnixToDOSName( char *dst, const char *src )
{
	while ( *src )
	{
		if ( *src == '/' )
			*dst = '\\';
		else
			*dst = *src;
		dst++; src++;
	}
	*dst = 0;
}

/* Dead-code reconstruction (not original source): StrDup. This command-library overload allocates and
   copies a string using the existing memory/string/error providers. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 725
char* StrDup(char* pStr)
{ 
  if (pStr)
  {
    return strcpy(new char[strlen(pStr)+1], pStr); 
  }
  return NULL;
}

/* Dead-code reconstruction (not original source): StrDup. This command-library overload allocates and
   copies a string using the existing memory/string/error providers. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 734
char* StrDup(const char* pStr)
{ 
  if (pStr)
  {
    return strcpy(new char[strlen(pStr)+1], pStr); 
  }
  return NULL;
}

/*
=============
qprintf
=============
*/
void qprintf( const char *format, ... ) {
	va_list argptr;

	if (!verbose)
		return;

	va_start (argptr,format);
	vprintf (format,argptr);
	va_end (argptr);

}

/* Dead-code reconstruction (not original source): _printf. Formats a printf buffer and flushes stdout
   for the unused standalone command-library print helper. Its original name is not known. */
void _printf( const char *format, ... ) {
	va_list argptr;
	char text[4096];

	va_start (argptr,format);
	vsprintf (text, format, argptr);
	va_end (argptr);

	printf(text);
	fflush(stdout);
}

#line 506
/*
=============
PreviousFolder

Returns the start of the path component in front of pos, or NULL
=============
*/
#line 501 "C:\\trees\\cod3\\cod3src\\libs\\cmdlib\\cmdlib.cpp"
const char *PreviousFolder( const char *path, const char *pos )
{
 assert( path );

 if ( !pos )
  return NULL;

 assert( pos >= path );
 assert( *pos == '\0' || pos == path || pos[-1] == '/' );

 if ( pos == path )
  return NULL;

 do
 {
  pos--;
 } while ( pos != path && pos[-1] != '/' );

 return pos;
}


/*
=============
SetQdirFromPath
=============
*/
extern "C" void SetQdirFromPath(const char *path)
{
	char buffer[1024];
	int length = GetFullPathNameA(path, sizeof(buffer), buffer, 0);
	if (length <= 0 || (unsigned)length >= sizeof(buffer))
		Error("couldn't get full path for '%s'\n", path);
	for (int i = 0; i < length; ++i)
		if (buffer[i] == '\\')
			buffer[i] = '/';
	const char *maps = "maps";
	int mapsLength = strlen(maps);
	const char *folder = buffer + strlen(buffer);
	for (;;)
	{
		folder = PreviousFolder(buffer, folder);
		if (!folder)
			Error("No '%s' in '%s'\n", maps, buffer);
		if (!strnicmp(folder, maps, mapsLength) && (!folder[mapsLength] || folder[mapsLength] == '/'))
			break;
	}
	folder = PreviousFolder(buffer, folder);
	if (!folder || folder == buffer)
		Error("There should be two folders below '%s' in a proper install\n", maps);
	int rootLength = folder - buffer;
	memcpy(installDir, buffer, rootLength);
	installDir[rootLength] = 0;
	const char *previous = PreviousFolder(installDir, installDir + rootLength);
	if (previous && !stricmp(previous, "share/"))
	{
		strcpy(&installDir[rootLength - 6], platformNames[targetPlatform]);
		strcat(installDir, "/");
	}
	qprintf("install directory: %s\n", installDir);
}

/*
=============
ReplaceDirectoryInPath
=============
*/
/* Dead-code reconstruction (not original source): ReplaceDirectoryInPath. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 568
void ReplaceDirectoryInPath( char *path, const char *find, const char *replace )
{
	char	temp[1024];
	int		findLen;
	unsigned int	i;
	char	*c;
	char	*end;

	findLen = strlen( find );
	for ( c = path + strlen( path ) - 1; c != path; c-- )
	{
		if ( !I_strnicmp( c, find, findLen ) )
		{
			end = c + findLen;
			while ( *end && *end != '/' && *end != '\\' )
				end++;
			memset( temp, 0, sizeof( temp ) );
			strncpy( temp, path, c - path );
			strcat( temp, replace );
			strcat( temp, end );
			for ( i = 0; i < strlen( installDir ); i++ )
			{
				if ( temp[i] == '\\' )
					temp[i] = '/';
			}
			strcpy( path, temp );
		}
	}
}


/*
=============
ExpandArg
=============
*/
/* Dead-code reconstruction (not original source): ExpandArg. Expands a relative argument path against the current working directory into a static path buffer.
   The shipped binary contains an unreferenced copy of this function; its original name is not known. */
char *ExpandArg(const char *path)
{
	static char full[1024];

	if (path[0] != '/' && path[0] != '\\' && path[1] != ':')
	{
		Q_getwd(full);
		strcat(full, path);
	}
	else
		strcpy(full, path);
	return full;
}

/*
=============
ExpandPath
=============
*/
/* Dead-code reconstruction (not original source): ExpandPath. Prepends installDir to a relative path
   in a static path buffer for the standalone command-library helper. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
extern "C" char *ExpandPath(const char *path)
{
	static char full[1024];
	if (!installDir[0])
		Error("ExpandPath called without install dir set");
	if (path[0] == '/' || path[0] == '\\' || path[1] == ':')
	{
		strcpy(full, path);
		return full;
	}
	sprintf(full, "%s%s", installDir, path);
	return full;
}

/* Dead-code reconstruction (not original source): I_FloatTime. Returns elapsed wall-clock seconds via
   timeGetTime() for the unused standalone command-library timer. Its original name is not known. */
double I_FloatTime(void)
{
	static DWORD startTime = 0;

	if (!startTime)
		startTime = timeGetTime();
	return (timeGetTime() - startTime) * 0.001;
}

/*
=============
Q_getwd
=============
*/
void Q_getwd (char *out)
{
	int i = 0;

#ifdef WIN32
	_getcwd (out, 256);
	strcat (out, "\\");
#else
	getcwd (out, 256);
	strcat (out, "/");
#endif
	while (out[i] != 0)
	{
		if (out[i] == '\\')
			out[i] = '/';
		i++;
	}
}


/*
=============
Com_Printf
=============
*/
void Com_Printf(int channel, const char *fmt, ...)
{
	va_list argptr;
	va_start(argptr, fmt);
	vprintf(fmt, argptr);
	fflush(stdout);
	va_end(argptr);
}

/*
=============
Com_DPrintf
=============
*/
/* Dead-code reconstruction (not original source): Com_DPrintf. Empty release helper. The shipped
   binary contains an unreferenced copy of this function; its original name is not known. */
#line 706
void Com_DPrintf( const char *fmt, ... )
{
}


void Com_PrintError(int channel, const char *fmt, ...)
{
 va_list argptr;
 va_start(argptr, fmt);
 vprintf(fmt, argptr);
 fflush(stdout);
 va_end(argptr);
}

/* Original channel-specific warning provider. */
void Com_PrintWarning(int channel, const char *fmt, ...)
{
    va_list argptr;
    va_start(argptr, fmt);
    vprintf(fmt, argptr);
    fflush(stdout);
    va_end(argptr);
}
