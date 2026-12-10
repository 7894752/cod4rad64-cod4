// Tool file system bootstrap.

extern "C++" void Swap_Init( void );
void Dvar_Init( void );
void Dvar_Shutdown( void );
void Dvar_SetStringByName( const char *dvarName, const char *string );
void FS_InitFilesystem( void );
void FS_Shutdown( int closemfp );

extern "C" void InitFileSystem( const char *basepath, const char *game, const char *basegame )
{
	Swap_Init();
	Dvar_Init();
	if ( basepath )
		Dvar_SetStringByName( "fs_basepath", basepath );
	if ( basegame )
		Dvar_SetStringByName( "fs_basegame", basegame );
	if ( game )
		Dvar_SetStringByName( "fs_game", game );
	FS_InitFilesystem();
}

/* Dead-code reconstruction (not original source): ShutdownQ3MapFileSystem. The shipped binary contains
   an unreferenced copy of this function; its original name is not known. */
#line 23
extern "C" void ShutdownQ3MapFileSystem( void )
{
	FS_Shutdown( 1 );
	Dvar_Shutdown();
}
