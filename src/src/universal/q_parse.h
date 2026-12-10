/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - script tokenizer (universal/q_parse).
===========================================================================
*/

#ifndef __Q_PARSE_H__
#define __Q_PARSE_H__

struct com_parse_mark_t
{
	int lines;
	const char *text;
	int ungetToken;
	int backup_lines;
	const char *backup_text;
};

void Com_BeginParseSession( const char *filename );
void Com_EndParseSession( void );
void Com_ResetParseSessions( void );
void Com_SetSpaceDelimited( int spaceDelimited );
void Com_SetKeepStringQuotes( int keepStringQuotes );
void Com_SetCSV( int csv );
void Com_SetParseNegativeNumbers( int negativeNumbers );
int Com_GetCurrentParseLine( void );
void Com_UngetToken( void );
const char *Com_Parse( const char **data_p );
const char *Com_ParseOnLine( const char **data_p );
int Com_MatchToken( const char **buf_p, const char *match, int warning );
void Com_SkipRestOfLine( const char **data );
float Com_ParseFloat( const char **buf_p );
float Com_ParseFloatOnLine( const char **buf_p );
int Com_ParseInt( const char **buf_p );
int Com_ParseIntOnLine( const char **buf_p );
void Com_Parse1DMatrix( const char **buf_p, int x, float *m );
void Com_Parse2DMatrix( const char **buf_p, int y, int x, float *m );

#ifdef __cplusplus

void Com_SetScriptErrorPrefix( const char *prefix );
void Com_SetScriptWarningPrefix( const char *prefix );
void Com_ScriptErrorDrop( const char *msg, ... );
void Com_ScriptError( const char *msg, ... );
void Com_ParseSetMark( const char **text, com_parse_mark_t *mark );
void Com_ParseReturnToMark( const char **text, com_parse_mark_t *mark );
int Com_Compress( char *data_p );
const char *Com_GetLastTokenPos( void );
int Com_SkipBracedSection( const char **program, unsigned int startDepth, const int iMaxNesting );
int Com_GetArgCountOnLine( const char **data_p );
const char *Com_ParseRestOfLine( const char **data_p );
void Com_Parse3DMatrix( const char **buf_p, int z, int y, int x, float *m );
#endif

#endif
