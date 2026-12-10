#line 1 "C:\\trees\\cod3\\cod3src\\src\\script\\scr_stringlist.cpp"
/* CoD4 native script string table. */
#include <ctype.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include "../universal/assertive.h"
#include "../../common/q_shared.h"
#include "scr_stringlist.h"

enum { HASH_TABLE_SIZE = 20000, SL_FORMAT_BUFFER_CAPACITY = 128, MAX_LOWERCASE_STRING = 8192, SCR_SYS_GAME = 1 };
enum { HASH_STAT_FREE = 0, HASH_STAT_MOVABLE = 0x10000, HASH_STAT_HEAD = 0x20000, HASH_STAT_MASK = 0x30000 };
enum { HASH_NEXT_MASK = 0xFFFF };
#define SL_ADJUST_REF_COUNT(refString, delta) (int)((refString)->data += (delta))
enum { SL_USER_GAME = 1, SL_USER_TEMP = 2, SL_USER_XZONE = 4 };

struct RefString
{
    union
    {
        struct
        {
            unsigned int refCount : 16;
            unsigned int user : 8;
            unsigned int byteLen : 8;
        };
        volatile long data;
    };
    char str[1];
};

struct HashEntry
{
    unsigned int status_next;
    union
    {
        unsigned int prev;
        unsigned int str;
    } u;
};

struct __declspec(align(128)) scrStringGlob_t
{
    HashEntry hashTable[HASH_TABLE_SIZE];
    bool inited;
    HashEntry *nextFreeEntry;
};

static scrStringGlob_t scrStringGlob;
bool Sys_IsMainThread( void );


static RefString *GetRefString( unsigned int stringValue )
{
#line 154
	assert( stringValue );
	assert( stringValue * MT_NODE_SIZE < MT_SIZE );
	return (RefString *)( scrMemTreePub.mt_buffer + MT_NODE_SIZE * stringValue );
}

static RefString *GetRefString( const char *str )
{
#line 163
    assert( str >= scrMemTreePub.mt_buffer && str < scrMemTreePub.mt_buffer + MT_SIZE );
    return (RefString *)( str - offsetof(RefString, str) );
}

const char *SL_ConvertToString( unsigned int stringValue )
{
	return stringValue ? GetRefString( stringValue )->str : NULL;
}

const char *SL_ConvertToStringSafe( unsigned int stringValue )
{
    return stringValue ? GetRefString( stringValue )->str : "(NULL)";
}

const char *SL_DebugConvertToString( unsigned int stringValue )
{
    RefString *refStr;
    const char *str;
    int len;
    int i;
    if ( !stringValue )
        return "<NULL>";
    refStr = GetRefString( stringValue );
    len = ( refStr->byteLen - 1 ) & 0xFF;
    str = refStr->str;
    if ( str[len] )
        goto fail;
    for ( i = 0; i < len; ++i )
    {
        if ( !isprint( (unsigned char)str[i] ) )
            goto fail;
    }
    return str;
fail:
    return "<BINARY>";
}

static int SL_GetRefStringLen( RefString *refString )
{
	int len;

	for ( len = ( refString->byteLen - 1 ) & 0xFF; refString->str[len]; len += 256 )
		;
	return len;
}

int SL_GetStringLen( unsigned int stringValue )
{
#line 233
    assert( stringValue );
    return SL_GetRefStringLen( GetRefString( stringValue ) );
}

static unsigned int SL_ConvertFromRefString( RefString *refString )
{
    return ( (char *)refString - scrMemTreePub.mt_buffer ) / MT_NODE_SIZE;
}

unsigned int SL_ConvertFromString( const char *str )
{
#line 247
    assert( str );

    return SL_ConvertFromRefString( GetRefString( str ) );
}

static unsigned int GetHashCode( const char *str, unsigned int len )
{
    unsigned int hash;
    if ( len < 256 )
    {
        hash = 0;
        const char *p = str;
        while ( len )
        {
            hash = 31 * hash + *p++;
            --len;
        }
        return hash % ( HASH_TABLE_SIZE - 1 ) + 1;
    }
    return (len >> 2) % ( HASH_TABLE_SIZE - 1 ) + 1;
}

void SL_Init( void )
{
	unsigned int hash;
	unsigned int prev;
	HashEntry *entry;

#line 287
	assert( !scrStringGlob.inited );
	MT_Init();
#line 297
	assert( Sys_IsMainThread() );
	scrStringGlob.hashTable[0].status_next = 0;
	prev = 0;
	for ( hash = 1; hash < HASH_TABLE_SIZE; hash++ )
	{
#line 307
		assert( !(hash & HASH_STAT_MASK) );
		entry = &scrStringGlob.hashTable[hash];
		entry->status_next = 0;
		scrStringGlob.hashTable[prev].status_next |= hash;
		entry->u.prev = prev;
		prev = hash;
	}

	assert( !(scrStringGlob.hashTable[prev].status_next & HASH_NEXT_MASK) );
	scrStringGlob.hashTable[0].u.prev = prev;
	scrStringGlob.inited = true;
}

void SL_Shutdown( void )
{
    if ( scrStringGlob.inited )
        scrStringGlob.inited = false;
}

static unsigned int FindStringOfSize( const char *str, unsigned int len )
{
	unsigned int hash;
	HashEntry *entry;
	RefString *refStr;
	unsigned int stringValue;
	unsigned int prev;
	unsigned int index;
	HashEntry *newEntry;
	unsigned int byteLen;

#line 355
	assert( str );
	hash = GetHashCode( str, len );
	entry = &scrStringGlob.hashTable[hash];
#line 364
	assert( Sys_IsMainThread() );
	if ( (entry->status_next & HASH_STAT_MASK) == HASH_STAT_HEAD )
	{
		byteLen = (unsigned char)len;
		refStr = GetRefString( entry->u.str );
		if ( refStr->byteLen == byteLen && !memcmp( refStr->str, str, len ) )
		{
#line 374
			assert( (entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE );
			stringValue = entry->u.str;

			assert( refStr->str == SL_ConvertToString( stringValue ) );
			return stringValue;
		}
		prev = hash;
		index = entry->status_next & HASH_NEXT_MASK;
		for ( ;; )
		{
			newEntry = &scrStringGlob.hashTable[index];
			if ( newEntry == entry )
				break;
#line 391
			assert( (newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_MOVABLE );
			refStr = GetRefString( newEntry->u.str );
			if ( refStr->byteLen == byteLen && !memcmp( refStr->str, str, len ) )
			{
				scrStringGlob.hashTable[prev].status_next = (scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK) | (newEntry->status_next & HASH_NEXT_MASK);
				newEntry->status_next = (newEntry->status_next & HASH_STAT_MASK) | (entry->status_next & HASH_NEXT_MASK);
				entry->status_next = (entry->status_next & HASH_STAT_MASK) | index;
				stringValue = newEntry->u.str;
				newEntry->u.str = entry->u.str;
				entry->u.str = stringValue;

#line 404
				assert( (newEntry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE );
				assert( (entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE );

				assert( refStr->str == SL_ConvertToString( stringValue ) );
				return stringValue;
			}
			prev = index;
			index = newEntry->status_next & HASH_NEXT_MASK;
		}
	}
	return 0;
}

unsigned int SL_FindString( const char *str )
{
	return FindStringOfSize( str, strlen( str ) + 1 );
}

unsigned int SL_FindLowercaseString( const char *str )
{
    char lowercase[8192];
    int len;
    int i;
    len = strlen( str ) + 1;
    if ( len > MAX_LOWERCASE_STRING )
        return 0;
    for ( i = 0; i < len; ++i )
        lowercase[i] = tolower( str[i] );
    return FindStringOfSize( lowercase, len );
}

int SL_IsLowercaseString( unsigned int stringValue )
{
    const char *str;
#line 467
    assert( stringValue );
    str = SL_ConvertToString( stringValue );
    for ( ; *str; str++ )
    {
        if ( *str != (char)tolower(*str) )
            return 0;
    }
    return 1;
}

static void SL_AddUserInternal( RefString *refStr, unsigned int user )
{
	if ( !(refStr->user & user) )
	{
		refStr->data |= user << 16;
		SL_ADJUST_REF_COUNT( refStr, 1 );
	}
}

extern "C" void SL_AddUser( unsigned int stringValue, unsigned int user )
{
    SL_AddUserInternal( GetRefString( stringValue ), user );
}

extern "C" unsigned int SL_GetUser( unsigned int stringValue )
{
    return GetRefString( stringValue )->user;
}

extern "C" unsigned int SL_GetStringOfSize( const char *str, unsigned int user, unsigned int len, int type )
{
	unsigned int hash;
	HashEntry *entry;
	RefString *refStr;
	unsigned int stringValue;
	unsigned int prev;
	unsigned int index;
	HashEntry *newEntry;
	unsigned int newIndex;
	unsigned int next;
	unsigned int newNext;
	unsigned int byteLen;

#line 535
	assert( str );
	hash = GetHashCode( str, len );
	entry = &scrStringGlob.hashTable[hash];
	byteLen = (unsigned char)len;
#line 546
	assert( Sys_IsMainThread() );
	if ( (entry->status_next & HASH_STAT_MASK) == HASH_STAT_HEAD )
	{
		refStr = GetRefString( entry->u.str );
		if ( refStr->byteLen == byteLen && !memcmp( refStr->str, str, len ) )
		{
			SL_AddUserInternal( refStr, user );

#line 556
			assert( (entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE );
			stringValue = entry->u.str;

			assert( refStr->str == SL_ConvertToString( stringValue ) );
			return stringValue;
		}
		prev = hash;
		index = entry->status_next & HASH_NEXT_MASK;
		for ( ;; )
		{
			newEntry = &scrStringGlob.hashTable[index];
			if ( newEntry == entry )
				break;
#line 573
			assert( (newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_MOVABLE );
			refStr = GetRefString( newEntry->u.str );
			if ( refStr->byteLen == byteLen && !memcmp( &refStr->str[0], str, len ) )
			{
				scrStringGlob.hashTable[prev].status_next = (scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK) | (newEntry->status_next & HASH_NEXT_MASK);
				newEntry->status_next = (newEntry->status_next & HASH_STAT_MASK) | (entry->status_next & HASH_NEXT_MASK);
				entry->status_next = (entry->status_next & HASH_STAT_MASK) | index;
				stringValue = newEntry->u.str;
				newEntry->u.str = entry->u.str;
				entry->u.str = stringValue;
				SL_AddUserInternal( refStr, user );

#line 588
				assert( (newEntry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE );
				assert( (entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE );

				assert( refStr->str == SL_ConvertToString( stringValue ) );
				return stringValue;
			}
			prev = index;
			index = newEntry->status_next & HASH_NEXT_MASK;
		}
		newIndex = scrStringGlob.hashTable[0].status_next;
		if ( !newIndex )
			Com_Error( ERR_DROP, "exceeded maximum number of script strings (increase STRINGLIST_SIZE)\n" );
		stringValue = MT_AllocIndex( len + offsetof(RefString, str), type );
		newEntry = &scrStringGlob.hashTable[newIndex];

#line 618
		assert( (newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_FREE );
		next = newEntry->status_next & HASH_NEXT_MASK;
		scrStringGlob.hashTable[0].status_next = next;
		scrStringGlob.hashTable[next].u.prev = 0;
		newEntry->status_next = (entry->status_next & HASH_NEXT_MASK) | HASH_STAT_MOVABLE;
		entry->status_next = (entry->status_next & HASH_STAT_MASK) | (newIndex & HASH_NEXT_MASK);
		newEntry->u.str = entry->u.str;
	}
	else
	{
		if ( (entry->status_next & HASH_STAT_MASK) == HASH_STAT_FREE )
		{
			stringValue = MT_AllocIndex( len + offsetof(RefString, str), type );
			prev = entry->u.prev;
			next = entry->status_next & HASH_NEXT_MASK;
			scrStringGlob.hashTable[prev].status_next = (scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK) | next;
			scrStringGlob.hashTable[next].u.prev = prev;
		}
		else
		{
#line 644
			assert( (entry->status_next & HASH_STAT_MASK) == HASH_STAT_MOVABLE );
			next = entry->status_next & HASH_NEXT_MASK;
			for ( prev = next; (scrStringGlob.hashTable[prev].status_next & HASH_NEXT_MASK) != hash;
				  prev = scrStringGlob.hashTable[prev].status_next & HASH_NEXT_MASK )
				;

#line 651
			assert( prev );
			newIndex = scrStringGlob.hashTable[0].status_next;
			if ( !newIndex )
				Com_Error( ERR_DROP, "exceeded maximum number of script strings\n" );
			stringValue = MT_AllocIndex( len + offsetof(RefString, str), type );
			newEntry = &scrStringGlob.hashTable[newIndex];

#line 666
			assert( (newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_FREE );
			newNext = newEntry->status_next & HASH_NEXT_MASK;
			scrStringGlob.hashTable[0].status_next = newNext;
			scrStringGlob.hashTable[newNext].u.prev = 0;
			scrStringGlob.hashTable[prev].status_next = (scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK) | newIndex;
			newEntry->status_next = next | HASH_STAT_MOVABLE;
			newEntry->u.str = entry->u.str;
		}

#line 678
		assert( !(hash & HASH_STAT_MASK) );
		entry->status_next = hash | HASH_STAT_HEAD;
	}

	assert( stringValue );
	entry->u.str = stringValue;
	refStr = GetRefString( stringValue );
	memcpy( refStr->str, str, len );
	refStr->user = user;

#line 689
	assert( refStr->user == user );
	refStr->refCount = 1;
	refStr->byteLen = byteLen;

#line 701
	assert( (entry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE );
	assert( refStr->str == SL_ConvertToString( stringValue ) );
	return stringValue;
}

extern "C" unsigned int SL_GetString_( const char *str, unsigned int user, int type )
{
	size_t len = strlen( str );
	return SL_GetStringOfSize( str, user, len + 1, type );
}

unsigned int SL_GetString( const char *str, unsigned int user )
{
    return SL_GetString_( str, user, MT_TYPE_EXTERNAL );
}

static unsigned int GetLowercaseStringOfSize( const char *str, unsigned int user, unsigned int len, int type )
{
    char newStr[8192];
    unsigned int i;
    if ( len > sizeof(newStr) )
    {
        Com_Error( ERR_DROP, "max string length exceeded: \"%s\"", str );
        return 0;
    }
    for ( i = 0; i < len; i++ )
        newStr[i] = tolower( str[i] );
    return SL_GetStringOfSize( newStr, user, len, type );
}

unsigned int SL_GetLowercaseString_( const char *str, unsigned int user, int type )
{
    return GetLowercaseStringOfSize( str, user, strlen(str) + 1, type );
}

unsigned int SL_GetLowercaseString( const char *str, unsigned int user )
{
    return SL_GetLowercaseString_( str, user, MT_TYPE_EXTERNAL );
}


extern "C" void SL_TransferRefToUser( unsigned int stringValue, unsigned int user )
{
    RefString *refStr;

    refStr = GetRefString( stringValue );
    if ( refStr->user & user )
    {
#line 803
        assertWithString( refStr->refCount > 1, SL_DebugConvertToString( stringValue ) );
        SL_ADJUST_REF_COUNT( refStr, -1 );
    }
    else
    {
        refStr->data |= user << 16;
    }
}

void SL_AddRefToString( unsigned int stringValue )
{
    RefString *refStr;
    refStr = GetRefString( stringValue );
    SL_ADJUST_REF_COUNT( refStr, 1 );
}

static void SL_FreeString( unsigned int stringValue, RefString *refStr, unsigned int len )
{
	HashEntry *entry;
	HashEntry *newEntry;
	unsigned int index;
	unsigned int newIndex;
	unsigned int newNext;
	unsigned int prev;
	char *str;

	str = refStr->str;
	index = GetHashCode( str, len );
	entry = &scrStringGlob.hashTable[index];
#line 890
	assert( Sys_IsMainThread() );
	assert( !refStr->refCount );

#line 894
	assertWithString( !refStr->user, SL_DebugConvertToString( stringValue ) );
	MT_FreeIndex( stringValue, len + offsetof(RefString, str) );

#line 898
	assertWithInt( (entry->status_next & HASH_STAT_MASK) == HASH_STAT_HEAD, entry->status_next );
	newIndex = entry->status_next & HASH_NEXT_MASK;
	newEntry = &scrStringGlob.hashTable[newIndex];
	if ( entry->u.str == stringValue )
	{
		if ( newEntry != entry )
		{
			entry->status_next = (newEntry->status_next & HASH_NEXT_MASK) | HASH_STAT_HEAD;
			entry->u.str = newEntry->u.str;
			scrStringGlob.nextFreeEntry = entry;
		}
		else
		{
			newEntry = entry;
			newIndex = index;
		}
	}
	else
	{
		prev = index;
		for ( ;; )
		{

			assert( newEntry != entry );
			assert( (newEntry->status_next & HASH_STAT_MASK) == HASH_STAT_MOVABLE );
			if ( newEntry->u.str == stringValue )
				break;
			prev = newIndex;
			newIndex = newEntry->status_next & HASH_NEXT_MASK;
			newEntry = &scrStringGlob.hashTable[newIndex];
		}
		scrStringGlob.hashTable[prev].status_next = (scrStringGlob.hashTable[prev].status_next & HASH_STAT_MASK) | (newEntry->status_next & HASH_NEXT_MASK);
	}

#line 936
	assert( (newEntry->status_next & HASH_STAT_MASK) != HASH_STAT_FREE );
	newNext = scrStringGlob.hashTable[0].status_next;

	assert( (newNext & HASH_STAT_MASK) == HASH_STAT_FREE );
	newEntry->status_next = newNext;
	newEntry->u.prev = 0;
	scrStringGlob.hashTable[newNext].u.prev = newIndex;
	scrStringGlob.hashTable[0].status_next = newIndex;
}

void SL_RemoveRefToStringOfSize( unsigned int stringValue, unsigned int len )
{
	RefString *refStr;

	refStr = GetRefString( stringValue );
	if ( !(SL_ADJUST_REF_COUNT( refStr, -1 ) & 0xFFFF) )
		SL_FreeString( stringValue, refStr, len );
}

unsigned int Scr_AllocString( const char *str, int sys )
{
#line 1030
    assert( sys == SCR_SYS_GAME );
    return SL_GetString( str, SL_USER_GAME );
}

unsigned int SL_GetStringForFloat( float f )
{
	char tempString[SL_FORMAT_BUFFER_CAPACITY];

	sprintf( tempString, "%g", f );
	return SL_GetString_( tempString, 0, MT_TYPE_SCRIPT_STRING );
}

unsigned int SL_GetStringForInt( int i )
{
	char tempString[SL_FORMAT_BUFFER_CAPACITY];

	sprintf( tempString, "%i", i );
	return SL_GetString_( tempString, 0, MT_TYPE_SCRIPT_STRING );
}

unsigned int SL_GetStringForVector( const float *v )
{
    char tempString[SL_FORMAT_BUFFER_CAPACITY];
    sprintf( tempString, "(%g, %g, %g)", v[0], v[1], v[2] );
    return SL_GetString_( tempString, 0, MT_TYPE_SCRIPT_STRING );
}

void SL_ShutdownSystem( unsigned int user )
{
    unsigned int hash;
    HashEntry *entry;
    RefString *refStr;
#line 1069
    assert( user );
#line 1074
    assert( Sys_IsMainThread() );
    for ( hash = 1; hash < HASH_TABLE_SIZE; hash++ )
    {
        for ( ; ; )
        {
            entry = &scrStringGlob.hashTable[hash];
            if ( !(entry->status_next & HASH_STAT_MASK) )
                break;
            refStr = GetRefString( entry->u.str );
            if ( !(refStr->user & user) )
                break;
            refStr->user &= ~user;
            scrStringGlob.nextFreeEntry = NULL;
            SL_RemoveRefToString( entry->u.str );
            if ( !scrStringGlob.nextFreeEntry )
                break;
        }
    }
}

void Scr_ShutdownGameStrings( void )
{
    SL_ShutdownSystem( SL_USER_GAME );
}

extern "C" unsigned int SL_ConvertToLowercase( unsigned int stringValue, unsigned int user, int type )
{
    char newStr[8192];
    unsigned int len;
    unsigned int i;
    const char *str;
    unsigned int newStringValue;
    len = SL_GetStringLen( stringValue ) + 1;
    if ( len > sizeof(newStr) )
        return stringValue;
    str = SL_ConvertToString( stringValue );
    for ( i = 0; i < len; i++ )
        newStr[i] = tolower( str[i] );
    newStringValue = SL_GetStringOfSize( newStr, user, len, type );
    SL_RemoveRefToString( stringValue );
    return newStringValue;
}

void SL_TransferSystem( unsigned int from, unsigned int to )
{
    unsigned int hash;
    HashEntry *entry;
    RefString *refStr;
#line 1113
    assert( from );
    assert( to );
#line 1119
    assert( Sys_IsMainThread() );
    for ( hash = 1; hash < HASH_TABLE_SIZE; hash++ )
    {
        entry = &scrStringGlob.hashTable[hash];
        if ( entry->status_next & HASH_STAT_MASK )
        {
            refStr = GetRefString( entry->u.str );
            if ( refStr->user & from )
                refStr->user = (refStr->user & ~from) | to;
        }
    }
}

static void CreateCanonicalFilename( char *newFilename, const char *filename, int count )
{
    unsigned int c;
#line 1146
    assert( count );
    do
    {
        do
        {
            c = *filename++;
        } while ( c == '\\' || c == '/' );
        while ( c >= ' ' )
        {
            *newFilename++ = tolower( c );
            if ( !--count )
                Com_Error( ERR_DROP, "Filename '%s' exceeds maximum length of %d", filename, count );
            if ( c == '/' )
                break;
            c = *filename++;
            if ( c == '\\' )
                c = '/';
        }
    } while ( c );
    *newFilename = '\0';
}

unsigned int Scr_CreateCanonicalFilename( const char *filename )
{
    char newFilename[1024];
    CreateCanonicalFilename( newFilename, filename, sizeof(newFilename) );
    return SL_GetString_( newFilename, 0, MT_TYPE_TEMP );
}

void SL_RemoveRefToString( unsigned int stringValue )
{
	RefString *refStr = GetRefString( stringValue );
	unsigned int len = SL_GetRefStringLen( refStr ) + 1;
	SL_RemoveRefToStringOfSize( stringValue, len );
}

void Scr_SetString( unsigned short *to, unsigned int from )
{
    if ( from )
        SL_AddRefToString( from );
    if ( *to )
        SL_RemoveRefToString( *to );
    *to = from;
}

void Scr_SetStringFromCharString( unsigned short *to, const char *from )
{
    if ( *to )
        SL_RemoveRefToString( *to );
    *to = SL_GetString( from, 0 );
}

int marker_scr_stringlist;
