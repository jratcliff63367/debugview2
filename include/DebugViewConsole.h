#pragma once

#include <stdint.h>

namespace console
{

class DebugViewConsole
{
public:
	static DebugViewConsole *create(void);
	virtual void process(bool *showConsole) = 0;

	virtual void    addLog(const char* fmt, ...) = 0;

	virtual uint32_t getCommandCount(void) const = 0;
	virtual const char *getCommand(uint32_t index) const = 0;
	virtual void clearCommands(void) = 0;

	virtual void release(void) = 0;
};

}
