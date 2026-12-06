#include "../console.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>

#ifdef _WIN32
	#include <windows.h>
#else
	#include <termios.h>
	#include <unistd.h>
#endif

#ifndef _WIN32
namespace
{
	// asks the terminal for the cursor position (DSR 6) and reads the
	// "\x1b[row;colR" reply it sends back on stdin
	int query_cursor_column()
	{
		termios saved{};
		if (tcgetattr(STDIN_FILENO, &saved) != 0)
			return 0;

		termios raw = saved;
		raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
		raw.c_cc[VMIN] = 0;
		raw.c_cc[VTIME] = 1; // one tenth of a second, so an answering terminal is not waited on forever

		if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0)
			return 0;

		const char query[] = "\x1b[6n";
		if (::write(STDOUT_FILENO, query, sizeof(query) - 1) < 0)
		{
			tcsetattr(STDIN_FILENO, TCSANOW, &saved);
			return 0;
		}

		char reply[32];
		std::size_t used = 0;
		bool complete = false;

		while (used + 1 < sizeof(reply))
		{
			const ssize_t count = ::read(STDIN_FILENO, reply + used, 1);
			if (count <= 0)
				break;

			++used;
			if (reply[used - 1] == 'R')
			{
				complete = true;
				break;
			}
		}

		tcsetattr(STDIN_FILENO, TCSANOW, &saved);

		if (!complete)
			return 0;

		reply[used] = '\0';

		const char* semicolon = std::strrchr(reply, ';');
		if (semicolon == nullptr)
			return 0;

		return std::atoi(semicolon + 1);
	}
}
#endif // _WIN32

namespace shard::interpreter
{
	void move_to_new_line_if_needed()
	{
#if defined(_WIN32)
		// the caret has to be read after everything the previous line wrote reached the
		// console, not before a buffered print is flushed
		std::wcout.flush();

		const HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
		CONSOLE_SCREEN_BUFFER_INFO info;

		if (!GetConsoleScreenBufferInfo(handle, &info))
			return;

		if (info.dwCursorPosition.X > 0)
			std::wcout << std::endl;

#else
		// the reply arrives on stdin, so the query only makes sense when both ends are a
		// terminal; a redirected run has no caret to move
		if (isatty(STDIN_FILENO) == 0 || isatty(STDOUT_FILENO) == 0)
			return;

		std::wcout.flush();
		std::fflush(stdout);

		// DSR columns are one-based: column 1 is the start of the line
		if (query_cursor_column() > 1)
			std::wcout << std::endl;

#endif
	}
}