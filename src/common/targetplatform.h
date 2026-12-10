/*
===========================================================================
Target platform selection.
===========================================================================
*/
#ifndef __TARGETPLATFORM_H__
#define __TARGETPLATFORM_H__

enum
{
    PLATFORM_VOID,
    PLATFORM_PC,
    PLATFORM_XENON,
    PLATFORM_PS3,
    PLATFORM_COUNT
};

#ifdef __cplusplus
extern "C" {
#endif

extern const char *platformNames[PLATFORM_COUNT];
extern int targetPlatform;

int PlatformSelect( const char *name );
int IsPlatformValid( void );

#ifdef __cplusplus
}
#endif

void ListPlatformCmdLineOptions( void );

#endif
