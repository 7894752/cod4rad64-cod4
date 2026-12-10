#line 1 "C:\\trees\\cod3\\cod3src\\cod2rad\\cmdline.cpp"
/*
===========================================================================
cod2rad (Call of Duty 4 tools, 2007) - command line parsing.
===========================================================================
*/
#include "cmdline.h"
#include "threads.h"
#include "../src/universal/assertive.h"
#include "../common/targetplatform.h"
#include "../common/cmdlib.h"

options_t options;
enum { RAD_TRACE_COUNT_MIN = 16, RAD_TRACE_COUNT_MAX = 512 };

extern "C" void SetFileExtensionRoot( const char *root );
extern "C" const char *GetBspFileExtension( void );

/* Dead-code reconstruction (not original source): GetProcessorCountClamped. The shipped binary
   contains an unreferenced copy of this function; its original name is not known. */
#line 16
int GetProcessorCountClamped()
{
	SYSTEM_INFO info;
	GetSystemInfo(&info);
	int count = (int)info.dwNumberOfProcessors;
	if (count < 1)
		count = 1;
	else if (count > MAX_QUANTUM_THREADS)
		count = MAX_QUANTUM_THREADS;
	return count;
}

/*
=============
SetDefaultOptions
=============
*/
static void SetDefaultOptions()
{
	options.threads = GetProcessorCountClamped();
	options.modelShadows = true;
	options.improveGridQuantization = false;
	options.relight = true;
	options.saveRelight = true;
	options.supersampleAlphaCount = 4;
	options.superSample = 2;
	options.jitter = 0.75f;
	options.radiosityTraceCount = 32;
	options.doubleTraces = 64;
	rangeassert( options.radiosityTraceCount, RAD_TRACE_COUNT_MIN, RAD_TRACE_COUNT_MAX );
	options.traceFilter = 1;
	options.basisDirCount = 32;
	options.sunDirection[0] = 0.441835f;
	options.sunDirection[1] = 0.568070f;
	options.sunDirection[2] = 0.694313f;
	options.sunColor[0] = 0.7f;
	options.sunColor[1] = 0.7f;
	options.sunColor[2] = 0.7f;
	options.sunUnscatteredColor[0] = 0.7f;
	options.sunUnscatteredColor[1] = 0.7f;
	options.sunUnscatteredColor[2] = 0.7f;
	options.skyColor[0] = 0.3f;
	options.skyColor[1] = 0.3f;
	options.skyColor[2] = 0.3f;
	options.radiosityScaleSet = false;
	options.maxBounces = 32;
	options.radiosityScale = 1;
	options.gamma = 2.2f;
	options.mask = 65535;
	options.contrastGain = 0.3f;
	options.gridMaxColorError = 3.5f;
	options.verbose = false;
	options.quiet = false;
	options.warningLevel = 4;
	strcpy(options.baseGame, "main");
}

/* Dead-code reconstruction (not original source): SetFastOptions. The shipped binary contains an
   unreferenced copy of this function; its original name is not known. */
#line 72
void SetFastOptions()
{
	options.modelShadows = false;
	options.improveGridQuantization = false;
	options.superSample = 1;
	options.radiosityTraceCount = 16;
	options.doubleTraces = 32;
	rangeassert( options.radiosityTraceCount, RAD_TRACE_COUNT_MIN, RAD_TRACE_COUNT_MAX );
	options.basisDirCount = 16;
}

/* Dead-code reconstruction (not original source): SetExtraOptions. This command-line helper
   initializes the extra tool options. The shipped binary contains an unreferenced copy of this
   function; its original name is not known. */
#line 82
static void SetExtraOptions()
{
	options.modelShadows = true;
	options.improveGridQuantization = true;
	options.superSample = 4;
	options.radiosityTraceCount = 48;
	options.doubleTraces = 96;
	rangeassert( options.radiosityTraceCount, RAD_TRACE_COUNT_MIN, RAD_TRACE_COUNT_MAX );
	options.basisDirCount = 64;
}

#line 89
/*
=============
PCL_Integer
=============
*/
static int PCL_Integer( int argc, char **const argv, int *destination, int min, int max )
{
#line 109 "C:\\trees\\cod3\\cod3src\\cod2rad\\cmdline.cpp"
	assert( argc >= 1 );
	assert( min < max );
	if ( argc < 2 )
		ErrorMsg( "%s: missing argument\n", argv[0] );
	*destination = atoi( argv[1] );
	if ( *destination < min )
	{
		WarningMsg( 1, "%s: clamping to %i\n", argv[0], min );
		*destination = min;
	}
	else if ( *destination > max )
	{
		WarningMsg( 1, "%s: clamping to %i\n", argv[0], max );
		*destination = max;
	}
	return 2;
}

#line 113
/*
=============
PCL_Float
=============
*/
static int PCL_Float( int argc, char **const argv, float *destination, float min, float max )
{
	float value;

#line 133 "C:\\trees\\cod3\\cod3src\\cod2rad\\cmdline.cpp"
	assert( argc >= 1 );
	assert( min < max );
	if ( argc < 2 )
		ErrorMsg( "%s: missing argument\n", argv[0] );
	value = (float)atof( argv[1] );
	*destination = value;
	if ( value < min )
	{
		WarningMsg( 1, "%s: clamping to %g\n", argv[0], min );
		*destination = min;
	}
	else if ( value > max )
	{
		WarningMsg( 1, "%s: clamping to %g\n", argv[0], max );
		*destination = max;
	}
	return 2;
}

/*
=============
PCL_Verbose
=============
*/
static int PCL_Verbose( int argc, char **const argv )
{
	options.verbose = true;
	return 1;
}

/*
=============
PCL_Quiet
=============
*/
static int PCL_Quiet( int argc, char **const argv )
{
	options.quiet = true;
	return 1;
}

/*
=============
PCL_Warn
=============
*/
static int PCL_Warn( int argc, char **const argv )
{
	return PCL_Integer( argc, argv, &options.warningLevel, 0, 4 );
}

#line 217
/*
=============
PCL_TargetPlatform
=============
*/
static int PCL_TargetPlatform( int argc, char **const argv )
{
	PlatformSelect( argv[1] );
#line 236 "C:\\trees\\cod3\\cod3src\\cod2rad\\cmdline.cpp"
	assert( targetPlatform != PLATFORM_VOID );
	return 2;
}

/*
=============
PCL_Fast
=============
*/
static int PCL_Fast(int, char **const)
{
	SetFastOptions();
	return 1;
}

/*
=============
PCL_Extra
=============
*/
static int PCL_Extra(int, char **const)
{
	SetExtraOptions();
	return 1;
}

/*
=============
PCL_ModelShadow
=============
*/
static int PCL_ModelShadow( int argc, char **const argv )
{
	options.modelShadows = true;
	return 1;
}

/*
=============
PCL_NoModelShadow
=============
*/
static int PCL_NoModelShadow( int argc, char **const argv )
{
	options.modelShadows = false;
	return 1;
}

/*
=============
PCL_RadiosityTraces
=============
*/
static int PCL_RadiosityTraces(int argc, char **const argv)
{
	int consumed = PCL_Integer(argc, argv, &options.radiosityTraceCount, 16, 512);
	options.doubleTraces = 2 * options.radiosityTraceCount;
	return consumed;
}

/*
=============
PCL_RadiosityJitter
=============
*/
static int PCL_RadiosityJitter(int argc, char **const argv)
{
	return PCL_Float(argc, argv, &options.jitter, 0.0f, 1.0f);
}

/*
=============
PCL_SuperSample
=============
*/
static int PCL_SuperSampleAlpha(int argc, char **const argv)
{
	return PCL_Integer(argc, argv, &options.supersampleAlphaCount, 1, 31);
}

static int PCL_SuperSample(int argc, char **const argv)
{
	return PCL_Integer(argc, argv, &options.superSample, 1, 8);
}

/*
=============
PCL_RadiosityScale
=============
*/
static int PCL_TraceFilterLinear(int, char **const)
{
	options.traceFilter = 4;
	return 1;
}

static int PCL_TraceFilterPoint(int argc, char **const argv)
{
	options.traceFilter = 1;
	return 1;
}

static int PCL_MaxBounces(int argc, char **const argv)
{
	return PCL_Integer(argc, argv, &options.maxBounces, 1, 256);
}

static int PCL_RadiosityScale(int argc, char **const argv)
{
	options.radiosityScaleSet = true;
	return PCL_Float(argc, argv, &options.radiosityScale, 0.0f, 10.0f);
}

/*
=============
PCL_Gamma
=============
*/
static int PCL_Gamma(int argc, char **const argv)
{
	return PCL_Float(argc, argv, &options.gamma, 0.25f, 4.0f);
}

/*
=============
PCL_ContrastGain
=============
*/
static int PCL_ContrastGain(int argc, char **const argv)
{
	options.contrastGainSet = true;
	return PCL_Float(argc, argv, &options.contrastGain, 0.0f, 1.0f);
}

/*
=============
PCL_Threads
=============
*/
static int PCL_NoRelight(int, char **const)
{
	options.relight = false;
	options.saveRelight = false;
	return 1;
}

static int PCL_BasisDirCount(int argc, char **const argv)
{
	return PCL_Integer(argc, argv, &options.basisDirCount, 16, 256);
}

static int PCL_Threads(int argc, char **const argv)
{
	return PCL_Integer(argc, argv, &options.threads, 1, MAX_QUANTUM_THREADS);
}

/*
=============
DumpBoolOption
=============
*/
/* Dead-code reconstruction (not original source): DumpBoolOption. This command-line diagnostic helper
   prints a named Boolean option. The shipped binary contains an unreferenced copy of this function;
   its original name is not known. */
#line 397
static void DumpBoolOption( const char *name, bool value )
{
	PrintMsg( "%-30s %s\n", name, value ? "enabled" : "disabled" );
}

/*
=============
DumpIntOption
=============
*/
/* Dead-code reconstruction (not original source): DumpIntOption. This command-line diagnostic helper
   prints a named integer option. The shipped binary contains an unreferenced copy of this function;
   its original name is not known. */
#line 407
static void DumpIntOption( const char *name, int value )
{
	PrintMsg( "%-30s %i\n", name, value );
}

/*
=============
DumpFloatOption
=============
*/
/* Dead-code reconstruction (not original source): DumpFloatOption. This command-line diagnostic prints
   a named floating option. The shipped binary contains an unreferenced copy of this function; its
   original name is not known. */
#line 417
static void DumpFloatOption( const char *name, float value )
{
	PrintMsg( "%-30s %g\n", name, value );
}

/*
=============
PCL_DumpOptions
=============
*/
static int PCL_DumpOptions(int argc, char **const argv)
{
	DumpIntOption("number of threads:", options.threads);
	DumpFloatOption("radiosity scale:", options.radiosityScale);
	DumpFloatOption("contrast gain:", options.contrastGain);
	DumpFloatOption("gamma:", options.gamma);
	DumpIntOption("max bounces:", options.maxBounces);
	DumpIntOption("traces:", options.radiosityTraceCount);
	DumpFloatOption("jitter:", options.jitter);
	DumpIntOption("alpha super sampling:", options.supersampleAlphaCount);
	DumpIntOption("lightmap super sampling:", options.superSample);
	DumpBoolOption("linear filter radiosity traces:", options.traceFilter == 4);
	DumpBoolOption("model shadows:", options.modelShadows);
	DumpIntOption("basis direction count:", options.basisDirCount);
	DumpBoolOption("verbose messages:", options.verbose);
	return 1;
}

static const CmdlineOption cmdlineOptions[] =
{
	{ "-Verbose", "Turns on verbose prints", PCL_Verbose },
	{ "-Quiet", "Turns off progress counters (can be used with -Verbose)", PCL_Quiet },
	{ "-Warn", "Sets the warning level", PCL_Warn },
	{ "-Platform", "Target platform (pc, etc)", PCL_TargetPlatform },
	{ "-Fast", "Use fast presets for several options", PCL_Fast },
	{ "-Extra", "Use high-quality presets for several options", PCL_Extra },
	{ "-ModelShadow", "Allows model surfaces to cast shadows", PCL_ModelShadow },
	{ "-NoModelShadow", "Prevents model surfaces from casting shadows", PCL_NoModelShadow },
	{ "-Traces", "Number of traces to do from each sample point", PCL_RadiosityTraces },
	{ "-Jitter", "Breaks up aliasing from trace pattern (0 none, 1 max)", PCL_RadiosityJitter },
	{ "-SuperSampleAlpha", "Does N lookups to antialias each alpha mask test", PCL_SuperSampleAlpha },
	{ "-SuperSample", "Turns each sample into NxN samples instead", PCL_SuperSample },
	{ "-MaxBounces", "Stops radiosity after N bounces if it hasn't settled", PCL_MaxBounces },
	{ "-RadiosityScale", "Scales intensity of all bounced light; 1 is no change", PCL_RadiosityScale },
	{ "-TraceFilterLinear", "Linearly filter lightmap pixels hit by radiosity traces", PCL_TraceFilterLinear },
	{ "-TraceFilterPoint", "Point sample lightmap pixels hit by  radiosity traces", PCL_TraceFilterPoint },
	{ "-Gamma", "Gamma value assumed to be implicitly stored in textures", PCL_Gamma },
	{ "-ContrastGain", "Increase lighting contrast (0 no change, 1 max)", PCL_ContrastGain },
	{ "-NoRelight", "Disable optimization of using results from last compile", PCL_NoRelight },
	{ "-BasisDirCount", "Sample directions used to approximate lightmap pixel", PCL_BasisDirCount },
	{ "-Threads", "Allows using more or fewer threads than processors", PCL_Threads },
	{ "-DumpOptions", "Displays current settings of most parameters", PCL_DumpOptions },
};

/*
=============
PCL_Usage
=============
*/
void PCL_Usage( void )
{
	unsigned int i;

	PrintMsg( "USAGE: cod2rad [args] mapname, where args is 0 or more of the following.\n" );
	PrintMsg( "Options ignore capitalization; it is only present in the list for clarity.\n" );
	for ( i = 0; i < sizeof( cmdlineOptions ) / sizeof( cmdlineOptions[0] ); i++ )
		PrintMsg( "%-20s %s\n", cmdlineOptions[i].option, cmdlineOptions[i].description );
}

/*
=============
DispatchCommands_Internal
=============
*/
static bool DispatchCommands_Internal( int argc, char **const argvStart, int minArgs )
{
	char **argv;
	unsigned int i;
	int count;

	argv = argvStart;
	while ( argc > minArgs )
	{
		for ( i = 0; i < sizeof( cmdlineOptions ) / sizeof( cmdlineOptions[0] ); i++ )
		{
			if ( !stricmp( argv[0], cmdlineOptions[i].option ) )
			{
				count = cmdlineOptions[i].handler( argc, argv );
				if ( count <= 0 )
				{
					PCL_Usage();
					return false;
				}
				argc -= count;
				argv += count;
				break;
			}
		}
		if ( i == sizeof( cmdlineOptions ) / sizeof( cmdlineOptions[0] ) )
		{
			PCL_Usage();
			PrintMsg( "\n" );
			ErrorMsg( "Unknown argument '%s'\n", argv[0] );
		}
	}
	if ( argc != minArgs )
	{
		PCL_Usage();
		return false;
	}
	return true;
}

#line 443
/*
=============
ParseCommandLine
=============
*/
bool ParseCommandLine( int argc, char **argv )
{
	char executableDir[1024];
	char *slash;
	char *dot;

	SetDefaultOptions();
	strcpy( executableDir, argv[0] );
	slash = __max( strrchr( executableDir, '/' ), strrchr( executableDir, '\\' ) );
	if ( slash )
		*slash = 0;
#line 501 "C:\\trees\\cod3\\cod3src\\cod2rad\\cmdline.cpp"
	assert( argc >= 1 );
	argc--;
	argv++;
	if ( !argc )
	{
		PCL_Usage();
		return false;
	}

#line 469
	SetFileExtensionRoot( "d3d" );

	strcpy( options.mapFilename, argv[argc - 1] );
	slash = __max( strrchr( options.mapFilename, '/' ), strrchr( options.mapFilename, '\\' ) );
	dot = strrchr( options.mapFilename, '.' );
	if ( dot && ( !slash || dot > slash ) )
	{
		*dot = 0;
	}
	strcat( options.mapFilename, GetBspFileExtension() );

	if ( !DispatchCommands_Internal( argc, argv, 1 ) )
	{
		return false;
	}

	if ( !IsPlatformValid() )
	{
		return false;
	}

	if ( options.mapFilename[0] == '-' || options.mapFilename[0] == '?' )
	{
		return false;
	}

#line 537 "C:\\trees\\cod3\\cod3src\\cod2rad\\cmdline.cpp"
	assert( targetPlatform != PLATFORM_VOID );
	SetQdirFromPath( options.mapFilename );
	InitFileSystem( installDir, "", "" );
	return true;
}
