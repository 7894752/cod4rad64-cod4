/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - script token parsing.
===========================================================================
*/
#line 1 "C:\\trees\\cod3\\cod3src\\src\\universal\\q_parse.cpp"
#include "../../common/q_shared.h"
#include "assertive.h"
#include "q_parse.h"
#define SCRIPT_MESSAGE_BUFFER_SIZE 4096
#include "../../common/con_channels.h"

#line 36 "C:\\trees\\cod3\\cod3src\\src\\universal\\q_parse.cpp"

void Com_Printf( int channel, const char *format, ... );
void Com_PrintError( int channel, const char *format, ... );

#line 41
struct parseInfo_t
{
	char token[MAX_TOKEN_CHARS];
	int lines;
	bool ungetToken;
	bool spaceDelimited;
	bool keepStringQuotes;
	bool csv;
	bool negativeNumbers;
	const char *errorPrefix;
	const char *warningPrefix;
	int backup_lines;
	const char *backup_text;
	const char *parseFile;
};

struct ParseThreadInfo
{
	parseInfo_t parseInfo[16];
	int parseInfoNum;
	const char *tokenPos;
	const char *prevTokenPos;
	char line[MAX_TOKEN_CHARS];
};

static const char *punctuation[] =
{
	"+=", "-=", "*=", "/=", "&=", "|=", "++", "--", "&&", "||", "<=", ">=", "==", "!=",
	NULL
};

static ParseThreadInfo g_parse =
{
	{ { "", 1, false, true, false, false, true, "", "", 1, NULL, "" } }
};

/*
===================
Com_GetParseThreadInfo
===================
*/
ParseThreadInfo *Com_GetParseThreadInfo( void )
{
	return &g_parse;
}

/*
===================
Com_InitParseInfo
===================
*/
static void Com_InitParseInfo( parseInfo_t *pi )
{
	pi->lines = 1;
	pi->ungetToken = false;
	pi->spaceDelimited = true;
	pi->keepStringQuotes = false;
	pi->csv = false;
	pi->negativeNumbers = false;
	pi->errorPrefix = "";
	pi->warningPrefix = "";
	pi->backup_lines = 0;
	pi->backup_text = NULL;
}

/*
===================
Com_BeginParseSession
===================
*/
void Com_BeginParseSession( const char *filename )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;
	int i;

	parse = Com_GetParseThreadInfo();
	if ( parse->parseInfoNum == ARRAY_COUNT( parse->parseInfo ) - 1 )
	{
		Com_Printf( CON_CHANNEL_PARSERSCRIPT, "Already parsing:\n" );
		for ( i = 0; i < parse->parseInfoNum; i++ )
			Com_Printf( CON_CHANNEL_PARSERSCRIPT, "%i. %s\n", i, parse->parseInfo[i].parseFile );
		Com_Error( ERR_FATAL, "Com_BeginParseSession: session overflow trying to parse %s\n", filename );
	}
	parse->parseInfoNum++;
	pi = &parse->parseInfo[parse->parseInfoNum];
	Com_InitParseInfo( pi );
	pi->parseFile = filename;
}

/*
===================
Com_EndParseSession
===================
*/
void Com_EndParseSession( void )
{
	ParseThreadInfo *parse;

	parse = Com_GetParseThreadInfo();
	if ( !parse->parseInfoNum )
		Com_Error( ERR_FATAL, "Com_EndParseSession: session underflow" );
	parse->parseInfoNum--;
}

/*
===================
Com_ResetParseSessions
===================
*/
void Com_ResetParseSessions( void )
{
	ParseThreadInfo *parse;

	parse = Com_GetParseThreadInfo();
	parse->parseInfoNum = 0;
}

/*
===================
Com_SetSpaceDelimited
===================
*/
void Com_SetSpaceDelimited( int spaceDelimited )
{
	ParseThreadInfo *parse;

	parse = Com_GetParseThreadInfo();
	parse->parseInfo[parse->parseInfoNum].spaceDelimited = spaceDelimited != 0;
}

/*
===================
Com_SetKeepStringQuotes
===================
*/
void Com_SetKeepStringQuotes( int keepStringQuotes )
{
	ParseThreadInfo *parse;

	parse = Com_GetParseThreadInfo();
	parse->parseInfo[parse->parseInfoNum].keepStringQuotes = keepStringQuotes != 0;
}

/*
===================
Com_SetCSV
===================
*/
void Com_SetCSV( int csv )
{
	ParseThreadInfo *parse;

	parse = Com_GetParseThreadInfo();
	parse->parseInfo[parse->parseInfoNum].csv = csv != 0;
}

/*
===================
Com_SetParseNegativeNumbers
===================
*/
void Com_SetParseNegativeNumbers( int negativeNumbers )
{
	ParseThreadInfo *parse;

	parse = Com_GetParseThreadInfo();
	parse->parseInfo[parse->parseInfoNum].negativeNumbers = negativeNumbers != 0;
}

/*
===================
Com_GetCurrentParseLine
===================
*/
int Com_GetCurrentParseLine( void )
{
	ParseThreadInfo *parse;

	parse = Com_GetParseThreadInfo();
	return parse->parseInfo[parse->parseInfoNum].lines;
}

/*
=============
Com_SetScriptErrorPrefix
=============
*/
#line 251
void Com_SetScriptErrorPrefix( const char *prefix )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];

#line 273
	assert( prefix );
	assertWithInt( parse->parseInfoNum > 0, parse->parseInfoNum );

	pi->errorPrefix = prefix;
}

/*
=============
Com_SetScriptWarningPrefix
=============
*/
void Com_SetScriptWarningPrefix( const char *prefix )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];

#line 287
	assert( prefix );
	assertWithInt( parse->parseInfoNum > 0, parse->parseInfoNum );

	pi->warningPrefix = prefix;
}

/*
===================
Com_ScriptError

Prints the script name and line number in the message
===================
*/
void Com_ScriptErrorDrop( const char *msg, ... )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;
	va_list argptr;
	char string[SCRIPT_MESSAGE_BUFFER_SIZE];

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	va_start( argptr, msg );
	_vsnprintf( string, sizeof( string ), msg, argptr );
	va_end( argptr );
	if ( parse->parseInfoNum )
		Com_Error( ERR_DROP, "%sFile %s, line %i: %s", pi->errorPrefix, pi->parseFile, pi->lines, string );
	else
		Com_Error( ERR_DROP, "%s", string );
}

/*
===================
Com_ScriptWarning
===================
*/
void Com_ScriptError( const char *msg, ... )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;
	va_list argptr;
	char string[SCRIPT_MESSAGE_BUFFER_SIZE];

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	va_start( argptr, msg );
	_vsnprintf( string, sizeof( string ), msg, argptr );
	va_end( argptr );
	if ( parse->parseInfoNum )
		Com_PrintError( CON_CHANNEL_PARSERSCRIPT, "%sFile %s, line %i: %s", pi->warningPrefix, pi->parseFile, pi->lines, string );
	else
		Com_PrintError( CON_CHANNEL_PARSERSCRIPT, "%s", string );
}

/*
===================
Com_UngetToken
===================
*/
void Com_UngetToken( void )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	if ( pi->ungetToken )
		Com_ScriptErrorDrop( "UngetToken called twice" );
	pi->ungetToken = true;
	parse->tokenPos = parse->prevTokenPos;
}

/*
===================
Com_ParseSetMark
===================
*/
void Com_ParseSetMark( const char **text, com_parse_mark_t *mark )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	assert( text );
	assert( mark );

	mark->lines = pi->lines;
	mark->text = *text;
	mark->ungetToken = pi->ungetToken;
	mark->backup_lines = pi->backup_lines;
	mark->backup_text = pi->backup_text;
}

/*
===================
Com_ParseReturnToMark

Restores the parse state saved by Com_ParseSetMark
===================
*/
void Com_ParseReturnToMark( const char **text, com_parse_mark_t *mark )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	assert( text );
	assert( mark );
	pi->lines = mark->lines;
	*text = mark->text;
	pi->ungetToken = mark->ungetToken != 0;
	pi->backup_lines = mark->backup_lines;
	pi->backup_text = mark->backup_text;
}

/*
==============
SkipWhitespace
==============
*/
static const char *SkipWhitespace( const char *data, int *hasNewLines )
{
	int c;
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	while ( ( c = *data ) <= ' ' )
	{
		if ( !c )
			return NULL;
		if ( c == '\n' )
		{
			pi->lines++;
			*hasNewLines = true;
		}
		data++;
	}
	return data;
}

/*
==============
Com_Compress
==============
*/
int Com_Compress( char *data_p )
{
	char *datai, *datao;
	char c;
	int size;

	size = 0;
	datao = data_p;
	datai = data_p;
	if ( datai )
	{
		while ( ( c = *datai ) != 0 )
		{
			if ( c == '\r' || c == '\n' )
			{
				*datao++ = c;
				size++;
				datai++;
			}
			else if ( c == '/' && datai[1] == '/' )
			{
				while ( *datai && *datai != '\n' )
					datai++;
			}
			else if ( c == '/' && datai[1] == '*' )
			{
				while ( *datai && ( *datai != '*' || datai[1] != '/' ) )
				{
					if ( *datai == '\n' )
					{
						*datao++ = *datai;
						size++;
					}
					datai++;
				}
				if ( *datai )
					datai += 2;
			}
			else
			{
				*datao++ = c;
				size++;
				datai++;
			}
		}
	}
	*datao = 0;
	return size;
}

/*
==============
Com_GetLastTokenPos
==============
*/
const char *Com_GetLastTokenPos( void )
{
	ParseThreadInfo *parse;

	parse = Com_GetParseThreadInfo();
	return parse->tokenPos;
}

/*
==============
Com_ParseCSV
==============
*/
static char *Com_ParseCSV( const char **data_p, int allowLineBreaks )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;
	const char *data;
	const char *nextData;
	unsigned int len;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	len = 0;
	data = *data_p;
	pi->token[0] = 0;

	if ( !allowLineBreaks )
	{
		if ( *data == '\r' || *data == '\n' )
			return pi->token;
	}
	else
	{
		while ( *data == '\r' || *data == '\n' )
			data++;
	}

	parse->prevTokenPos = parse->tokenPos;
	parse->tokenPos = data;
	while ( *data && *data != ',' && *data != '\n' )
	{
		if ( *data == '\r' )
		{
		}
		else if ( *data != '"' )
		{
			if ( len < sizeof( pi->token ) - 1 )
				pi->token[len++] = *data;
		}
		else
		{
			data++;
			while ( 1 )
			{
				if ( *data == '"' )
				{
					if ( data[1] != '"' )
						break;
					if ( len < sizeof( pi->token ) - 1 )
						pi->token[len++] = '"';
					data += 2;
				}
				else
				{
					if ( len < sizeof( pi->token ) - 1 )
						pi->token[len++] = *data;
					data++;
				}
			}
		}
		data++;
	}

	if ( *data && *data != '\n' )
		data++;
	if ( *data || len )
		nextData = data;
	else
		nextData = NULL;
	*data_p = nextData;
	pi->token[len] = 0;
	return pi->token;
}
#line 617
/*
==============
Com_ParseExt

Parse a token out of a string
Will never return NULL, just empty strings.
An empty string will only be returned at end of file.

If "allowLineBreaks" is qtrue then an empty
string will be returned if the next token is
a newline.
==============
*/
static char *Com_ParseExt( const char **data_p, int allowLineBreaks )
{
	char c;
	char quotedChar;
	char exponentChar;
	int len;
	int hasNewLines;
	const char *data;
	const char **punc;
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	hasNewLines = false;
	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
#line 643
	assert( data_p );
	data = *data_p;
	len = 0;
	pi->token[0] = 0;

	// make sure incoming data is valid
	if ( !data )
	{
		*data_p = NULL;
		return pi->token;
	}

	// backup the session data so we can unget easily
	pi->backup_lines = pi->lines;
	pi->backup_text = *data_p;

	if ( pi->csv )
		return Com_ParseCSV( data_p, allowLineBreaks );

	while ( 1 )
	{
		// skip whitespace
		data = SkipWhitespace( data, &hasNewLines );
		if ( !data )
		{
			*data_p = NULL;
			return pi->token;
		}
		if ( hasNewLines && !allowLineBreaks )
			return pi->token;

		c = *data;

		// skip double slash comments
		if ( c == '/' && data[1] == '/' )
		{
			while ( *data && *data != '\n' )
				data++;
			continue;
		}
		// skip /* */ comments
		if ( c == '/' && data[1] == '*' )
		{
			while ( *data && ( *data != '*' || data[1] != '/' ) )
			{
				if ( *data == '\n' )
					pi->lines++;
				data++;
			}
			if ( *data )
				data += 2;
			continue;
		}
		break;
	}

	parse->prevTokenPos = parse->tokenPos;
	parse->tokenPos = data;

	// handle quoted strings
	if ( c == '\"' )
	{
		if ( pi->keepStringQuotes )
			pi->token[len++] = c;
		data++;
		while ( 1 )
		{
			quotedChar = *data++;
			if ( quotedChar == '\\' && ( *data == '\"' || *data == '\\' ) )
			{
				quotedChar = *data++;
			}
			else if ( quotedChar == '\"' || !quotedChar )
			{
				if ( pi->keepStringQuotes )
					pi->token[len++] = '\"';
				pi->token[len] = 0;
				*data_p = data;
				return pi->token;
			}
			else if ( *data == '\n' )
			{
				pi->lines++;
			}
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = quotedChar;
		}
	}

	if ( pi->spaceDelimited )
	{
		do
		{
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
			data++;
			c = *data;
		}
		while ( c > ' ' );
	}

	// check for a number
	else if ( ( c >= '0' && c <= '9' ) || ( pi->negativeNumbers && c == '-' && data[1] >= '0' && data[1] <= '9' ) ||
		( c == '.' && data[1] >= '0' && data[1] <= '9' ) )
	{
		do
		{
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
			data++;
			c = *data;
		}
		while ( ( c >= '0' && c <= '9' ) || c == '.' );

		// parse the exponent
		if ( c == 'e' || c == 'E' )
		{
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
			data++;
			exponentChar = *data;

			if ( exponentChar == '-' || exponentChar == '+' )
			{
				if ( len < MAX_TOKEN_CHARS - 1 )
					pi->token[len++] = exponentChar;
				data++;
				exponentChar = *data;
			}

			do
			{
				if ( len < MAX_TOKEN_CHARS - 1 )
					pi->token[len++] = exponentChar;
				data++;
				exponentChar = *data;
			}
			while ( exponentChar >= '0' && exponentChar <= '9' );
		}

		if ( len == MAX_TOKEN_CHARS )
			len = 0;
		pi->token[len] = 0;
		*data_p = data;
		return pi->token;
	}

	// check for a regular word
	else if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_' || c == '/' || c == '\\' )
	{
		do
		{
			if ( len < MAX_TOKEN_CHARS - 1 )
				pi->token[len++] = c;
			data++;
			c = *data;
		}
		while ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_' || ( c >= '0' && c <= '9' ) );

		if ( len == MAX_TOKEN_CHARS )
			len = 0;
		pi->token[len] = 0;
		*data_p = data;
		return pi->token;
	}

	else
	{
		// check for multi-character punctuation token
		for ( punc = punctuation; *punc; punc++ )
		{
			int l;
			int j;
	
			l = I_strlen( *punc );
			for ( j = 0; j < l; j++ )
			{
				if ( data[j] != ( *punc )[j] )
					break;
			}
			if ( j == l )
			{
				// a valid multi-character punctuation
				memcpy( pi->token, *punc, l );
				pi->token[l] = 0;
				data += l;
				*data_p = data;
				return pi->token;
			}
		}
	
		// single character punctuation
		pi->token[0] = *data;
		pi->token[1] = 0;
		data++;
		*data_p = data;
		return pi->token;
	}

	if ( len == MAX_TOKEN_CHARS )
		len = 0;
	pi->token[len] = 0;
	*data_p = data;
	return pi->token;
}

/*
===================
Com_Parse
===================
*/
const char *Com_Parse( const char **data_p )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	if ( pi->ungetToken )
	{
		pi->ungetToken = false;
		*data_p = pi->backup_text;
		pi->lines = pi->backup_lines;
	}
	return Com_ParseExt( data_p, true );
}

/*
===================
Com_ParseOnLine
===================
*/
const char *Com_ParseOnLine( const char **data_p )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	if ( pi->ungetToken )
	{
		pi->ungetToken = false;
		if ( !pi->spaceDelimited )
			return pi->token;
		*data_p = pi->backup_text;
		pi->lines = pi->backup_lines;
	}
	return Com_ParseExt( data_p, false );
}

/*
==================
Com_MatchToken
==================
*/
int Com_MatchToken( const char **buf_p, const char *match, int warning )
{
	const char *token;

	token = Com_Parse( buf_p );
	if ( !strcmp( token, match ) )
		return true;

	if ( warning )
		Com_ScriptError( "MatchToken: got '%s', expected '%s'\n", token, match );
	else
		Com_ScriptErrorDrop( "MatchToken: got '%s', expected '%s'\n", token, match );
	return false;
}

/*
=================
Com_SkipBracedSection

The next token should be an open brace.
Skips until a matching close brace is found.
Internal brace depths are properly skipped.
=================
*/
int Com_SkipBracedSection( const char **program, unsigned int startDepth, const int iMaxNesting )
{
	const char *token;
	int depthLevel;
	int found;

	found = false;
	depthLevel = startDepth;
	do
	{
		token = Com_Parse( program );
		if ( token[1] == 0 )
		{
			if ( token[0] == '{' )
			{
				if ( depthLevel == iMaxNesting )
					found = true;
				else
					depthLevel++;
			}
			else if ( token[0] == '}' )
			{
				depthLevel--;
			}
		}
	}
	while ( depthLevel && *program );
	return found;
}

/*
=================
Com_SkipRestOfLine
=================
*/
void Com_SkipRestOfLine( const char **data )
{
	ParseThreadInfo *parse;
	parseInfo_t *pi;
	const char *p;
	int c;

	parse = Com_GetParseThreadInfo();
	pi = &parse->parseInfo[parse->parseInfoNum];
	p = *data;
	if ( !p )
		return;
	while ( ( c = *p ) != 0 )
	{
		p++;
		if ( c == '\n' )
		{
			pi->lines++;
			break;
		}
	}
	*data = p;
}

/*
=================
Com_GetArgCountOnLine
=================
*/
int Com_GetArgCountOnLine( const char **data_p )
{
	int count;
	const char *token;
	com_parse_mark_t mark;

	Com_ParseSetMark( data_p, &mark );
	for ( count = 0; ; count++ )
	{
		token = Com_ParseOnLine( data_p );
		if ( !*token )
			break;
	}
	Com_ParseReturnToMark( data_p, &mark );
	return count;
}

/*
=================
Com_ParseRestOfLine
=================
*/
const char *Com_ParseRestOfLine( const char **data_p )
{
	ParseThreadInfo *parse;
	const char *token;

	parse = Com_GetParseThreadInfo();
	parse->line[0] = 0;
	while ( 1 )
	{
		token = Com_ParseOnLine( data_p );
		if ( !token[0] )
			break;
		if ( parse->line[0] )
			I_strncat( parse->line, sizeof( parse->line ), " " );
		I_strncat( parse->line, sizeof( parse->line ), token );
	}
	return parse->line;
}

/*
=================
Com_ParseFloat
=================
*/
float Com_ParseFloat( const char **buf_p )
{
	return atof( Com_Parse( buf_p ) );
}

/*
=================
Com_ParseFloatOnLine
=================
*/
float Com_ParseFloatOnLine( const char **buf_p )
{
	return atof( Com_ParseOnLine( buf_p ) );
}

/*
=================
Com_ParseInt
=================
*/
int Com_ParseInt( const char **buf_p )
{
	return atoi( Com_Parse( buf_p ) );
}

/*
=================
Com_ParseIntOnLine
=================
*/
int Com_ParseIntOnLine( const char **buf_p )
{
	return atoi( Com_ParseOnLine( buf_p ) );
}

/*
=================
Com_Parse1DMatrix
=================
*/
void Com_Parse1DMatrix( const char **buf_p, int x, float *m )
{
	int i;

	Com_MatchToken( buf_p, "(", false );
	for ( i = 0; i < x; i++ )
		m[i] = atof( Com_Parse( buf_p ) );
	Com_MatchToken( buf_p, ")", false );
}

/*
=================
Com_Parse2DMatrix
=================
*/
void Com_Parse2DMatrix( const char **buf_p, int y, int x, float *m )
{
	int i;

	Com_MatchToken( buf_p, "(", false );
	for ( i = 0; i < y; i++ )
		Com_Parse1DMatrix( buf_p, x, m + i * x );
	Com_MatchToken( buf_p, ")", false );
}

/*
=================
Com_Parse3DMatrix
=================
*/
void Com_Parse3DMatrix( const char **buf_p, int z, int y, int x, float *m )
{
	int i;

	Com_MatchToken( buf_p, "(", false );
	for ( i = 0; i < z; i++ )
		Com_Parse2DMatrix( buf_p, y, x, m + i * x * y );
	Com_MatchToken( buf_p, ")", false );
}
