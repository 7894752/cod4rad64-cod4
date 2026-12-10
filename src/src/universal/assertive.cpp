#include "../../common/con_channels.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#include "assertive.h"
#include "../../common/q_shared.h"

void Com_Printf( int channel, const char *fmt, ... );

void OutOfMemory( const char *file, int line );

enum AssertOccurance
{
	ASSERT_FIRST_OCCURANCE,
	ASSERT_RECURSIVE_OCCURANCE,
};

#ifndef _WIN64
struct AddressInfo_s
{
	unsigned int address;
	char moduleName[64];
	char bestFunction[64];
	char bestFunctionFilename[64];
	unsigned int bestFunctionAddress;
	char bestLineFilename[64];
	unsigned int bestLineAddress;
	int bestLineNumber;
};

static char g_lineBuffer[256];
static int g_lineLen;
static int g_linePos;
static AddressInfo_s g_assertAddress[32];
static int g_assertAddressCount;
#endif
static char modulePath[MAX_PATH];
static char assertMessage[4096];

int alwaysfails = 0;

static bool shouldQuitOnError = false;
static int isHandlingAssert = 0;
static void ( *AssertCallback )( const char *message ) = NULL;

/* Dead-code reconstruction (not original source): FixWindowsDesktop. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
void FixWindowsDesktop()
{
	HWND hwndDesktop;
	HDC hdc;
	WORD ramp[3][256];
	WORD i;

	ChangeDisplaySettingsA( NULL, 0 );
	hwndDesktop = GetDesktopWindow();
	hdc = GetDC( hwndDesktop );
	for ( i = 0; i < ARRAY_COUNT( ramp[0] ); i++ )
	{
		ramp[0][i] = 257 * i;
		ramp[1][i] = 257 * i;
		ramp[2][i] = 257 * i;
	}
	SetDeviceGammaRamp( hdc, ramp );
	ReleaseDC( hwndDesktop, hdc );
}

#ifndef _WIN64
static void ParseError( const char *msg )
{
	MessageBoxA( GetActiveWindow(), msg, ".map parse error", MB_ICONERROR );
}

static bool ReadLine( FILE *fp )
{
	bool skipped;
	do
	{
		skipped = false;
		g_lineLen -= g_linePos;
		memmove( g_lineBuffer, &g_lineBuffer[g_linePos], g_lineLen );
		g_linePos = 0;
		for ( ; ; )
		{
			g_lineLen += fread( &g_lineBuffer[g_lineLen], 1, 255 - g_lineLen, fp );
			g_lineBuffer[g_lineLen] = 0;
			if ( !g_lineLen )
				return false;
			for ( int i = 0; i < g_lineLen; ++i )
			{
				if ( g_lineBuffer[i] == '\n' )
				{
					g_lineBuffer[i] = 0;
					if ( g_lineBuffer[i + 1] == '\r' )
						g_linePos = i + 2;
					else
						g_linePos = i + 1;
					goto foundNewline;
				}
			}
			skipped = true;
			g_lineLen = 0;
		}
foundNewline:
		;
	} while ( skipped );
	return true;
}
static bool SkipLines( int lineCount, FILE *fp, bool isLastLine )
{
	for ( int i = 0; i < lineCount; ++i )
	{
		if ( !ReadLine( fp ) )
			return false;
	}
	return true;
}

static bool ParseMapFile( FILE *fp, unsigned int baseAddress, const char *mapName )
{
	char symbol[1024];
	char filename[1024];
	unsigned int loadAddress;
	unsigned int lineSection[4];
	int lineNumber[4];
	unsigned int lineAddress[4];
	int section;
	unsigned int offset;
	unsigned int length;
	unsigned int endAddress;
	int i;
	int j;

	do
	{
		if ( !ReadLine( fp ) )
			return false;
	} while ( sscanf( g_lineBuffer, " Preferred load address is %x\r\n", &loadAddress ) != 1 );

	if ( !SkipLines( 2, fp, true ) )
		return false;

	endAddress = 0;
	for ( ; ; )
	{
		if ( !ReadLine( fp ) )
			return false;
		if ( !g_lineBuffer[0] )
			break;
		if ( sscanf( g_lineBuffer, "%x:%x %xH %s %s", &section, &offset, &length, symbol, filename ) != 5 )
		{
			ParseError( "Unknown line format in the segments section" );
			return false;
		}
		if ( section == 1 )
		{
			unsigned int segEnd = offset + length + baseAddress + 0x1000;
			if ( endAddress < segEnd )
				endAddress = segEnd;
		}
	}

	for ( i = 0; i < g_assertAddressCount; ++i )
	{
		AddressInfo_s *info = &g_assertAddress[i];
		if ( info->address >= baseAddress && info->address < endAddress )
			I_strncpyz( info->moduleName, mapName, sizeof( info->moduleName ) );
	}

	do
	{
		if ( !ReadLine( fp ) )
			return false;
	} while ( !strstr( g_lineBuffer, "Publics by Value" ) );

	if ( !SkipLines( 1, fp, true ) )
		return false;

	for ( ; ; )
	{
		if ( !ReadLine( fp ) )
			return false;
		if ( !g_lineBuffer[0] )
			break;
		if ( sscanf( g_lineBuffer, "%x:%x %s %x", &section, &offset, symbol, &length ) != 4 )
		{
			ParseError( "Unknown line format in the public symbols section" );
			return false;
		}
		char *p = strrchr( g_lineBuffer, ' ' );
		if ( !p || sscanf( p + 1, "%s", filename ) != 1 )
		{
			ParseError( "Couldn't parse file name in the public symbols section" );
			return false;
		}
		unsigned int addr = length;
		for ( i = 0; i < g_assertAddressCount; ++i )
		{
			AddressInfo_s *info = &g_assertAddress[i];
			if ( info->address >= baseAddress && info->address < endAddress &&
				addr <= info->address &&
				( !info->bestFunction[0] || info->bestFunctionAddress < addr ) )
			{
				info->bestFunctionAddress = addr;
				const char *funcName = symbol;
				if ( funcName[0] == '_' || funcName[0] == '?' )
					++funcName;
				I_strncpyz( info->bestFunction, funcName, sizeof( info->bestFunction ) );
				char *at = strchr( info->bestFunction, '@' );
				if ( at )
					*at = '\0';
				const char *slash = strrchr( filename, '\\' );
				I_strncpyz( info->bestFunctionFilename, slash ? slash + 1 : filename, sizeof( info->bestFunctionFilename ) );
			}
		}
	}

	if ( !SkipLines( 2, fp, true ) )
		return false;
	if ( !ReadLine( fp ) )
		return false;
	if ( !strcmp( g_lineBuffer, " Static symbols\r" ) )
	{
		if ( !SkipLines( 1, fp, true ) )
			return false;
		for ( ; ; )
		{
			if ( !ReadLine( fp ) )
				break;
			if ( !g_lineBuffer[0] )
				break;
			if ( sscanf( g_lineBuffer, "%x:%x %s %x", &section, &offset, symbol, &length ) != 4 )
			{
				ParseError( "Unknown line format in the static symbols section" );
				return false;
			}
			char *p = strrchr( g_lineBuffer, ' ' );
			if ( !p || sscanf( p + 1, "%s", filename ) != 1 )
			{
				ParseError( "Couldn't parse file name in the static symbols section" );
				return false;
			}
			unsigned int addr = length;
			for ( i = 0; i < g_assertAddressCount; ++i )
			{
				AddressInfo_s *info = &g_assertAddress[i];
				if ( info->address >= baseAddress && info->address < endAddress &&
					addr <= info->address &&
					( !info->bestFunction[0] || info->bestFunctionAddress < addr ) )
				{
					info->bestFunctionAddress = addr;
					const char *funcName = symbol;
					if ( funcName[0] == '_' || funcName[0] == '?' )
						++funcName;
					I_strncpyz( info->bestFunction, funcName, sizeof( info->bestFunction ) );
					char *at = strchr( info->bestFunction, '@' );
					if ( at )
						*at = '\0';
					const char *slash = strrchr( filename, '\\' );
					I_strncpyz( info->bestFunctionFilename, slash ? slash + 1 : filename, sizeof( info->bestFunctionFilename ) );
				}
			}
		}
	}

	for ( ; ; )
	{
		if ( !ReadLine( fp ) )
			break;
		if ( strncmp( g_lineBuffer, "Line numbers for ", 17 ) )
		{
			ParseError( "Expected line number section" );
			return false;
		}
		char *openParen = strchr( g_lineBuffer, '(' );
		if ( !openParen )
		{
			ParseError( "Couldn't find '(' for the name of the source file in line number section" );
			return false;
		}
		char *closeParen = strchr( openParen, ')' );
		if ( !closeParen )
		{
			ParseError( "Couldn't find ')' for the name of the source file in line number section" );
			return false;
		}
		strncpy( filename, openParen + 1, closeParen - openParen - 1 );
		filename[closeParen - openParen - 1] = '\0';
		if ( !SkipLines( 1, fp, true ) )
			return false;
		for ( ; ; )
		{
			if ( !ReadLine( fp ) )
				break;
			if ( !g_lineBuffer[0] )
				break;
			int count = sscanf( g_lineBuffer, "%i %x:%x %i %x:%x %i %x:%x %i %x:%x\r\n",
				&lineNumber[0], &lineSection[0], &lineAddress[0],
				&lineNumber[1], &lineSection[1], &lineAddress[1],
				&lineNumber[2], &lineSection[2], &lineAddress[2],
				&lineNumber[3], &lineSection[3], &lineAddress[3] );
			if ( count % 3 != 0 || count / 3 <= 0 )
			{
				ParseError( "unknown line format in the line number section" );
				return false;
			}
			for ( j = 0; j * 3 < count; ++j )
			{
				unsigned int addr = lineAddress[j] + baseAddress + 0x1000;
				for ( i = 0; i < g_assertAddressCount; ++i )
				{
					AddressInfo_s *info = &g_assertAddress[i];
					if ( info->address >= baseAddress && info->address < endAddress &&
						addr <= info->address &&
						( !info->bestLineFilename[0] || info->bestLineAddress < addr ) )
					{
						info->bestLineAddress = addr;
						info->bestLineNumber = lineNumber[j];
						const char *slash = strrchr( filename, '\\' );
						I_strncpyz( info->bestLineFilename, slash ? slash + 1 : filename, sizeof( info->bestLineFilename ) );
					}
				}
			}
		}
	}
	return true;
}

static unsigned GetModuleBase( const char *mapName )
{
	char name[MAX_PATH];
	int length, i;
	HMODULE module;

	length = strlen( mapName );
	for ( i = length - 1; i >= 0; i-- )
	{
		if ( mapName[i] == '.' || mapName[i] == '/' || mapName[i] == '\\' )
		{
			if ( i >= 0 && mapName[i] == '.' )
				length = i;
			break;
		}
	}
	memcpy( name, mapName, length );
	strcpy( name + length, ".exe" );
	module = GetModuleHandleA( name );
	if ( !module )
	{
		strcpy( name + length, ".dll" );
		module = GetModuleHandleA( name );
	}
	return (unsigned)module;
}

static void LoadMapFilesForDir( const char *dir )
{
	char searchPath[2048];
	char moduleName[2048];
	WIN32_FIND_DATAA findData;
	HANDLE findHandle;

	if ( *dir )
		sprintf( searchPath, "%s\\*.map", dir );
	else
		strcpy( searchPath, "*.map" );
	findHandle = FindFirstFileA( searchPath, &findData );
	if ( findHandle == INVALID_HANDLE_VALUE )
		return;
	do
	{
		unsigned int baseAddress = GetModuleBase( findData.cFileName );
		if ( baseAddress )
		{
			FILE *fp = fopen( findData.cFileName, "rb" );
			if ( fp )
			{
				strcpy( moduleName, findData.cFileName );
				moduleName[strlen( moduleName ) - 4] = '\0';
				ParseMapFile( fp, baseAddress, moduleName );
				fclose( fp );
			}
		}
	} while ( FindNextFileA( findHandle, &findData ) );
	FindClose( findHandle );
}

static int LoadMapFiles( char *msg )
{
	char *p;
	int i;

	LoadMapFilesForDir( "" );
	p = msg;
	for ( i = 0; i < g_assertAddressCount; ++i )
	{
		if ( !g_assertAddress[i].moduleName[0] )
			continue;
		p += sprintf( p, "%s:    ", g_assertAddress[i].moduleName );
		if ( g_assertAddress[i].bestLineFilename[0] )
			p += sprintf( p, "%s        ...%s, line %i", g_assertAddress[i].bestFunction, g_assertAddress[i].bestLineFilename, g_assertAddress[i].bestLineNumber );
		else if ( g_assertAddress[i].bestFunction[0] )
			p += sprintf( p, "%s        ...%s, address %x", g_assertAddress[i].bestFunction, g_assertAddress[i].bestFunctionFilename, g_assertAddress[i].address );
		else
			p += sprintf( p, "%s, address %x", g_assertAddress[i].bestFunction, g_assertAddress[i].address );
		p += sprintf( p, "\n" );
	}
	return p - msg;
}

#endif

int Assert_DoStackTrace( char *msg, int nIgnore, int type )
{
#ifdef _WIN64
	(void)msg;
	(void)nIgnore;
	(void)type;
	return 0;
#else
	unsigned int *frame;
	unsigned int address;
	unsigned int checkFrame;

	memset( g_assertAddress, 0, sizeof( g_assertAddress ) );
	g_assertAddressCount = 0;
	__asm mov frame, ebp
	for ( int i = 0; i < nIgnore + 32; ++i )
	{
		__asm
		{
			mov ecx, frame
			mov checkFrame, ecx
		}
		if ( checkFrame <= 0x400 )
			break;
		__asm
		{
			mov eax, [ecx]
			mov frame, eax
			mov eax, [ecx + 4]
			mov address, eax
		}
		if ( i >= nIgnore )
		{
			g_assertAddress[g_assertAddressCount++].address = address - 5;
			if ( !frame )
				break;
			int diff = (int)Assert_DoStackTrace - (int)frame;
			if ( diff < -0x1400000 || diff > 0x1400000 )
				break;
		}
	}
	return LoadMapFiles( msg );
#endif
}
/* Dead-code reconstruction (not original source): RestoreWindow. Empty release helper. The shipped
   binary contains an unreferenced copy of this function; its original name is not known. */
#line 875
void RestoreWindow()
{
}

void SetAssertCallbackHandler( void ( *callback )( const char *message ) )
{
	AssertCallback = callback;
}

static void CopyMessageToClipboard()
{
	HGLOBAL global;
	char *text;

	if ( OpenClipboard( GetDesktopWindow() ) )
	{
		EmptyClipboard();
		global = GlobalAlloc( GMEM_MOVEABLE, strlen( assertMessage ) + 1 );
		if ( global )
		{
			text = (char *)GlobalLock( global );
			if ( text )
			{
				strcpy( text, assertMessage );
				GlobalUnlock( global );
				SetClipboardData( CF_TEXT, global );
			}
		}
		CloseClipboard();
	}
}

bool AssertNotify( int type, AssertOccurance occurance )
{
	const char *title;

	if ( AssertCallback )
		AssertCallback( assertMessage );
	switch ( type )
	{
	case 0:
		title = "ASSERTION FAILURE... (this text is on the clipboard)";
		break;
	case 1:
		title = "SANITY CHECK FAILURE... (this text is on the clipboard)";
		break;
	default:
		title = "INTERNAL ERROR";
		break;
	}
	switch ( MessageBoxA( GetActiveWindow(), assertMessage, title, MB_OKCANCEL | MB_ICONERROR | MB_TASKMODAL | MB_SETFOREGROUND ) )
	{
	case IDOK:
		if ( occurance == ASSERT_RECURSIVE_OCCURANCE )
			return true;
		ExitProcess( -1 );
	}
	return true;
}

static void Assert_BuildAssertMessage( const char *expr, const char *filename, int line, int type, int skipLevels, char *message )
{
	char unknown[] = "<unknown>";
	char *end;

	if ( !filename )
		filename = unknown;
	if ( !expr )
		expr = unknown;
	if ( !GetModuleFileNameA( 0, modulePath, sizeof( modulePath ) ) )
		strcpy( modulePath, "<unknown application>" );
	end = message + sprintf( message, "Expression:\n    %s\n\nModule:    %s\nFile:    %s\nLine:    %d\n\n", expr, modulePath, filename, line );
	Assert_DoStackTrace( end, skipLevels + 1, type );
}

void RefreshQuitOnErrorCondition()
{
	shouldQuitOnError = false;
}

bool QuitOnError();

extern "C" void Assert_MyHandler( const char *filename, int line, int type, const char *fmt, ... )
{
	static int lastAssertType;
	static char message[1024];
	va_list vargs;
	bool shouldBreak;

	va_start( vargs, fmt );
	_vsnprintf( message, sizeof( message ), fmt, vargs );
	va_end( vargs );
	message[sizeof( message ) - 1] = 0;
	if ( isHandlingAssert )
	{
		CopyMessageToClipboard();
		AssertNotify( lastAssertType, ASSERT_RECURSIVE_OCCURANCE );
		Assert_BuildAssertMessage( message, filename, line, type, 1, assertMessage );
		if ( isHandlingAssert == 1 )
		{
			isHandlingAssert = 2;
			Com_Printf( 16, "ASSERTBEGIN - ( Recursive assert )---------------------------------------------\n" );
			Com_Printf( 16, assertMessage );
			Com_Printf( 16, "ASSERTEND - ( Recursive assert ) ----------------------------------------------\n\n" );
		}
		exit( -1 );
	}
	lastAssertType = type;
	isHandlingAssert = 1;
	Assert_BuildAssertMessage( message, filename, line, type, 1, assertMessage );
	Com_Printf( 16, "ASSERTBEGIN -------------------------------------------------------------------\n" );
	Com_Printf( 16, "%s", assertMessage );
	Com_Printf( 16, "ASSERTEND ---------------------------------------------------------------------\n" );
	if ( QuitOnError() )
		exit( -1 );
	CopyMessageToClipboard();
	shouldBreak = AssertNotify( type, ASSERT_FIRST_OCCURANCE );
	isHandlingAssert = 0;
	if ( shouldBreak )
		DebugBreak();
}

bool QuitOnError()
{
	RefreshQuitOnErrorCondition();
	return shouldQuitOnError;
}

void OutOfMemory( const char *file, int line )
{
	Com_Printf( CON_CHANNEL_SYSTEM, "Out of memory: filename '%s', line %d\n", file, line );
	exit( -1 );
}

int marker_assertive;
