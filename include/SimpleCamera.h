#pragma once


namespace simplecamera
{

	// Defines several possible options for camera movement. Used as abstraction to stay away from window-system specific input methods
	enum class SimpleCamera_Movement
	{
		FORWARD,
		BACKWARD,
		LEFT,
		RIGHT,
		UP,
		DOWN,
		HOME,
		NUM0,
		NUM1,
		NUM2,
		NUM3,
		NUM4,
		NUM5,
		NUM6,
		NUM7,
		NUM8,
		NUM9,
		FASTER,
		SLOWER,
	};

	class SimpleCamera
	{
	public:
		static SimpleCamera *create(void);

		virtual const float *getPosition(void) const = 0;	// Eye position
		virtual const float *getRot(void) = 0; // rotation
		virtual const float *getDirection(void) = 0;
		virtual const float *getViewMatrix(void) = 0;

		virtual void processKeyboard(SimpleCamera_Movement direction, float deltaTime) = 0;
		virtual void processMouseMovement(float xoffset, float yoffset, bool constrainPitch = true) = 0;
		virtual void processMouseScroll(float v) = 0;
		virtual void setCamera(const float *eyePos, const float *eyeDir) = 0;
		virtual float getZoom(void) const = 0;
		virtual void setDefaults(void)  = 0;

		virtual void setZup(bool state) = 0;


		virtual void release(void) = 0;

	protected:
		virtual ~SimpleCamera() {}
	};


}