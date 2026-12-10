/* Universal assertion support. Diagnostics carry source location, category and message. */

#ifndef __ASSERTIVE_H__
#define __ASSERTIVE_H__

#ifdef __cplusplus
extern "C" {
#endif

int MyAssertHandler( const char *expr, const char *filename, int line, int type, int fatal );
void Assert_MyHandler( const char *filename, int line, int type, const char *format, ... );
extern int alwaysfails;
__declspec(dllimport) void __stdcall DebugBreak( void );

#ifdef __cplusplus
}
#endif
char *va( const char *format, ... );

/* Variadic assertion interface. */
#define iassert( expression ) \
	do { if ( !(expression) ) Assert_MyHandler( __FILE__, __LINE__, 0, "%s", #expression ); } while ( 0 )

#define ASSERT_HANDLER( msg, type ) \
	do { Assert_MyHandler( __FILE__, __LINE__, type, "%s", msg ); } while ( 0 )

#undef assert
#define assert( expr ) \
	if ( !(expr) ) ASSERT_HANDLER( #expr, 0 )

#define assertMsg( expr, msg ) \
	if ( !(expr) ) Assert_MyHandler( __FILE__, __LINE__, 0, "%s\n\t%s", #expr, msg )

#define sanityCheck( expr ) \
	if ( !(expr) ) ASSERT_HANDLER( #expr, 1 )

#define sanityCheckMsg( expr, msg ) \
	if ( !(expr) ) Assert_MyHandler( __FILE__, __LINE__, 1, "%s\n\t%s", #expr, msg )

#define assertWithInt_( expr, value ) \
	if ( !expr ) Assert_MyHandler( __FILE__, __LINE__, 0, "%s\n\t(" #value ") = %i", #expr, value )
#define assertWithInt( expr, value )	assertWithInt_( (expr), value )

#define assertWithFloat_( expr, value ) \
	if ( !expr ) Assert_MyHandler( __FILE__, __LINE__, 0, "%s\n\t(" #value ") = %g", #expr, value )
#define assertWithFloat( expr, value )	assertWithFloat_( (expr), value )

#define assertWithString_( expr, value ) \
	if ( !expr ) Assert_MyHandler( __FILE__, __LINE__, 0, "%s\n\t(" #value ") = %s", #expr, value )
#define assertWithString( expr, value )	assertWithString_( (expr), value )

#define sanityCheckWithInt_( expr, value ) \
	if ( !expr ) Assert_MyHandler( __FILE__, __LINE__, 1, "%s\n\t(" #value ") = %i", #expr, value )
#define sanityCheckWithInt( expr, value )	sanityCheckWithInt_( (expr), value )

#define sanityCheckWithFloat_( expr, value ) \
	if ( !expr ) Assert_MyHandler( __FILE__, __LINE__, 1, "%s\n\t(" #value ") = %g", #expr, value )
#define sanityCheckWithFloat( expr, value )	sanityCheckWithFloat_( (expr), value )

#define assertFail( msg ) \
	if ( !alwaysfails ) Assert_MyHandler( __FILE__, __LINE__, 0, msg )

#define sanityCheckFail( msg ) \
	if ( !alwaysfails ) Assert_MyHandler( __FILE__, __LINE__, 1, msg )

#define vassert( expression, format, ... ) \
	do { if ( !(expression) ) Assert_MyHandler( __FILE__, __LINE__, 0, #expression "\n\t" format, __VA_ARGS__ ); } while ( 0 )

#define vsanityCheck( expression, format, ... ) \
	do { if ( !(expression) ) Assert_MyHandler( __FILE__, __LINE__, 1, #expression "\n\t" format, __VA_ARGS__ ); } while ( 0 )

#define bcassert( index, count ) \
	do { if ( (unsigned int)(index) >= (unsigned int)(count) ) Assert_MyHandler( __FILE__, __LINE__, 0, #index " doesn't index " #count "\n\t%i not in [0, %i)", (int)(index), (int)(count) ); } while ( 0 )

#define rangeassert( value, minimum, maximum ) \
	do { if ( (value) < (minimum) || (value) > (maximum) ) Assert_MyHandler( __FILE__, __LINE__, 0, #value " not in [" #minimum ", " #maximum "]\n\t%i not in [%i, %i]", (int)(value), (int)(minimum), (int)(maximum) ); } while ( 0 )

#ifdef _WIN64
#define ARRAY_COUNT( array ) (sizeof( array ) / (sizeof( array[0] ) * (sizeof( array ) != 8 || sizeof( array[0] ) <= 8)))
#else
#define ARRAY_COUNT( array ) (sizeof( array ) / (sizeof( array[0] ) * (sizeof( array ) != 4 || sizeof( array[0] ) <= 4)))
#endif

#ifdef __cplusplus
template <typename Type>
inline Type truncate_cast( int i )
{
#line 281 "c:\\trees\\cod3\\cod3src\\src\\universal\\assertive.h"
    vassert( i == static_cast< Type >( i ), "%i, %i", i, static_cast< Type >( i ) );
    return static_cast< Type >( i );
}
#endif

#endif
