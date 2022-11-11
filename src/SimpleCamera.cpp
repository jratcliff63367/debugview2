#include "NvMath.h"
#include "SimpleCamera.h"
#include <stdio.h>

#ifdef _MSC_VER
#pragma warning(disable:4100)
#endif

namespace simplecamera
{

#define LOW_CAMERA_SPEED 0.1f
#define HIGH_CAMERA_SPEED 10.0f


	static float lerp(float ratio, float low, float high)
	{
		return (high - low)*ratio + low;
	}

	static void EulerToMat33(const float e[3], float matrix[9])
	{
		float c1 = cosf(e[2]);
		float s1 = sinf(e[2]);
		float c2 = cosf(e[1]);
		float s2 = sinf(e[1]);
		float c3 = cosf(e[0]);
		float s3 = sinf(e[0]);

		matrix[3 * 0 + 0] = c1*c2;
		matrix[3 * 0 + 1] = -s1*c2;
		matrix[3 * 0 + 2] = s2;

		matrix[3 * 1 + 0] = (s1*c3) + (c1*s2*s3);
		matrix[3 * 1 + 1] = (c1*c3) - (s1*s2*s3);
		matrix[3 * 1 + 2] = -c2*s3;

		matrix[3 * 2 + 0] = (s1*s3) - (c1*s2*c3);
		matrix[3 * 2 + 1] = (c1*s3) + (s1*s2*c3);
		matrix[3 * 2 + 2] = c2*c3;


	}

	class SimpleCameraImpl : public SimpleCamera
	{
	public:
		SimpleCameraImpl(void) : mGamepadPitchInc(0.0f),
			mGamepadYawInc(0.0f),
			mGamepadForwardInc(0.0f),
			mGamepadLateralInc(0.0f),
			mGamepadUpDownInc(0.0f)
		{
			mCameraSpeed = 4.0f;
			mPitchMin = -nvmath::NvHalfPi*0.99f;
			mPitchMax = nvmath::NvHalfPi*0.99f;

			setDefaults();
		}

		virtual ~SimpleCameraImpl(void)
		{

		}

		void applyChanges(float dtime)
		{
			mTargetYaw += mGamepadYawInc;
			mTargetPitch += mGamepadPitchInc;

			if (mTargetPitch < mPitchMin)
			{
				mTargetPitch = mPitchMin;
			}
			if (mTargetPitch > mPitchMax)
			{
				mTargetPitch = mPitchMax;
			}

			nvmath::Mat33 matrix;

			float euler[3];
			getEuler(euler);
			getRotation(euler, matrix);

			float lateral[3];
			float forward[3];
			float updown[3];

			float lateralv = mGamepadLateralInc*mCameraSpeed*dtime;
			float updownv = mGamepadUpDownInc*mCameraSpeed*dtime;
			float forwardv = -mGamepadForwardInc*mCameraSpeed*dtime;

			lateral[0] = matrix.column0.x * lateralv;
			lateral[1] = matrix.column0.y * lateralv;
			lateral[2] = matrix.column0.z * lateralv;

			updown[0] = matrix.column1.x * updownv;
			updown[1] = matrix.column1.y * updownv;
			updown[2] = matrix.column1.z * updownv;

			forward[0] = matrix.column2.x * forwardv;
			forward[1] = matrix.column2.y * forwardv;
			forward[2] = matrix.column2.z * forwardv;

			mEyePosition[0] = mEyePosition[0] + lateral[0] + updown[0] + forward[0];
			mEyePosition[1] = mEyePosition[1] + lateral[1] + updown[1] + forward[1];
			mEyePosition[2] = mEyePosition[2] + lateral[2] + updown[2] + forward[2];

			mDirection.x = -matrix.column2.x;
			mDirection.y = -matrix.column2.y;
			mDirection.z = -matrix.column2.z;

		}

		virtual void release(void) override final
		{
			delete this;
		}

		virtual const float *getPosition(void) const override final
		{
			return mEyePosition;
		}

		void getEuler(float *rot)
		{
			if (mZup)
			{
				rot[0] = -mTargetPitch + nvmath::NvPi;
				rot[1] = 0;
				rot[2] = -mTargetYaw;
			}
			else
			{
				rot[0] = -mTargetPitch;
				rot[1] = -mTargetYaw;
				rot[2] = 0;
			}
		}


		virtual const float *getViewMatrix(void) override final
		{
			nvmath::Vec3 rot;
			getEuler(&rot.x);
			nvmath::Mat33 m;
			getRotation(&rot.x, m);

			mViewMatrix = nvmath::Mat44(nvmath::NvIdentity);

			mViewMatrix.column0.x = m.column0.x;
			mViewMatrix.column0.y = m.column0.y;
			mViewMatrix.column0.z = m.column0.z;

			mViewMatrix.column1.x = m.column1.x;
			mViewMatrix.column1.y = m.column1.y;
			mViewMatrix.column1.z = m.column1.z;

			mViewMatrix.column2.x = m.column2.x;
			mViewMatrix.column2.y = m.column2.y;
			mViewMatrix.column2.z = m.column2.z;

			mViewMatrix.setPosition(nvmath::Vec3(mEyePosition[0], mEyePosition[1], mEyePosition[2]));

			return &mViewMatrix.column0.x;
		}

		virtual void processKeyboard(SimpleCamera_Movement direction, float deltaTime) override final
		{
			switch (direction)
			{
			case SimpleCamera_Movement::NUM0:
				mCameraSpeed = lerp(0, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM1:
				mCameraSpeed = lerp(0.1f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM2:
				mCameraSpeed = lerp(0.2f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM3:
				mCameraSpeed = lerp(0.3f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM4:
				mCameraSpeed = lerp(0.4f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM5:
				mCameraSpeed = lerp(0.5f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM6:
				mCameraSpeed = lerp(0.6f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM7:
				mCameraSpeed = lerp(0.7f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM8:
				mCameraSpeed = lerp(0.8f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::NUM9:
				mCameraSpeed = lerp(0.9f, LOW_CAMERA_SPEED, HIGH_CAMERA_SPEED);
				break;
			case SimpleCamera_Movement::HOME:
				setDefaults();
				break;
			case SimpleCamera_Movement::FORWARD:
				mGamepadForwardInc = 1.0f;
				break;
			case SimpleCamera_Movement::BACKWARD:
				mGamepadForwardInc = -1;
				break;
			case SimpleCamera_Movement::LEFT:
				mGamepadLateralInc = -1.0f;
				break;
			case SimpleCamera_Movement::RIGHT:
				mGamepadLateralInc = 1.0f;
				break;
			case SimpleCamera_Movement::UP:
				mGamepadUpDownInc = 1.0f;
				break;
			case SimpleCamera_Movement::DOWN:
				mGamepadUpDownInc = -1.0f;
				break;
			case SimpleCamera_Movement::FASTER:
				mCameraSpeed *= 1.2f;
				break;
			case SimpleCamera_Movement::SLOWER:
				mCameraSpeed *= 0.8f;
				break;
			default:
				break;
			}
			applyChanges(deltaTime);
			mGamepadForwardInc = 0;
			mGamepadLateralInc = 0;
			mGamepadUpDownInc = 0;
		}

		virtual void processMouseMovement(float xoffset, float yoffset, bool constrainPitch = true) override final
		{
			mTargetPitch += (float)yoffset*0.001f;
			mTargetYaw += (float)-xoffset*0.001f;
			applyChanges(0.0f);
		}

		virtual void processMouseScroll(float v) override final
		{

		}

		virtual void setCamera(const float *eyePos, const float *eyeDir) override final
		{
			mEyePosition[0] = eyePos[0];
			mEyePosition[1] = eyePos[1];
			mEyePosition[2] = eyePos[2];

			mTargetPitch = eyeDir[0];
			mTargetYaw = eyeDir[1];

			// Clamp pitch
			if (mTargetPitch < mPitchMin)
			{
				mTargetPitch = mPitchMin;
			}
			if (mTargetPitch > mPitchMax)
			{
				mTargetPitch = mPitchMax;
			}
			applyChanges(0);
		}

		virtual float getZoom(void) const override final
		{
			return 45.0f;
		}

		virtual void setDefaults(void) override final
		{
			mEyePosition[0] = 2.78596163f;
			mEyePosition[1] = 0.887306571f;
			mEyePosition[2] = -0.123658434f;
			if (mZup)
			{
				float temp = mEyePosition[1];
				mEyePosition[1] = mEyePosition[2];
				mEyePosition[2] = temp;
			}
			mTargetPitch = -0.175999910f;
			mTargetYaw = 1.49199796f;

			applyChanges(0);
		}


		virtual const float *getRot(void) override final
		{
			mCameraRot[0] = mTargetPitch;
			mCameraRot[1] = mTargetYaw;
			mCameraRot[2] = 0;
			return mCameraRot;
		}

		virtual void setZup(bool state) override final
		{
			if (state != mZup)
			{
				mZup = state;
				setDefaults();
				applyChanges(0);
			}
		}

		virtual const float *getDirection(void) override final
		{
			return &mDirection.x;
		}

		void getRotation(const float *euler,nvmath::Mat33 &matrix)
		{
			EulerToMat33(euler, &matrix.column0.x);
			if (mZup)
			{
				nvmath::Quat q(matrix);
				nvmath::Quat zup(0.70710677f, 0, 0, -0.70710677f);
				nvmath::Quat combined = q*zup;
				matrix = nvmath::Mat33(combined);
			}
		}

		bool			mZup{ false };
		float			mCameraSpeed;
		float			mPitchMin;
		float			mPitchMax;
		float			mCameraRot[3];

		float			mTargetYaw;
		float			mTargetPitch;

		float			mGamepadPitchInc;
		float			mGamepadYawInc;
		float			mGamepadForwardInc;
		float			mGamepadLateralInc;
		float			mGamepadUpDownInc;

		float			mEyePosition[3];
		nvmath::Mat44	mViewMatrix;
		nvmath::Vec3	mDirection{ 1,0,0 };
	};


SimpleCamera *SimpleCamera::create(void)
{
	auto ret = new SimpleCameraImpl;
	return static_cast<SimpleCamera *>(ret);
}

}