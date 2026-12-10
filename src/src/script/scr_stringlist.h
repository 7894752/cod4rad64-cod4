/* CoD4 native script string-table interface. */
#ifndef SCR_STRINGLIST_H
#define SCR_STRINGLIST_H

#include "scr_memorytree.h"

void SL_Init( void );
void SL_Shutdown( void );
const char *SL_ConvertToString( unsigned int stringValue );
const char *SL_ConvertToStringSafe( unsigned int stringValue );
const char *SL_DebugConvertToString( unsigned int stringValue );
int SL_GetStringLen( unsigned int stringValue );
unsigned int SL_ConvertFromString( const char *str );
unsigned int SL_FindString( const char *str );
unsigned int SL_FindLowercaseString( const char *str );
int SL_IsLowercaseString( unsigned int stringValue );
extern "C" void SL_AddUser( unsigned int stringValue, unsigned int user );
extern "C" unsigned int SL_GetUser( unsigned int stringValue );
extern "C" unsigned int SL_GetStringOfSize( const char *str, unsigned int user, unsigned int len, int type );
extern "C" unsigned int SL_GetString_( const char *str, unsigned int user, int type );
unsigned int SL_GetString( const char *str, unsigned int user );
unsigned int SL_GetLowercaseString_( const char *str, unsigned int user, int type );
unsigned int SL_GetLowercaseString( const char *str, unsigned int user );
extern "C" void SL_TransferRefToUser( unsigned int stringValue, unsigned int user );
void SL_CheckExists( unsigned int stringValue );
void SL_AddRefToString( unsigned int stringValue );
void SL_RemoveRefToStringOfSize( unsigned int stringValue, unsigned int len );
void SL_RemoveRefToString( unsigned int stringValue );
unsigned int Scr_AllocString( const char *str, int sys );
unsigned int SL_GetStringForFloat( float f );
unsigned int SL_GetStringForInt( int i );
unsigned int SL_GetStringForVector( const float *v );
void SL_TransferSystem( unsigned int from, unsigned int to );
unsigned int Scr_CreateCanonicalFilename( const char *filename );
void Scr_SetString( unsigned short *to, unsigned int from );
void Scr_SetStringFromCharString( unsigned short *to, const char *from );
void SL_ShutdownSystem( unsigned int user );
void Scr_ShutdownGameStrings( void );
extern "C" unsigned int SL_ConvertToLowercase( unsigned int stringValue, unsigned int user, int type );

#endif
