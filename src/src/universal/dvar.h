/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2008) - console variable declarations.
===========================================================================
*/

#ifndef __DVAR_H__
#define __DVAR_H__

#define DVAR_ARCHIVE			(1 << 0)
#define DVAR_USERINFO			(1 << 1)
#define DVAR_SERVERINFO			(1 << 2)
#define DVAR_SYSTEMINFO			(1 << 3)
#define DVAR_INIT				(1 << 4)
#define DVAR_LATCH				(1 << 5)
#define DVAR_ROM				(1 << 6)
#define DVAR_CHEAT				(1 << 7)
#define DVAR_CHANGEABLE_RESET	(1 << 9)
#define DVAR_SAVED				(1 << 12)
#define DVAR_SYS_EXE			(1 << 12)
#define DVAR_SYS_GFX_DLL		(1 << 13)
#define DVAR_SYS_EXTERNAL		(1 << 14)
#define DVAR_SYS_MASK			(DVAR_SYS_EXE | DVAR_SYS_GFX_DLL | DVAR_SYS_EXTERNAL)
#define DVAR_EXTERNAL			(1 << 14)
#define DVAR_AUTOEXEC			(1 << 15)

enum DvarSetSource
{
	DVAR_SOURCE_INTERNAL,
	DVAR_SOURCE_EXTERNAL,
	DVAR_SOURCE_SCRIPT,
	DVAR_SOURCE_DEVGUI
};

enum
{
	DVAR_TYPE_BOOL,
	DVAR_TYPE_FLOAT,
	DVAR_TYPE_FLOAT_2,
	DVAR_TYPE_FLOAT_3,
	DVAR_TYPE_FLOAT_4,
	DVAR_TYPE_INT,
	DVAR_TYPE_ENUM,
	DVAR_TYPE_STRING,
	DVAR_TYPE_COLOR,
	DVAR_TYPE_COUNT
};

struct DvarValueStringBuf
{
	const char *pad;
	char string[12];
};

union DvarValue
{
	bool enabled;
	int integer;
	unsigned int unsignedInt;
	float value;
	float vector[4];
	const char *string;
	DvarValueStringBuf stringBuf;
	unsigned char color[4];
};

union DvarLimits
{
	struct
	{
		int stringCount;
		const char **strings;
	} enumeration;
	struct
	{
		int min;
		int max;
	} integer;
	struct
	{
		float min;
		float max;
	} value;
	struct
	{
		float min;
		float max;
	} vector;
};

struct dvar_s
{
	const char *name;
	const char *description;
	unsigned short flags;
	unsigned char type;
	bool modified;
	DvarValue current;
	DvarValue latched;
	DvarValue reset;
	DvarLimits domain;
	dvar_s *hashNext;
};

void Dvar_SetInAutoExec( bool inAutoExec );
bool Dvar_IsSystemActive( void );
bool Dvar_IsValidName( const char *dvarName );
const char *Dvar_EnumToString( const dvar_s *dvar );
const char *Dvar_IndexStringToEnumString( const dvar_s *dvar, const char *indexString );
const char *Dvar_DisplayableValue( const dvar_s *dvar );
const char *Dvar_DisplayableResetValue( const dvar_s *dvar );
const char *Dvar_DisplayableLatchedValue( const dvar_s *dvar );
bool Dvar_ValueInDomain( unsigned char type, DvarValue value, DvarLimits domain );
const char *Dvar_DomainToString( unsigned char type, DvarLimits domain, char *outBuffer, int outBufferLen );
const char *Dvar_DomainToString_GetLines( unsigned char type, DvarLimits domain, char *outBuffer, int outBufferLen, int *outLineCount );
void Dvar_PrintDomain( unsigned char type, DvarLimits domain );
bool Dvar_HasLatchedValue( const dvar_s *dvar );
bool Dvar_IsAtDefaultValue( const dvar_s *dvar );
const dvar_s *Dvar_FindVar( const char *dvarName );
void Dvar_ClearModified( const dvar_s *dvar );
void Dvar_SetModified( const dvar_s *dvar );
void Dvar_UpdateEnumDomain( const dvar_s *dvar, const char *stringTable[] );
bool Dvar_GetBool( const char *dvarName );
int Dvar_GetInt( const char *dvarName );
float Dvar_GetFloat( const char *dvarName );
const float *Dvar_GetFloat2( const char *dvarName );
const float *Dvar_GetFloat3( const char *dvarName );
const float *Dvar_GetFloat4( const char *dvarName );
const char *Dvar_GetString( const char *dvarName );
const char *Dvar_GetVariantString( const char *dvarName );
void Dvar_GetUnpackedColor( const dvar_s *dvar, float expandedColor[4] );
void Dvar_GetUnpackedColorByName( const char *dvarName, float expandedColor[4] );
void Dvar_Shutdown( void );
void Dvar_Unregister( const dvar_s *dvar, int sysFlag );
void Dvar_UnregisterSystem( int sysFlag );
void Dvar_ChangeResetValue( const dvar_s *dvar, DvarValue value );
void Dvar_MakeLatchedValueCurrent( const dvar_s *dvar );
void Dvar_ClearLatchedValue( const dvar_s *dvar );
const dvar_s *Dvar_RegisterBool( const char *dvarName, bool value, unsigned short flags, const char *description );
const dvar_s *Dvar_RegisterInt( const char *dvarName, int value, int min, int max, unsigned short flags, const char *description );
const dvar_s *Dvar_RegisterFloat( const char *dvarName, float value, float min, float max, unsigned short flags, const char *description );
const dvar_s *Dvar_RegisterVec2( const char *dvarName, float x, float y, float min, float max, unsigned short flags, const char *description );
const dvar_s *Dvar_RegisterVec3( const char *dvarName, float x, float y, float z, float min, float max, unsigned short flags, const char *description );
const dvar_s *Dvar_RegisterVec4( const char *dvarName, float x, float y, float z, float w, float min, float max, unsigned short flags, const char *description );
const dvar_s *Dvar_RegisterString( const char *dvarName, const char *value, unsigned short flags, const char *description );
const dvar_s *Dvar_RegisterEnum( const char *dvarName, const char *valueList[], int defaultIndex, unsigned short flags, const char *description );
const dvar_s *Dvar_RegisterColor( const char *dvarName, float r, float g, float b, float a, unsigned short flags, const char *description );
void Dvar_SetBoolFromSource( const dvar_s *dvar, bool value, DvarSetSource source );
void Dvar_SetIntFromSource( const dvar_s *dvar, int value, DvarSetSource source );
void Dvar_SetFloatFromSource( const dvar_s *dvar, float value, DvarSetSource source );
void Dvar_SetVec2FromSource( const dvar_s *dvar, float x, float y, DvarSetSource source );
void Dvar_SetVec3FromSource( const dvar_s *dvar, float x, float y, float z, DvarSetSource source );
void Dvar_SetVec4FromSource( const dvar_s *dvar, float x, float y, float z, float w, DvarSetSource source );
void Dvar_SetColorFromSource( const dvar_s *dvar, float r, float g, float b, float a, DvarSetSource source );
void Dvar_SetBool( const dvar_s *dvar, bool value );
void Dvar_SetInt( const dvar_s *dvar, int value );
void Dvar_SetFloat( const dvar_s *dvar, float value );
void Dvar_SetVec2( const dvar_s *dvar, float x, float y );
void Dvar_SetVec3( const dvar_s *dvar, float x, float y, float z );
void Dvar_SetVec4( const dvar_s *dvar, float x, float y, float z, float w );
void Dvar_SetString( const dvar_s *dvar, const char *value );
void Dvar_SetColor( const dvar_s *dvar, float r, float g, float b, float a );
void Dvar_SetFromString( const dvar_s *dvar, const char *string );
void Dvar_SetBoolByName( const char *dvarName, bool value );
void Dvar_SetIntByName( const char *dvarName, int value );
void Dvar_SetFloatByName( const char *dvarName, float value );
void Dvar_SetVec2ByName( const char *dvarName, float x, float y );
void Dvar_SetVec3ByName( const char *dvarName, float x, float y, float z );
void Dvar_SetVec4ByName( const char *dvarName, float x, float y, float z, float w );
void Dvar_SetStringByName( const char *dvarName, const char *value );
void Dvar_SetColorByName( const char *dvarName, float r, float g, float b, float a );
const dvar_s *Dvar_SetFromStringByNameFromSource( const char *dvarName, const char *string, DvarSetSource source );
void Dvar_SetFromStringByName( const char *dvarName, const char *string );
void Dvar_SetCommand( const char *dvarName, const char *string );
void Dvar_AddFlags( const dvar_s *dvar, int flags );
void Dvar_Reset( const dvar_s *dvar, DvarSetSource setSource );
void Dvar_SetCheatState( void );
void Dvar_Init( void );
bool Dvar_AnyLatchedValues( void );
int Dvar_SerializeDvars( char *buf, unsigned int flags );
void Dvar_DeserializeDvars( const char *buf, int len );
void Dvar_ResetDvars( unsigned int filter, DvarSetSource setSource );
int Com_SaveDvarsToBuffer( const char *dvarnames[], unsigned int numDvars, char *buffer, unsigned int bufsize );
int Com_LoadDvarsFromBuffer( const char *dvarnames[], unsigned int numDvars, const char *buffer, const char *filename );

const dvar_s *Dvar_GetAtIndex( int index );
void Dvar_GetVec3( const char *dvarName, float *result );
extern int dvar_modifiedFlags;

#endif
