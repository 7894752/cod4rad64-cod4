#line 1 "c:\\trees\\cod3\\cod3src\\src\\universal\\../qcommon/com_fileAccess.h"
#ifndef COM_FILEACCESS_H
#define COM_FILEACCESS_H

#include <stdio.h>
#include "../../common/q_shared.h"
#include "../universal/assertive.h"

#define FS_SEEK_CUR				0
#define FS_SEEK_END				1
#define FS_SEEK_SET				2

/*
=============
FileWrapper_Seek
=============
*/
inline int FileWrapper_Seek( void *h, long offset, long origin )
{
	int _origin;

	switch ( origin )
	{
	case FS_SEEK_CUR:
		_origin = SEEK_CUR;
		break;
	case FS_SEEK_END:
		_origin = SEEK_END;
		break;
	case FS_SEEK_SET:
		_origin = SEEK_SET;
		break;
	default:
#line 70
		assertFail( va( "Bad origin %i in FS_Seek", origin ) );
		return 0;
	}
	return fseek( (FILE *)h, offset, _origin );
}


enum fsMode_t
{
	FS_READ,
	FS_WRITE,
	FS_APPEND,
	FS_APPEND_SYNC
};

#endif
