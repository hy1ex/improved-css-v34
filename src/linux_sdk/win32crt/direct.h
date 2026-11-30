//
// direct.h - stub for the MSVC <direct.h>, for the Linux build of the tools.
// See win32crt.h.
//

#ifndef WIN32CRT_DIRECT_H
#define WIN32CRT_DIRECT_H
#pragma once

#include "win32crt.h"

static inline char *_getdcwd( int nDrive, char *pBuffer, int nBufferCount )
{
	(void)nDrive;
	return getcwd( pBuffer, (size_t)nBufferCount );
}

#endif // WIN32CRT_DIRECT_H
