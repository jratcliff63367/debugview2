#pragma once

#include <stdint.h>

namespace keyvalueini
{
	class KeyValueIni;
}

namespace renderoptions
{

class RenderOptions
{
public:
	static RenderOptions *create(void);
	
	virtual keyvalueini::KeyValueIni *getINI(void) const = 0;

	virtual void process(void) = 0;

	virtual void setConsoleState(bool state) = 0;
	virtual bool getConsoleState(void) const = 0;

	virtual bool getShowShadows(void) const = 0;
	virtual float getShadowProjectionDistance(void) const = 0;
	virtual float getNearPlane(void) const = 0;
	virtual float getFarPlane(void) const = 0;

	virtual const float *getLightPosition(void) = 0;

	virtual void getWindowSize(int32_t &width, int32_t &height) = 0;
	virtual void setWindowSize(int32_t width, int32_t height) = 0;

	virtual void getWindowPos(int32_t &posX, int32_t &posY) = 0;
	virtual void setWindowPos(int32_t posX, int32_t posY) = 0;

	virtual bool isZup(void) const = 0;
	virtual void setZup(bool state) = 0;

	// Mark the INI file as dirty and needing to be saved
	virtual void needSave(void) = 0;
	virtual void saveSettings(void) = 0;

	virtual void release(void) = 0;
};

}
