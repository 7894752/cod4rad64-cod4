/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - console output and progress counters.
===========================================================================
*/
#include "cmdline.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"

struct ProgressGlob
{
	unsigned long startTime;
	int current;
	int total;
	int nextPrintTime;
	int lastTenths;
};

static ProgressGlob g_progress;

/*
=============
PrintMsg
=============
*/
/* Dead-code reconstruction (not original source): VerboseMsg. Prints formatted diagnostic output and
   flushes stdout when options.verbose is set. The shipped binary contains an unreferenced copy of
   this function; its original name is not known. */
void VerboseMsg( const char *fmt, ... )
{
	if ( options.verbose )
	{
		va_list args;
		va_start( args, fmt );
		vprintf( fmt, args );
		fflush( stdout );
	}
}

void PrintMsg( const char *format, ... )
{
	va_list args;

	va_start( args, format );
	vprintf( format, args );
	fflush( stdout );
	va_end( args );
}

/*
=============
WarningMsg
=============
*/
void WarningMsg( int level, const char *format, ... )
{
	va_list args;

	if ( level <= options.warningLevel )
	{
		va_start( args, format );
		vprintf( format, args );
		fflush( stdout );
		va_end( args );
	}
}

/*
=============
ErrorMsgV
=============
*/
void ErrorMsgV( const char *format, va_list args )
{
	printf( "\n" );
	vprintf( format, args );
	if ( format[strlen( format ) - 1] != '\n' )
		printf( "\n" );
	fflush( stdout );
	exit( -1 );
}

/*
=============
ErrorMsg
=============
*/
void ErrorMsg( const char *format, ... )
{
	va_list args;

	va_start( args, format );
	ErrorMsgV( format, args );
	va_end( args );
}

/*
=============
PrintMsecDuration
=============
*/
void PrintMsecDuration( int milliseconds )
{
	int seconds;
	int hours;
	int minutes;

	seconds = ( milliseconds + 500 ) / 1000;
	hours = seconds / 3600;
	seconds -= hours * 3600;
	minutes = seconds / 60;
	seconds -= minutes * 60;
	if ( hours )
		PrintMsg( "%i:%02i:%02i", hours, minutes, seconds );
	else if ( minutes )
		PrintMsg( "%i:%02i", minutes, seconds );
	else
		PrintMsg( "%i seconds", seconds );
}

#line 92
/*
=============
UpdateProgressPrint
=============
*/
void UpdateProgressPrint( void )
{
	float percent;
	int tenths;
	int elapsed;

	if ( options.quiet || !g_progress.total )
		return;
	percent = g_progress.current * 100.0f / g_progress.total;
	tenths = ftol( percent * 10.0f );
	if ( g_progress.lastTenths == tenths )
		return;
	g_progress.lastTenths = tenths;
	elapsed = timeGetTime() - g_progress.startTime;
	if ( elapsed < g_progress.nextPrintTime )
		return;
	g_progress.nextPrintTime = elapsed + 500;
	PrintMsg( "%i.%i%% complete", tenths / 10, tenths % 10 );
	PrintMsg( ", " );
	PrintMsecDuration( elapsed );
	PrintMsg( " done, " );
	PrintMsecDuration( (int)( ( elapsed / percent ) * ( 100.0f - percent ) ) );
	PrintMsg( " remaining               " );
	PrintMsg( "\r" );
}

/*
=============
BeginProgress
=============
*/
void BeginProgress( const char *label )
{
	g_progress.current = 0;
	g_progress.total = 1;
	g_progress.startTime = timeGetTime();
	g_progress.nextPrintTime = 2000;
	g_progress.lastTenths = 0;
	PrintMsg( "----------------------------------------\n%s\n", label );
	UpdateProgressPrint();
}

/*
=============
SetProgress
=============
*/
void SetProgress( int current, int total )
{
	g_progress.current = current;
	g_progress.total = total;
	UpdateProgressPrint();
}

/*
=============
UpdateProgress
=============
*/
void UpdateProgress( int increment )
{
	if ( g_progress.total )
	{
		g_progress.current += increment;
		UpdateProgressPrint();
	}
}

/*
=============
EndProgress
=============
*/
void EndProgress( void )
{
	int elapsed;

	elapsed = timeGetTime() - g_progress.startTime;
	PrintMsg( "Finished in " );
	PrintMsecDuration( elapsed );
	PrintMsg( ".                                                 \n" );
	g_progress.current = 0;
	g_progress.total = 0;
}
