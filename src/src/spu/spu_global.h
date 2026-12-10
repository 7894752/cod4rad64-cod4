/* String-access compatibility inline. */
#ifndef SPU_GLOBAL_H
#define SPU_GLOBAL_H

#include "../script/scr_stringlist.h"

inline const char *SL_ConvertToStringOfSize( unsigned int stringValue, unsigned int len )
{
	(void)len;
	return SL_ConvertToString( stringValue );
}

#endif
