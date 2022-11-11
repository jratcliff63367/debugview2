#pragma once

#include <stdint.h>

#if defined(_WIN32)
#  define PLATFORM_WINDOWS
#  if defined(_WIN64)
#    define PLATFORM_WIN64
#  else
#    define PLATFORM_WIN32
#  endif
#elif defined(__unix__)
#  define PLATFORM_UNIX
#  if defined(__linux__)
#    define PLATFORM_LINUX
#  endif
#endif

namespace platform
{

	bool getExePath(char *pathName, uint32_t maxPathSize);
	bool changeDir(const char *pathName); // make this the current working directory
	bool doesDirectoryExist(const char *pathName, bool &isFile);
	// need to disable this exception
	void disableSIGPIPE(void);

}
