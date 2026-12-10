/*
===========================================================================
cod2rad (Call of Duty 4 tools, 2007) - command line options.
===========================================================================
*/
#ifndef CMDLINE_H
#define CMDLINE_H

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

struct options_t
{
	int threads;
	bool modelShadows;
	bool improveGridQuantization;
	bool saveRelight;
	bool relight;
	int supersampleAlphaCount;
	int superSample;
	float jitter;
	int radiosityTraceCount;
	int doubleTraces;
	int traceFilter;
	int basisDirCount;
	unsigned int mask;
	float gridMaxColorError;
	float sunDirection[3];
	float sunColor[3];
	float sunUnscatteredColor[3];
	float skyColor[3];
	float ambientColor[3];
	int sunPrimaryLightIndex;
	int maxBounces;
	float radiosityScale;
	float gamma;
	float contrastGain;
	bool radiosityScaleSet;
	bool contrastGainSet;
	bool verbose;
	bool quiet;
	int warningLevel;
	char mapFilename[256];
	char baseGame[64];
};

struct CmdlineOption
{
	const char *option;
	const char *description;
	int (*handler)( int argc, char **const argv );
};

extern options_t options;

void PrintMsg( const char *format, ... );
void WarningMsg( int level, const char *format, ... );
__declspec(noreturn) void ErrorMsgV( const char *format, va_list args );
void ErrorMsg( const char *format, ... );
void PrintMsecDuration( int milliseconds );
void BeginProgress( const char *label );
void SetProgress( int current, int total );
void UpdateProgress( int increment );
void EndProgress( void );

bool ParseCommandLine( int argc, char **const argv );
void PCL_Usage( void );

#endif
