//
// win32crt.h - the small slice of the Win32 CRT and Win32 API that the
// console tools (vbsp, vvis, vrad, ...) use, implemented on top of glibc.
//
// The tools are Windows programs; their sources include <windows.h>, <io.h>,
// <direct.h> and <conio.h> and call the underscore-prefixed CRT names that
// MSVC provides.  Stub headers next to this one pull this file in so those
// includes resolve on Linux.  Only what the tools actually call is here;
// anything with real Win32 semantics (COM, GDI, threads) is not.
//
// This file is part of the Linux build, not of the imported sources.
//

#ifndef WIN32CRT_H
#define WIN32CRT_H
#pragma once

#include <tier0/platform.h>	// DWORD, BACKGROUND, MAX_PATH, ...

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

//-----------------------------------------------------------------------------
// Types the Win32 headers would have declared
//-----------------------------------------------------------------------------
#ifndef WIN32CRT_TYPES
#define WIN32CRT_TYPES

// Individual guards: tier1/interface.h already has its own HMODULE, and
// tier0/platform.h its own DWORD, MAX_PATH and friends.
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int UINT;
typedef long LONG;
typedef unsigned long ULONG;
typedef unsigned long DWORD_PTR;
typedef int BOOL;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef void *LPVOID;
#ifndef HANDLE
typedef void *HANDLE;
#endif
#ifndef HMODULE
typedef void *HMODULE;
#endif
typedef void *HWND;
typedef void *HINSTANCE;
typedef HANDLE HGDIOBJ;
typedef HANDLE HBITMAP;
typedef unsigned char TCHAR;
typedef TCHAR *LPTSTR;
typedef const TCHAR *LPCTSTR;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif

#define WINAPI
#define APIENTRY
#define CALLBACK
#define __stdcall
#define __cdecl
#ifndef __forceinline
#define __forceinline inline
#endif
#define __int64 long long
#define __int32 int
#define __int16 short
#define __int8 char

#endif // WIN32CRT_TYPES

//-----------------------------------------------------------------------------
// Memory helpers
//-----------------------------------------------------------------------------
// ZeroMemory is declared by tier0/mem.h for _LINUX; defining it as a macro
// here would mangle that declaration.
#include <tier0/mem.h>
#ifndef CopyMemory
#define CopyMemory( d, s, n ) memcpy( ( d ), ( s ), ( n ) )
#endif
#ifndef FillMemory
#define FillMemory( p, n, v ) memset( ( p ), ( v ), ( n ) )
#endif
#ifndef MoveMemory
#define MoveMemory( d, s, n ) memmove( ( d ), ( s ), ( n ) )
#endif

//-----------------------------------------------------------------------------
// CRT names.  Most are the same function under another spelling; a few are
// implemented below because glibc has no equivalent.
//-----------------------------------------------------------------------------
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define _strcmpi strcasecmp
#define _strdup strdup
#define _itoa( v, b, r ) sprintf( ( b ), "%d", ( v ) )
#define _ltoa( v, b, r ) sprintf( ( b ), "%ld", ( v ) )
#define _atoi64( s ) atoll( s )
#define _filelength( fd ) lseek( ( fd ), 0, SEEK_END )
#define _close close
#define _read read
#define _write write
#define _lseek lseek
#define _unlink unlink
#define _getcwd getcwd
#define _chdir chdir
#define _mkdir( p ) mkdir( ( p ), 0755 )
#define _rmdir rmdir
#define _access access
#define _chmod chmod
#define _getpid getpid
#define _hypot hypot

static inline char *win32crt_itoa( int nValue, char *pBuffer, int nRadix, const char *pFormat )
{
	(void)nRadix;
	sprintf( pBuffer, pFormat, nValue );
	return pBuffer;
}

static inline char *itoa( int nValue, char *pBuffer, int nRadix )
{
	return win32crt_itoa( nValue, pBuffer, nRadix, "%d" );
}

static inline char *ltoa( long nValue, char *pBuffer, int nRadix )
{
	return win32crt_itoa( (int)nValue, pBuffer, nRadix, "%ld" );
}

static inline int _open( const char *pName, int nFlags, ... )
{
	int nMode = 0;
	if ( nFlags & O_CREAT )
	{
		va_list args;
		va_start( args, nFlags );
		nMode = va_arg( args, int );
		va_end( args );
	}
	return open( pName, nFlags, nMode );
}

static inline char *_strlwr( char *pString )
{
	for ( char *p = pString; p && *p; ++p )
		*p = (char)tolower( (unsigned char)*p );
	return pString;
}

static inline char *_strupr( char *pString )
{
	for ( char *p = pString; p && *p; ++p )
		*p = (char)toupper( (unsigned char)*p );
	return pString;
}

//-----------------------------------------------------------------------------
// <io.h> directory scan: _findfirst/_findnext/_findclose
//-----------------------------------------------------------------------------
#define _A_NORMAL 0x00
#define _A_RDONLY 0x01
#define _A_HIDDEN 0x02
#define _A_SYSTEM 0x04
#define _A_SUBDIR 0x10
#define _A_ARCH 0x20

struct _finddata_t
{
	unsigned attrib;
	time_t time_create;
	time_t time_access;
	time_t time_write;
	long size;
	char name[ MAX_PATH ];
};

// The pattern is "dir/name" where name may contain one '*' or '?'; only the
// wildcard forms the tools use are handled.
struct win32crt_find_t
{
	DIR *m_pDir;
	char m_szDir[ MAX_PATH ];
	char m_szPattern[ MAX_PATH ];
	struct _finddata_t m_Data;
};

static inline bool Win32CRT_Match( const char *pPattern, const char *pName )
{
	const char *p = pPattern;
	const char *n = pName;
	while ( *p && *n )
	{
		if ( *p == '*' )
			return true;
		if ( *p == '?' )
		{
			++p;
			++n;
			continue;
		}
		if ( tolower( (unsigned char)*p ) != tolower( (unsigned char)*n ) )
			return false;
		++p;
		++n;
	}
	return *p == *n || ( *p == '*' && p[ 1 ] == '\0' );
}

static inline bool Win32CRT_FillFindData( struct win32crt_find_t *pFind )
{
	struct dirent *pEntry;
	while ( ( pEntry = readdir( pFind->m_pDir ) ) != NULL )
	{
		if ( !Win32CRT_Match( pFind->m_szPattern, pEntry->d_name ) )
			continue;

		memset( &pFind->m_Data, 0, sizeof( pFind->m_Data ) );
		strncpy( pFind->m_Data.name, pEntry->d_name, MAX_PATH - 1 );
		pFind->m_Data.attrib = _A_NORMAL;

		char szPath[ MAX_PATH * 2 ];
		snprintf( szPath, sizeof( szPath ), "%s/%s", pFind->m_szDir, pEntry->d_name );
		struct stat st;
		if ( stat( szPath, &st ) == 0 )
		{
			pFind->m_Data.size = (long)st.st_size;
			pFind->m_Data.time_write = st.st_mtime;
			pFind->m_Data.time_access = st.st_atime;
			pFind->m_Data.time_create = st.st_ctime;
			if ( S_ISDIR( st.st_mode ) )
				pFind->m_Data.attrib |= _A_SUBDIR;
		}
		return true;
	}
	return false;
}

static inline intptr_t _findfirst( const char *pFilespec, struct _finddata_t *pData )
{
	struct win32crt_find_t *pFind = (struct win32crt_find_t *)malloc( sizeof( *pFind ) );
	if ( !pFind )
		return -1;
	memset( pFind, 0, sizeof( *pFind ) );

	// Split "dir/pattern"; with no slash the directory is ".".
	const char *pSlash = strrchr( pFilespec, '/' );
	if ( pSlash )
	{
		size_t nDir = (size_t)( pSlash - pFilespec );
		if ( nDir >= sizeof( pFind->m_szDir ) )
			nDir = sizeof( pFind->m_szDir ) - 1;
		memcpy( pFind->m_szDir, pFilespec, nDir );
		pFind->m_szDir[ nDir ] = '\0';
		strncpy( pFind->m_szPattern, pSlash + 1, sizeof( pFind->m_szPattern ) - 1 );
	}
	else
	{
		strcpy( pFind->m_szDir, "." );
		strncpy( pFind->m_szPattern, pFilespec, sizeof( pFind->m_szPattern ) - 1 );
	}
	if ( !pFind->m_szDir[ 0 ] )
		strcpy( pFind->m_szDir, "/" );

	pFind->m_pDir = opendir( pFind->m_szDir );
	if ( !pFind->m_pDir || !Win32CRT_FillFindData( pFind ) )
	{
		if ( pFind->m_pDir )
			closedir( pFind->m_pDir );
		free( pFind );
		return -1;
	}

	*pData = pFind->m_Data;
	return (intptr_t)pFind;
}

static inline int _findnext( intptr_t hFind, struct _finddata_t *pData )
{
	struct win32crt_find_t *pFind = (struct win32crt_find_t *)hFind;
	if ( !pFind || !Win32CRT_FillFindData( pFind ) )
		return -1;
	*pData = pFind->m_Data;
	return 0;
}

static inline int _findclose( intptr_t hFind )
{
	struct win32crt_find_t *pFind = (struct win32crt_find_t *)hFind;
	if ( !pFind )
		return -1;
	closedir( pFind->m_pDir );
	free( pFind );
	return 0;
}

//-----------------------------------------------------------------------------
// Critical sections and threads
//
// vrad guards its incremental-light tables with CRITICAL_SECTION and vvis'
// VMPI transport starts one receive thread.  Both are implemented with
// pthreads.  VMPI itself is a Windows transport in this import (there is no
// Linux backend in utils/vmpi), so the thread entry points below only make
// the sources compile; the tools' MPI paths are not usable on Linux.
//-----------------------------------------------------------------------------
typedef pthread_mutex_t CRITICAL_SECTION;
#define InitializeCriticalSection( p ) pthread_mutex_init( ( p ), NULL )
#define EnterCriticalSection( p ) pthread_mutex_lock( ( p ) )
#define LeaveCriticalSection( p ) pthread_mutex_unlock( ( p ) )
#define DeleteCriticalSection( p ) pthread_mutex_destroy( ( p ) )

typedef DWORD ( *LPTHREAD_START_ROUTINE )( LPVOID );
typedef DWORD *LPDWORD;
typedef void *LPSECURITY_ATTRIBUTES;
typedef size_t SIZE_T;

#ifndef INFINITE
#define INFINITE 0xFFFFFFFF
#endif
#define WAIT_OBJECT_0 0
#define WAIT_TIMEOUT 258
#define WAIT_FAILED 0xFFFFFFFF

static inline void Sleep( DWORD nMilliseconds );

struct win32crt_thread_t
{
	pthread_t m_Thread;
	LPTHREAD_START_ROUTINE m_pFn;
	LPVOID m_pParam;
	DWORD m_nId;
};

static inline void *Win32CRT_ThreadTrampoline( void *pArg )
{
	struct win32crt_thread_t *pThread = (struct win32crt_thread_t *)pArg;
	pThread->m_pFn( pThread->m_pParam );
	return NULL;
}

static inline HANDLE CreateThread( LPSECURITY_ATTRIBUTES pAttributes, SIZE_T nStackSize,
								   LPTHREAD_START_ROUTINE pStartAddress, LPVOID pParameter,
								   DWORD nCreationFlags, LPDWORD pThreadId )
{
	(void)pAttributes;
	(void)nStackSize;
	(void)nCreationFlags;

	struct win32crt_thread_t *pThread =
		(struct win32crt_thread_t *)malloc( sizeof( *pThread ) );
	if ( !pThread )
		return NULL;
	pThread->m_pFn = pStartAddress;
	pThread->m_pParam = pParameter;

	if ( pthread_create( &pThread->m_Thread, NULL, Win32CRT_ThreadTrampoline, pThread ) != 0 )
	{
		free( pThread );
		return NULL;
	}
	pThread->m_nId = (DWORD)(uintptr_t)pThread->m_Thread;
	if ( pThreadId )
		*pThreadId = pThread->m_nId;
	return (HANDLE)pThread;
}

static inline DWORD WaitForSingleObject( HANDLE hHandle, DWORD nMilliseconds )
{
	struct win32crt_thread_t *pThread = (struct win32crt_thread_t *)hHandle;
	if ( pThread && pThread->m_pFn )
	{
		pthread_join( pThread->m_Thread, NULL );
		return WAIT_OBJECT_0;
	}

	// An event or socket handle: nothing to wait on without the VMPI
	// backend, so report the wait as satisfied.
	if ( nMilliseconds == INFINITE )
		return WAIT_OBJECT_0;
	Sleep( nMilliseconds );
	return WAIT_OBJECT_0;
}

static inline BOOL CloseHandle( HANDLE hHandle )
{
	struct win32crt_thread_t *pThread = (struct win32crt_thread_t *)hHandle;
	if ( pThread )
		free( pThread );
	return TRUE;
}

//-----------------------------------------------------------------------------
// Misc Win32 API used by the tools
//-----------------------------------------------------------------------------
static inline void Sleep( DWORD nMilliseconds )
{
	struct timespec ts;
	ts.tv_sec = nMilliseconds / 1000;
	ts.tv_nsec = (long)( nMilliseconds % 1000 ) * 1000000L;
	nanosleep( &ts, NULL );
}

static inline DWORD GetTickCount()
{
	struct timeval tv;
	gettimeofday( &tv, NULL );
	return (DWORD)( tv.tv_sec * 1000 + tv.tv_usec / 1000 );
}

static inline DWORD GetCurrentThreadId()
{
	return (DWORD)(uintptr_t)pthread_self();
}

static inline DWORD GetCurrentProcessId()
{
	return (DWORD)getpid();
}

static inline DWORD GetTempPath( DWORD nBufferLength, char *pBuffer )
{
	const char *pTemp = getenv( "TMPDIR" );
	if ( !pTemp || !pTemp[ 0 ] )
		pTemp = "/tmp";
	size_t nLen = strlen( pTemp );
	if ( nLen + 2 > nBufferLength )
		return (DWORD)( nLen + 2 );
	strcpy( pBuffer, pTemp );
	if ( pBuffer[ nLen - 1 ] != '/' )
	{
		pBuffer[ nLen ] = '/';
		pBuffer[ nLen + 1 ] = '\0';
	}
	return (DWORD)strlen( pBuffer );
}

static inline UINT GetTempFileName( const char *pPathName, const char *pPrefix,
									UINT uUnique, char *pTempFileName )
{
	char szTemplate[ MAX_PATH * 2 ];
	snprintf( szTemplate, sizeof( szTemplate ), "%s%s%u_XXXXXX", pPathName, pPrefix, uUnique );
	int fd = mkstemp( szTemplate );
	if ( fd == -1 )
		return 0;
	close( fd );
	strncpy( pTempFileName, szTemplate, MAX_PATH - 1 );
	pTempFileName[ MAX_PATH - 1 ] = '\0';
	return uUnique + 1;
}

static inline BOOL DeleteFile( const char *pFileName )
{
	return unlink( pFileName ) == 0;
}

static inline BOOL CreateDirectory( const char *pPathName, void *pSecurity )
{
	(void)pSecurity;
	return mkdir( pPathName, 0755 ) == 0;
}

static inline BOOL RemoveDirectory( const char *pPathName )
{
	return rmdir( pPathName ) == 0;
}

static inline BOOL MoveFile( const char *pFrom, const char *pTo )
{
	return rename( pFrom, pTo ) == 0;
}

static inline DWORD GetFileAttributes( const char *pFileName )
{
	struct stat st;
	if ( stat( pFileName, &st ) != 0 )
		return (DWORD)-1;
	return S_ISDIR( st.st_mode ) ? _A_SUBDIR : _A_NORMAL;
}

static inline DWORD GetModuleFileName( HMODULE hModule, char *pFileName, DWORD nSize )
{
	(void)hModule;
	ssize_t nLen = readlink( "/proc/self/exe", pFileName, (size_t)nSize - 1 );
	if ( nLen < 0 )
		return 0;
	pFileName[ nLen ] = '\0';
	return (DWORD)nLen;
}

static inline DWORD GetLastError()
{
	return (DWORD)errno;
}

static inline void SetLastError( DWORD nError )
{
	errno = (int)nError;
}

#endif // WIN32CRT_H
