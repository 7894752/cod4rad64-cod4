#include "../src/universal/assertive.h"
#include <stdio.h>
#include <string.h>
#include "targetplatform.h"

extern "C" void Error( const char *error, ... );

const char *platformNames[PLATFORM_COUNT] = { 0, "pc", "xenon", "ps3" };
int targetPlatform = PLATFORM_VOID;

/*
=============
PlatformSelect
=============
*/
int PlatformSelect( const char *name )
{
#line 24 "C:\\trees\\cod3\\cod3src\\common\\targetplatform.cpp"
    assert( name );
    for ( int i = 0; i < PLATFORM_COUNT; ++i )
    {
        if ( platformNames[i] && !stricmp( name, platformNames[i] ) )
        {
            if ( targetPlatform != PLATFORM_VOID && targetPlatform != i )
            {
                Error( "Error: Target platform already set as %s, trying to set again as %s\n",
                    platformNames[targetPlatform], platformNames[i] );
                return 0;
            }
            targetPlatform = i;
            return 1;
        }
    }
    return 0;
}

/*
=============
ListPlatformCmdLineOptions
=============
*/
void ListPlatformCmdLineOptions()
{
    for ( int i = 0; i < PLATFORM_COUNT; ++i )
    {
        const char *value = platformNames[i];
        if ( value )
            printf( "  %s\n", value );
    }
}

/*
=============
IsPlatformValid
=============
*/
int IsPlatformValid()
{
    if ( targetPlatform != PLATFORM_VOID )
        return 1;
    printf( "No platform specified.  '-platform' must be set using one of the following:\n" );
    ListPlatformCmdLineOptions();
    return 0;
}
