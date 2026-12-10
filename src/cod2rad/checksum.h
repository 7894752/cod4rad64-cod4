/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - source reconstruction.
===========================================================================
*/
#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stddef.h>

unsigned int Com_BlockChecksumKey32( void const *data, size_t length, unsigned int initialCrc );
void Com_BlockChecksum128( const void *buffer, int length, int key, unsigned int *outChecksum );
unsigned int Com_BlockChecksum32_Legacy( const void *buffer, int length );

static inline unsigned int Com_BlockChecksum32( void const *buffer, size_t length )
{
	return Com_BlockChecksumKey32( buffer, length, 0 );
}

#endif
