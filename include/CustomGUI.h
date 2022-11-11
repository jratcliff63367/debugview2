#pragma once

#include <stdint.h>

namespace customgui
{

class CustomGUI
{
public:
	static	CustomGUI *create(void);

	virtual void setAppName(const char *appName) = 0;

	virtual void processMenuBar(void) = 0;

	// Render/display custom GUI
	virtual void 	process(bool isZup) = 0;

	// Parse the contents of this file of GUI commands
	virtual void	processFile(const char *file) = 0;
	virtual void	processData(const void *mem, uint32_t dlen) = 0;

	virtual bool	processCommand(const char *fmt, ...) = 0;
	virtual bool	processCommand(uint32_t argc,const char **argv) = 0;

	virtual uint32_t getPendingCommandCount(void) const = 0;
	virtual const char *getPendingCommand(uint32_t index) const = 0;
	virtual void clearPendingCommands(void) = 0;

	virtual uint32_t getResourceRequestCount(void) const = 0;
	virtual bool	getResourceRequest(uint32_t index, const char *&nameSpace, const char *&fileName) const = 0;
	virtual void	clearResourceRequests(void) = 0;

	// returns true if we are actively in the menu system
	virtual bool inMenus(void) const = 0;

	virtual void 	release(void) = 0;

protected:
	virtual ~CustomGUI() {}
};

}
