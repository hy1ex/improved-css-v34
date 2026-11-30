//
// conio.h - stub for the MSVC <conio.h>, for the Linux build of the tools.
// The console tools only use the non-blocking key check; reading a key
// without a terminal is reported as "no key pressed".
//

#ifndef WIN32CRT_CONIO_H
#define WIN32CRT_CONIO_H
#pragma once

#include <termios.h>
#include <unistd.h>

static inline int _kbhit()
{
	if ( !isatty( STDIN_FILENO ) )
		return 0;

	struct termios old, raw;
	if ( tcgetattr( STDIN_FILENO, &old ) != 0 )
		return 0;
	raw = old;
	raw.c_lflag &= ~( ICANON | ECHO );
	raw.c_cc[ VMIN ] = 0;
	raw.c_cc[ VTIME ] = 0;
	raw.c_cc[ VMIN ] = 0;
	if ( tcsetattr( STDIN_FILENO, TCSANOW, &raw ) != 0 )
		return 0;

	unsigned char ch;
	int nHit = (int)read( STDIN_FILENO, &ch, 1 );
	tcsetattr( STDIN_FILENO, TCSANOW, &old );
	if ( nHit == 1 )
	{
		ungetc( ch, stdin );
		return 1;
	}
	return 0;
}

static inline int _getch()
{
	return getchar();
}

static inline int getch()
{
	return _getch();
}

static inline int kbhit()
{
	return _kbhit();
}

#endif // WIN32CRT_CONIO_H
