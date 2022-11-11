#include "Platform.h"
#ifdef PLATFORM_WINDOWS
#include <windows.h>
#include <direct.h>
#else
#include <unistd.h>
#include <dirent.h>
#include <signal.h>
#endif

namespace platform
{

bool getExePath(char *pathName, uint32_t maxPathSize)
{
	bool ret = false;

#ifdef PLATFORM_WINDOWS
	GetModuleFileNameA(nullptr, pathName, maxPathSize);
	ret = true;
#elif defined(PLATFORM_LINUX)
	ssize_t len = readlink("/proc/self/exe", pathName, maxPathSize - 1);
	if (len > 0)
	{
		pathName[len] = '\0';
		ret = true;
	}
	else
	{
		ret = false;
	}
#endif

	return ret;
}

bool changeDir(const char *pathName) // make this the current working directory
{
#ifdef PLATFORM_WINDOWS
	int ok = _chdir(pathName);
#else
	int ok = chdir(pathName);
#endif
	return ok == 0;
}

bool doesDirectoryExist(const char *pathName, bool &isFile)
{
	bool ret = false;

	isFile = false;

#ifdef PLATFORM_WINDOWS
	DWORD ftyp = GetFileAttributesA(pathName);
	if (ftyp == INVALID_FILE_ATTRIBUTES)
	{
	}
	else if (ftyp & FILE_ATTRIBUTE_DIRECTORY)
	{
		ret = true;
	}
	else
	{
		isFile = true;
	}
#else
	DIR *dirptr;
	if (access(pathName, F_OK) != -1) 
	{
		// file exists
		if ((dirptr = opendir(pathName)) != NULL) 
		{
			closedir(dirptr);
			ret = true;
		}
		else 
		{
			isFile = true;
		}
	}
#endif

	return ret;
}

// need to disable this exception
void disableSIGPIPE(void)
{
#ifdef PLATFORM_WINDOWS
#else
	signal(SIGPIPE, SIG_IGN);
#endif
}

}
