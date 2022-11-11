#pragma once

#include <stdint.h>

namespace renderoptions
{
	class RenderOptions;
}

namespace simplecamera
{
	class SimpleCamera;
}


namespace nvmath
{
	class Vec3;
	class Mat44;
}

namespace RENDER_DEBUG
{
	class InputEvent;
}

namespace debugview
{

// Abstract interface to retrieve input state
class InputState
{
public:
	virtual bool getKeyState(uint32_t id) = 0;
	virtual void getInputEventProperties(RENDER_DEBUG::InputEvent &id) = 0;
	virtual uint32_t getMouseMovementCount(void) = 0;
	virtual bool getMouseMovement(uint32_t index,RENDER_DEBUG::InputEvent &ie) = 0;
	virtual void clearMouseMovement(void) = 0;
};

class SetShaderProperties
{
public:
	enum CullMode
	{
		FRONT,
		BACK,
		NONE
	};

	virtual void setCullMode(CullMode mode) = 0;
	virtual void setModelMatrix(const float intancePose[12]) = 0;
	virtual void setTexture(uint32_t textureId) = 0;
};


class DebugView
{
public:
	static DebugView *create(const char *rootDir);
	virtual bool isValid(void) const = 0;
	virtual void render3D(SetShaderProperties *callback)  = 0;
	virtual void renderLines(SetShaderProperties *callback) = 0;
	virtual void process(bool showWindows) = 0;
	virtual bool isQuit(void) const = 0;
	virtual void setInputState(InputState *inputState) = 0;
	virtual bool useRemoteCamera(void) const = 0;
	virtual simplecamera::SimpleCamera * getSimpleCamera(void) const = 0;
	virtual bool inMenus(void) const = 0;

	virtual void setViewProj(const nvmath::Mat44 &view, 
							const nvmath::Mat44 &proj,
							uint32_t screenWidth,
							uint32_t screenHeight) = 0;


	// Using the previously provided view and projection matrices (and screen size) maps these mouse inputs
	// and transmits them to the remove client
	virtual void mouseDown(int32_t mouseX, int32_t mouseY) = 0;
	virtual void mouseUp(void) = 0;

	virtual renderoptions::RenderOptions *getRenderOptions(void) = 0;

	virtual void release(void) = 0;
};

}
