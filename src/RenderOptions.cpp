#include "RenderOptions.h"
#include "imgui.h"
#include "NvMath.h"
#include "KeyValueIni.h"
#include "Timer.h"
#include "StringHelper.h"

namespace renderoptions
{

	const float SAVE_TIME = 0.1f;

	class RenderOptionsImpl : public RenderOptions
	{
	public:
		RenderOptionsImpl(void)
		{
			mINI = keyvalueini::KeyValueIni::create("RenderOptions.ini", nullptr, 0, nullptr, nullptr);
			if (mINI)
			{
				mINI->getKeyValue("RENDER_OPTIONS", "NEAR_PLANE", mNearPlane);
				mINI->getKeyValue("RENDER_OPTIONS", "FAR_PLANE", mFarPlane);
				mINI->getKeyValue("RENDER_OPTIONS", "SHADOW_PROJECTION_DISTANCE", mShadowProjectionDistance);
				mINI->getKeyValue("RENDER_OPTIONS", "LIGHT_YAW", mLightYaw);
				mINI->getKeyValue("RENDER_OPTIONS", "LIGHT_PITCH", mLightPitch);
				mINI->getKeyValue("RENDER_OPTIONS", "LIGHT_DISTANCE", mLightDistance);
				mINI->getKeyValue("RENDER_OPTIONS", "WINDOW_WIDTH", mWindowWidth);
				mINI->getKeyValue("RENDER_OPTIONS", "WINDOW_HEIGHT", mWindowHeight);
				mINI->getKeyValue("RENDER_OPTIONS", "WINDOW_POSX", mWindowPosX);
				mINI->getKeyValue("RENDER_OPTIONS", "WINDOW_POSY", mWindowPosY);
				mINI->getKeyValue("RENDER_OPTIONS", "SHOW_CONSOLE", mShowConsole);
				mINI->getKeyValue("RENDER_OPTIONS", "ZUP", mZup);
			}
		}

		virtual ~RenderOptionsImpl(void)
		{
			saveSettings();
			if (mINI)
			{
				mINI->release();
			}
		}

		virtual void saveSettings(void) override final
		{
			if (mINI)
			{
				mINI->setKeyValue("RENDER_OPTIONS", "NEAR_PLANE", getValue(mNearPlane));
				mINI->setKeyValue("RENDER_OPTIONS", "FAR_PLANE", getValue(mFarPlane));
				mINI->setKeyValue("RENDER_OPTIONS", "SHADOW_PROJECTION_DISTANCE", getValue(mShadowProjectionDistance));
				mINI->setKeyValue("RENDER_OPTIONS", "LIGHT_YAW", getValue(mLightYaw));
				mINI->setKeyValue("RENDER_OPTIONS", "LIGHT_PITCH", getValue(mLightPitch));
				mINI->setKeyValue("RENDER_OPTIONS", "LIGHT_DISTANCE", getValue(mLightDistance));
				mINI->setKeyValue("RENDER_OPTIONS", "WINDOW_WIDTH", getValue(mWindowWidth));
				mINI->setKeyValue("RENDER_OPTIONS", "WINDOW_HEIGHT", getValue(mWindowHeight));
				mINI->setKeyValue("RENDER_OPTIONS", "WINDOW_POSX", getValue(mWindowPosX));
				mINI->setKeyValue("RENDER_OPTIONS", "WINDOW_POSY", getValue(mWindowPosY));
				mINI->setKeyValue("RENDER_OPTIONS", "SHOW_CONSOLE", mShowConsole ? "true" : "false");
				mINI->setKeyValue("RENDER_OPTIONS", "ZUP", mZup ? "true" : "false");
				mINI->save("RenderOptions.ini");
			}
		}

		const char *getValue(int32_t v)
		{
			static char scratch[512];
			STRING_HELPER::stringFormat(scratch, 512, "%d", v);
			return scratch;
		}


		const char *getValue(float v)
		{
			static char scratch[512];
			STRING_HELPER::stringFormat(scratch,512, "%f", v);
			return scratch;
		}

		virtual void process(void) override final
		{
			if (  ImGui::BeginMenu("Render Options", true) )
			{
				if (ImGui::Checkbox("Show Shadow", &mShowShadows))
				{
					needSave();
				}
				if (ImGui::Checkbox("Z-Up Axis", &mZup))
				{
					needSave();
				}
				if (ImGui::SliderFloat("Shadow Projection Distance", &mShadowProjectionDistance, 1.0f, 100.0f))
				{
					needSave();
				}
				if (ImGui::SliderFloat("NearPlane", &mNearPlane, 0.1f, mFarPlane))
				{
					needSave();
				}
				if (ImGui::SliderFloat("FarPlane", &mFarPlane, mNearPlane, 100.0f))
				{
					needSave();
				}
				if (ImGui::SliderFloat("LightYaw", &mLightYaw, 0, 360.0f))
				{
					needSave();
				}
				if (ImGui::SliderFloat("LightPitch", &mLightPitch, -90, 90))
				{
					needSave();
				}
				if (ImGui::SliderFloat("LightDistance", &mLightDistance, 0.1f, 100.0f))
				{
					needSave();
				}
				ImGui::EndMenu();
			}
			if (mNeedSave)
			{
				if (mTime.peekElapsedSeconds() >= SAVE_TIME)
				{
					saveSettings();
					mNeedSave = false;
				}
			}
		}

		virtual void needSave(void) override final
		{
			mNeedSave = true;
			mTime.getElapsedSeconds();
		}

		virtual void release(void) override final
		{
			delete this;
		}

		virtual bool getShowShadows(void) const override final
		{
			return mShowShadows;
		}

		virtual float getShadowProjectionDistance(void) const override final
		{
			return mShadowProjectionDistance;
		}

		virtual float getNearPlane(void) const override final
		{
			return mNearPlane;
		}

		virtual float getFarPlane(void) const override final
		{
			return mFarPlane;
		}

		virtual const float *getLightPosition(void) override final
		{
			float heading = nvmath::NvDeg2Rad(mLightYaw);
			float pitch = nvmath::NvDeg2Rad(mLightPitch);

			if (mZup)
			{
				mLightPosition.x = cosf(heading)*sinf(pitch)*mLightDistance;
				mLightPosition.y = sinf(heading)*sinf(pitch)*mLightDistance;
				mLightPosition.z = cosf(pitch)*mLightDistance;
			}
			else
			{
				mLightPosition.x = cosf(heading)*sinf(pitch)*mLightDistance;
				mLightPosition.z = sinf(heading)*sinf(pitch)*mLightDistance;
				mLightPosition.y = cosf(pitch)*mLightDistance;
			}

			return &mLightPosition.x;
		}

		virtual void getWindowSize(int32_t &width, int32_t &height) override final
		{
			width = mWindowWidth;
			height = mWindowHeight;
		}

		virtual void setWindowSize(int32_t width, int32_t height) override final
		{
			if (width != mWindowWidth || height != mWindowHeight)
			{
				mWindowWidth = width;
				mWindowHeight = height;
				needSave();
			}
		}

		virtual void getWindowPos(int32_t &posX, int32_t &posY) override final
		{
			posX = mWindowPosX;
			posY = mWindowPosY;
		}

		virtual void setWindowPos(int32_t posX, int32_t posY) override final
		{
			if (posX != mWindowPosX || posY != mWindowPosY)
			{
				mWindowPosX = posX;
				mWindowPosY = posY;
				needSave();
			}
		}

		virtual keyvalueini::KeyValueIni *getINI(void) const override final
		{
			return mINI;
		}

		virtual void setConsoleState(bool state) override final
		{
			if (state != mShowConsole)
			{
				mShowConsole = state;
				needSave();
			}
		}

		virtual bool getConsoleState(void) const override final
		{
			return mShowConsole;
		}

		virtual bool isZup(void) const override final
		{
			return mZup;
		}

		virtual void setZup(bool state) override final
		{
			if (state != mZup)
			{
				mZup = state;
				needSave();
			}
		}

		bool				mZup{ false };
		bool				mShowConsole{ false };
		bool				mShowShadows{ true };
		float				mNearPlane{ 21.054f };
		float				mFarPlane{ 61.0f };
		float				mShadowProjectionDistance{ 10 };

		int32_t				mWindowWidth{ 1024 };
		int32_t				mWindowHeight{ 768 };
		int32_t				mWindowPosX{ 0 };
		int32_t				mWindowPosY{ 31 };

		nvmath::Vec3		mLightPosition;
		float				mLightYaw{ 142.185f };
		float				mLightPitch{ 33.0f };
		float				mLightDistance{ 23.0f };
		keyvalueini::KeyValueIni	*mINI{ nullptr };
		bool				mNeedSave{ false };
		timer::Timer		mTime;
	};

RenderOptions *RenderOptions::create(void)
{
	auto ret = new RenderOptionsImpl;
	return static_cast<RenderOptions *>(ret);
}


}

