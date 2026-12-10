/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - entry point.
===========================================================================
*/
#include "cmdline.h"
#include "../common/q_shared.h"
#include <new>

void SL_Init( void );
bool Map_Read( const char *filename );
void Map_Write( const char *filename );
void Compile( int threads );

/*
=============
Com_Error
=============
*/
void Com_Error( errorParm_t code, const char *fmt, ... )
{
	enum { COM_ERROR_MESSAGE_CAPACITY = 65536 };
	char buffer[COM_ERROR_MESSAGE_CAPACITY];
	va_list argptr;

	va_start( argptr, fmt );
	_vsnprintf( buffer, sizeof( buffer ), fmt, argptr );
	ErrorMsg( "%s", buffer );
}

/*
=============
Sys_IsRenderThread
=============
*/
bool Sys_IsRenderThread( void )
{
	return false;
}

/*
=============
Sys_IsMainThread
=============
*/
bool Sys_IsMainThread( void )
{
	return true;
}

/*
=============
main
=============
*/
/* Dead-code reconstruction (not original source): Cod2rad_Init. Separates error-handler, command-line,
   and string-list initialization; inlined into main, leaving an unreferenced standalone copy. Its
   original name is not known. */
#line 50
static bool Cod2rad_Init(int argc, char **argv)
{
	SetErrorHandler(ErrorMsgV);
	if (!ParseCommandLine(argc, argv))
		return false;
	SL_Init();
	return true;
}

/* Dead-code reconstruction (not original source): Sys_InitMainThread. Empty main-thread platform hook
   retained as an unreferenced standalone copy. Its original name is not known. */
#line 62
void Sys_InitMainThread()
{
}

int main(int argc, char **argv)
{
	Sys_InitMainThread();
	try
	{
		unsigned long started = timeGetTime();
		if (!Cod2rad_Init(argc, argv))
			return 1;
		if (!Map_Read(options.mapFilename))
			return 1;
		Compile(options.threads);
		Map_Write(options.mapFilename);
		int elapsedSeconds = (timeGetTime() - started + 500) / 1000;
		int hours = elapsedSeconds / 3600;
		int minutes = (elapsedSeconds - hours * 3600) / 60;
		int seconds = elapsedSeconds % 60;
		printf("\nEntire light compile finished in ");
		if (hours)
			printf("%i hours ", hours);
		if (minutes)
			printf("%i minutes ", minutes);
		printf("%i seconds\n", seconds);
		return 0;
	}
	catch (std::bad_alloc)
	{
		ErrorMsg("Unhandled out of memory error");
		return 1;
	}
}
