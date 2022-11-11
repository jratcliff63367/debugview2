#include "DebugView.h"
#include "CustomGUI.h"
#include "NvRenderDebug.h"
#include "Platform.h"
#include "StringHelper.h"
#include "DebugViewConsole.h"
#include "Timer.h"
#include "imgui.h"
#include "RenderSystem.h"
#include "MeshSystem.h"
#include "NvMath.h"
#include "RenderOptions.h"
#include "GroundPlane.h"
#include "NvLogo.h"
#include "SimpleCamera.h"
#include "KeyValueIni.h"

#include <string.h>
#include <stdio.h>
#include <string>
#include <vector>
#include <assert.h>
#include <unordered_map>

#ifdef _MSC_VER
#pragma warning(disable:4100)
#endif

#define TEST_CUSTOM_GUI 0

#if TEST_CUSTOM_GUI 
#include "IsaacCore.h"
#endif

namespace debugview
{

	nvmath::Mat44 invert(const nvmath::Mat44 &m)
	{
		nvmath::Mat44 inv;

#define det3x3(a0, a1, a2, a3, a4, a5, a6, a7, a8) \
(a0 * (a4*a8 - a7*a5) - a1 * (a3*a8 - a6*a5) + a2 * (a3*a7 - a6*a4))

		inv.column0.x = det3x3(m.column1.y, m.column1.z, m.column1.w, m.column2.y, m.column2.z, m.column2.w, m.column3.y, m.column3.z, m.column3.w);
		inv.column0.y = -det3x3(m.column0.y, m.column0.z, m.column0.w, m.column2.y, m.column2.z, m.column2.w, m.column3.y, m.column3.z, m.column3.w);
		inv.column0.z = det3x3(m.column0.y, m.column0.z, m.column0.w, m.column1.y, m.column1.z, m.column1.w, m.column3.y, m.column3.z, m.column3.w);
		inv.column0.w = -det3x3(m.column0.y, m.column0.z, m.column0.w, m.column1.y, m.column1.z, m.column1.w, m.column2.y, m.column2.z, m.column2.w);

		inv.column1.x = -det3x3(m.column1.x, m.column1.z, m.column1.w, m.column2.x, m.column2.z, m.column2.w, m.column3.x, m.column3.z, m.column3.w);
		inv.column1.y = det3x3(m.column0.x, m.column0.z, m.column0.w, m.column2.x, m.column2.z, m.column2.w, m.column3.x, m.column3.z, m.column3.w);
		inv.column1.z = -det3x3(m.column0.x, m.column0.z, m.column0.w, m.column1.x, m.column1.z, m.column1.w, m.column3.x, m.column3.z, m.column3.w);
		inv.column1.w = det3x3(m.column0.x, m.column0.z, m.column0.w, m.column1.x, m.column1.z, m.column1.w, m.column2.x, m.column2.z, m.column2.w);

		inv.column2.x = det3x3(m.column1.x, m.column1.y, m.column1.w, m.column2.x, m.column2.y, m.column2.w, m.column3.x, m.column3.y, m.column3.w);
		inv.column2.y = -det3x3(m.column0.x, m.column0.y, m.column0.w, m.column2.x, m.column2.y, m.column2.w, m.column3.x, m.column3.y, m.column3.w);
		inv.column2.z = det3x3(m.column0.x, m.column0.y, m.column0.w, m.column1.x, m.column1.y, m.column1.w, m.column3.x, m.column3.y, m.column3.w);
		inv.column2.w = -det3x3(m.column0.x, m.column0.y, m.column0.w, m.column1.x, m.column1.y, m.column1.w, m.column2.x, m.column2.y, m.column2.w);

		inv.column3.x = -det3x3(m.column1.x, m.column1.y, m.column1.z, m.column2.x, m.column2.y, m.column2.z, m.column3.x, m.column3.y, m.column3.z);
		inv.column3.y = det3x3(m.column0.x, m.column0.y, m.column0.z, m.column2.x, m.column2.y, m.column2.z, m.column3.x, m.column3.y, m.column3.z);
		inv.column3.z = -det3x3(m.column0.x, m.column0.y, m.column0.z, m.column1.x, m.column1.y, m.column1.z, m.column3.x, m.column3.y, m.column3.z);
		inv.column3.w = det3x3(m.column0.x, m.column0.y, m.column0.z, m.column1.x, m.column1.y, m.column1.z, m.column2.x, m.column2.y, m.column2.z);

#undef det3x3

		float det = m.column0.x*inv.column0.x + m.column1.x*inv.column0.y + m.column2.x*inv.column0.z + m.column3.x*inv.column0.w;
		if (!det) det = 1;
		float invDet = 1 / det;

		inv.column0 *= invDet;
		inv.column1 *= invDet;
		inv.column2 *= invDet;
		inv.column3 *= invDet;

		return inv;
	}

	typedef std::unordered_map< uint32_t, meshsystem::Mesh * > MeshMap;

	class InputEvent
	{
	public:
		InputEvent(void) {};

		InputEvent(RENDER_DEBUG::InputIds::Enum inputId, 
				float s) : mInputId(inputId), mSensitivity(s)
		{
			if (inputId == RENDER_DEBUG::InputIds::MOUSE_MOVE)
			{
				mEventType = RENDER_DEBUG::InputEvent::ET_POINTER;
			}
		}
		RENDER_DEBUG::InputIds::Enum	mInputId{ RENDER_DEBUG::InputIds::WKEY_UNKNOWN };
		float							mSensitivity{ 1 };
		bool							mState{ false }; // current event state
		RENDER_DEBUG::InputEvent::EvenType mEventType{ RENDER_DEBUG::InputEvent::ET_DIGITAL };
	};

	typedef std::vector< InputEvent > InputEventVector;

	class InputEvents
	{
	public:
		void addInputEvent(const InputEvent &ie)
		{
			mEvents.push_back(ie);
		}
		InputEventVector	mEvents;
	};

	struct EnumClassHash
	{
		template <typename T>
		std::size_t operator()(T t) const
		{
		    return static_cast<std::size_t>(t);
		}
	};

	typedef std::unordered_map< RENDER_DEBUG::InputEventIds::Enum, InputEvents, EnumClassHash > InputEventsMap;

	class MeshInstances
	{
	public:
		MeshInstances(uint32_t meshId,
			uint32_t textureId1,
			float textureTile1,
			uint32_t textureId2,
			float textureTile2,
			uint32_t instanceCount,
			const RENDER_DEBUG::RenderDebugInstance * instances)
		{
			mTextureID1 = textureId1;
			mTextureID2 = textureId2;
			mTextureTile1 = textureTile1;
			mTextureTile2 = textureTile2;
			mMeshId = meshId;
			mInstanceCount = instanceCount;
			if (mInstanceCount)
			{
				mInstances = new RENDER_DEBUG::RenderDebugInstance[mInstanceCount];
				memcpy(mInstances, instances, sizeof(RENDER_DEBUG::RenderDebugInstance)*mInstanceCount);
			}
		}

		~MeshInstances(void)
		{
			delete[]mInstances;
		}

		uint32_t	mMeshId{ 0 };
		uint32_t	mTextureID1{ 0 };
		uint32_t	mTextureID2{ 0 };
		float		mTextureTile1{ 1 };
		float		mTextureTile2{ 1 };
		uint32_t	mInstanceCount{ 0 };
		RENDER_DEBUG::RenderDebugInstance	*mInstances{ nullptr };
	};

	typedef std::vector< MeshInstances * > MeshInstancesVector;

	typedef std::vector< rendersystem::VertexBuffer	* > VertexBufferVector;

	class DebugViewImpl : public DebugView, public RENDER_DEBUG::RenderDebugResource, public RENDER_DEBUG::RenderDebugInterface
	{
	public:
		DebugViewImpl(const char *rootDir)
		{
			for (auto &i : mTextures)
			{
				i = nullptr;
			}
			// Need to load the render debug library
			{
				RENDER_DEBUG::RenderDebug::Desc desc;

				char scratch[512];
			
#ifdef PLATFORM_WINDOWS
				STRING_HELPER::stringFormat(scratch,512,"%s\\%s", rootDir, "NvRenderDebug_x64.dll");
#else
				STRING_HELPER::stringFormat(scratch, 512, "%s/%s", rootDir, "NvRenderDebug_x64.so");
#endif
				printf("Loading DLL from: %s\r\n", scratch);
				desc.dllName = scratch;
				desc.runMode = RENDER_DEBUG::RenderDebug::RM_SERVER;
				desc.renderDebugResource = this;

				desc.allocatorCallback = nullptr;
				desc.errorCallback = nullptr;
				mRenderDebug = RENDER_DEBUG::createRenderDebug(desc);
			}
			mDebugViewConsole = console::DebugViewConsole::create();
			mRenderSystem = rendersystem::RenderSystem::create();
			mMeshSystem = meshsystem::MeshSystem::create(mRenderSystem);
			mRenderOptions = renderoptions::RenderOptions::create();
			mSimpleCamera = simplecamera::SimpleCamera::create();
			mShowConsole = mRenderOptions->getConsoleState();
#if TEST_CUSTOM_GUI 
			mCustomGUI = customgui::CustomGUI::create();
			if (mCustomGUI)
			{
				mCustomGUI->processData(g_IsaacCore, sizeof(g_IsaacCore));
				mCustomGUI->setAppName("IsaacCore");
			}
#endif
		}

		virtual ~DebugViewImpl(void)
		{
			clearMeshInstances();
			clearMeshes();

			if (mSimpleCamera)
			{
				mSimpleCamera->release();
			}

			if (mLogo)
			{
				mLogo->release();
			}
			if (mMeshSystem)
			{
				mMeshSystem->release();
			}
			if (mGroundPlane)
			{
				mGroundPlane->release();
			}

			for (auto &i : mTextures)
			{
				if (i)
				{
					i->release();
				}
			}

			if (mRenderSystem)
			{
				mRenderSystem->release();
			}
			if (mRenderOptions)
			{
				mRenderOptions->release();
			}

			releaseCustomGUI();

			if (mDebugViewConsole)
			{
				mDebugViewConsole->release();
			}
			if (mRenderDebug)
			{
				if (mRenderDebug->isConnected())
				{
					mRenderDebug->sendRemoteCommand("client_stop");
					for (uint32_t i = 0; i < 100; i++)
					{
						mRenderDebug->render(1.0f / 60.0f, nullptr);
					}
				}
				mRenderDebug->release();
			}
		}

		void clearMeshes(void)
		{
			for (auto &i : mMeshes)
			{
				i.second->release();
			}
			mMeshes.clear();
		}

		void processMenuBar(void)
		{
			if (ImGui::BeginMainMenuBar())
			{
				mInFileMenu = ImGui::BeginMenu("File");
				if ( mInFileMenu )
				{
					ImGui::MenuItem("Console", nullptr, &mShowConsole);
					mRenderOptions->process();
					if (mCustomGUI)
					{
						ImGui::MenuItem("UseRemoteCamera", nullptr, &mUseRemoteCamera);
						if (ImGui::MenuItem("Close Remote Application", nullptr, nullptr))
						{
							if (mRenderDebug)
							{
								mRenderDebug->sendRemoteCommand("client_stop");
							}
						}
					}
					ImGui::MenuItem("Quit", "Alt+F4", &mQuit);
					ImGui::EndMenu();
				}
				if (mCustomGUI)
				{
					mCustomGUI->processMenuBar();
				}
				ImGui::EndMainMenuBar();
			}
		}

		const char *getValue(float v)
		{
			static char scratch[512];
			STRING_HELPER::stringFormat(scratch, 512, "%f", v);
			return scratch;
		}

		virtual void process(bool showWindows) override final
		{
			initGraphicsResources();
#if 0 // just for debugging
			// Use sleep timer to intentionally slow down the framerate
			{
				double dtime = mSleepTimer.peekElapsedSeconds();
				while (dtime < (1.0f / 30.0f))
				{
					dtime = mSleepTimer.peekElapsedSeconds();
				}
				mSleepTimer.getElapsedSeconds();
			}
#endif
			if (mRenderOptions->isZup() != mLastZup)
			{
				mLastZup = mRenderOptions->isZup();
				mRenderDebug->sendRemoteCommand("UseZup %s", mLastZup ? "true" : "false");
			}

			mSimpleCamera->setZup(mRenderOptions->isZup());
			mRenderOptions->setConsoleState(mShowConsole);

			if ( mHaveNewCamera )
			{
				mHaveNewCamera = false;
				if (mSimpleCamera)
				{
					mSimpleCamera->setCamera(&mCameraEye.x, &mCameraRot.x);
					saveCamera();
				}
			}
			else if (mFirstAppName)
			{
				const char *appName = getAppName();
				if (appName)
				{
					mFirstAppName = false;
					keyvalueini::KeyValueIni *ini = mRenderOptions ? mRenderOptions->getINI() : nullptr;
					if (ini)
					{
						ini->getKeyValue(appName, "CAMERA_POS_X", mCameraEye.x);
						ini->getKeyValue(appName, "CAMERA_POS_Y", mCameraEye.y);
						ini->getKeyValue(appName, "CAMERA_POS_Z", mCameraEye.z);

						ini->getKeyValue(appName, "CAMERA_ROT_X", mCameraRot.x);
						ini->getKeyValue(appName, "CAMERA_ROT_Y", mCameraRot.y);
						ini->getKeyValue(appName, "CAMERA_ROT_Z", mCameraRot.z);

						mSimpleCamera->setCamera(&mCameraEye.x, &mCameraRot.x);
					}
				}
			}
			else
			{
				const char *appName = getAppName();
				if (appName)
				{
					const float *eyePos = mSimpleCamera->getPosition();
					const float *eyeRot = mSimpleCamera->getRot();

					if (eyePos[0] != mCameraEye.x ||
						eyePos[1] != mCameraEye.y ||
						eyePos[2] != mCameraEye.z ||
						eyeRot[0] != mCameraRot.x ||
						eyeRot[1] != mCameraRot.y ||
						eyeRot[2] != mCameraRot.z )
					{
						mCameraEye = nvmath::Vec3(eyePos[0], eyePos[1], eyePos[2]);
						mCameraRot = nvmath::Vec3(eyeRot[0], eyeRot[1], eyeRot[2]);
						saveCamera();
					}
				}
			}

			float dtime = float(mTimer.getElapsedSeconds());
			if (mLogo)
			{
				mLogo->process(dtime);
			}

			// Check connection status with remote application.
#if !TEST_CUSTOM_GUI
			if (mRenderDebug)
			{
				if (mRenderDebug->isConnected())
				{
					if (mCustomGUI == nullptr)
					{
						mCustomGUI = customgui::CustomGUI::create();
						mFirstRemoteCamera = true;
						mNeedRemoteCameraAck = false;
						mFirstAppName = true;
					}
				}
				else if (mCustomGUI)
				{
					if (mSimpleCamera)
					{
						mSimpleCamera->setDefaults();
					}
					mUseRemoteCamera = false;
					mFirstRemoteCamera = true;
					mNeedRemoteCameraAck = false;
					mFirstAppName = false;
					releaseCustomGUI();
					clearMeshInstances();
					clearMeshes();
				}
				const char *appName = mRenderDebug->getRemoteApplicationName();
				if (appName && mCustomGUI)
				{
					mCustomGUI->setAppName(appName);
				}
			}
#endif

			processMenuBar();

			processInputEvents();

			if (showWindows)
			{
				if (mShowConsole && mDebugViewConsole)
				{
					mDebugViewConsole->process(&mShowConsole);
				}
				if (mDebugViewConsole)
				{
					uint32_t commandCount = mDebugViewConsole->getCommandCount();
					for (uint32_t i = 0; i < commandCount; i++)
					{
						const char *cmd = mDebugViewConsole->getCommand(i);
						if (mRenderDebug)
						{
							mRenderDebug->sendRemoteCommand(cmd);
						}
					}
					mDebugViewConsole->clearCommands();
				}
				if (mCustomGUI)
				{
					mCustomGUI->process(mRenderOptions->isZup());
				}
			}

			if (mRenderDebug)
			{
				if (mCustomGUI)
				{
					uint32_t count = mCustomGUI->getPendingCommandCount();
					for (uint32_t i = 0; i < count; i++)
					{
						const char *cmd = mCustomGUI->getPendingCommand(i);
						if (cmd)
						{
							mRenderDebug->sendRemoteCommand("%s", cmd);
							printf("RemoteCommand: %s\r\n", cmd);
						}
					}
					mCustomGUI->clearPendingCommands();
					count = mCustomGUI->getResourceRequestCount();
					for (uint32_t i = 0; i < count; i++)
					{
						const char *nameSpace = nullptr;
						const char *fileRequest = nullptr;
						if (mCustomGUI->getResourceRequest(i, nameSpace, fileRequest))
						{
							FILE *fph = fopen(fileRequest, "rb");
							if (fph)
							{
								fseek(fph, 0L, SEEK_END);
								size_t flen = ftell(fph);
								fseek(fph, 0L, SEEK_SET);
								if (flen > 0)
								{
									void *data = malloc(flen);
									size_t r = fread(data, flen, 1, fph);
									if (r == 1)
									{
										mRenderDebug->sendRemoteResource(nameSpace, fileRequest, data, uint32_t(flen));
									}
									free(data);
								}
							}
						}
					}
					mCustomGUI->clearResourceRequests();
				}

				uint32_t argc;
				const char **argv = mRenderDebug->getRemoteCommand(argc);
				while (argv)
				{
					bool snarfed = false;
					if (argc)
					{
						const char *cmd = argv[0];

						if (strcmp(cmd, "setcamera_ack") == 0)
						{
							mNeedRemoteCameraAck = false;
							mUseRemoteCamera = true;
							snarfed = true;
						}
						else if (strcmp(cmd, "setcamera") == 0)
						{
							snarfed = true;
							if (argc == 7)
							{
								if (mNeedRemoteCameraAck) // we don't accept set camera commands if we are waiting for an ack!
								{

								}
								else
								{
									mCameraEye.x = (float)atof(argv[1]);
									mCameraEye.y = (float)atof(argv[2]);
									mCameraEye.z = (float)atof(argv[3]);

									mCameraRot.x = (float)atof(argv[4]);
									mCameraRot.y = (float)atof(argv[5]);
									mCameraRot.z = (float)atof(argv[6]);

									if (mFirstRemoteCamera)
									{
										keyvalueini::KeyValueIni *ini = mRenderOptions->getINI();
										if (ini)
										{
											const char *appName = getAppName(); // get the name of the currently selected app
											if (appName)
											{

												mUseRemoteCamera = true;
												mFirstRemoteCamera = false;

												ini->getKeyValue(appName, "CAMERA_POS_X", mCameraEye.x);
												ini->getKeyValue(appName, "CAMERA_POS_Y", mCameraEye.y);
												ini->getKeyValue(appName, "CAMERA_POS_Z", mCameraEye.z);

												ini->getKeyValue(appName, "CAMERA_ROT_X", mCameraRot.x);
												ini->getKeyValue(appName, "CAMERA_ROT_Y", mCameraRot.y);
												ini->getKeyValue(appName, "CAMERA_ROT_Z", mCameraRot.z);

												mSimpleCamera->setCamera(&mCameraEye.x, &mCameraRot.x);

												mRenderDebug->sendRemoteCommand("setcamera %f %f %f %f %f %f",
													mCameraEye.x, mCameraEye.y, mCameraEye.z,
													mCameraRot.x, mCameraRot.y, mCameraRot.z);

												mUseRemoteCamera = false; // don't use the remote camera until we get an ack
												mNeedRemoteCameraAck = true;

											}
										}
									}
									mHaveNewCamera = !mFirstRemoteCamera;
								}
							}
						}
					}
					if (mCustomGUI && !snarfed)
					{
						snarfed = mCustomGUI->processCommand(argc, argv);
						if (!snarfed)
						{
							snarfed = processCommand(argc, argv);
						}
					}
					argv = mRenderDebug->getRemoteCommand(argc);
				}
				clearMeshInstances();

				mRenderDebug->render(dtime, this);
			}

		}

		void clearMeshInstances(void)
		{
			for (auto &i : mDebugRenderTriangles)
			{
				i->release();
			}
			mDebugRenderTriangles.clear();

			for (auto &i : mDebugRenderLines)
			{
				i->release();
			}
			mDebugRenderLines.clear();


			for (auto &i : mMeshInstances)
			{
				delete i;
			}
			mMeshInstances.clear();
		}

		bool processCommand(uint32_t argc, const char **argv)
		{
			bool ret = false;

			if (argc >= 1)
			{
				const char *cmd = argv[0];
				if (strcmp(cmd, "UseRemoteLookAt") == 0)
				{
					ret = true; // TODO
				}
				else
				{
					assert(0);
				}
			}

			return ret;
		}

		virtual void release(void) override final
		{
			delete this;
		}

		void releaseCustomGUI(void)
		{
			if (mCustomGUI)
			{
				mCustomGUI->release();
				mCustomGUI = nullptr;
			}
		}

		/**
		\brief Optional callback to allow the application to load a named resource.

		You do not have to implement this if you do not wish.  It is required for the ability to request a resource remotely.

		\param nameSpace The namespace (type) of resource being requested.
		\param resourceName The name of the source begin requested
		\param len The length of the requested resource returned.

		\return Returns the pointer to the resource.
		*/
		virtual const void *requestResource(const char * nameSpace, const char * resourceName, uint32_t &len) override final
		{
			const void *ret = nullptr;
			len = 0;

			printf("Requesting Resource: [%s]:%s\r\n", nameSpace, resourceName);

			return ret;
		}

		/**
		\brief This method is called when the resource is no longer needed and the application can free up any memory associated with it.

		\param data The resource data that was returned by a previous call to 'requestResource'
		\param len The length of the resource data
		\param nameSpace The namespace (type) of data
		\param resourceName The name of the source

		\return Returns false if this was an unexpected release call.
		*/
		virtual bool releaseResource(const void *data, uint32_t len, const char *nameSpace, const char *resourceName) override final
		{
			bool ret = false;

			printf("releaseResource: [%s]:%s\r\n", nameSpace, resourceName);

			return ret;
		}

		//**************************************************************************
		// RENDER_DEBUG rendering API calls
		//**************************************************************************
		/**
		\brief Implement this method to display lines output from the RenderDebug library

		\param lcount The number of lines to draw (vertex count=lines*2)
		\param vertices The pairs of vertices for each line segment
		\param useZ Whether or not these should be zbuffered
		\param isScreenSpace Whether or not these are in homogeneous screen-space co-ordinates
		*/
		virtual void debugRenderLines(uint32_t lcount,
			const RENDER_DEBUG::RenderDebugVertex *vertices,
			bool useZ,
			bool isScreenSpace) override final
		{
			rendersystem::VertexBuffer *vb = mRenderSystem->createVertexBuffer(lcount * 2, (const rendersystem::LineVertex *)vertices,false);
			mDebugRenderLines.push_back(vb);
		}

		/**
		\brief Implement this method to display solid shaded triangles without any texture source.

		\param tcount The number of triangles to render. (vertex count=tcount*2)
		\param vertices The vertices for each triangle
		\param useZ Whether or not these should be zbuffered
		\param isScreenSpace Whether or not these are in homogeneous screen-space co-ordinates
		*/
		virtual void debugRenderTriangles(uint32_t tcount,
			const RENDER_DEBUG::RenderDebugSolidVertex *vertices,
			bool useZ,
			bool isScreenSpace) override final
		{
			rendersystem::SimpleVertex *simpleVertices = new rendersystem::SimpleVertex[tcount * 3];
			for (uint32_t i = 0; i < tcount * 3; i++)
			{
				const RENDER_DEBUG::RenderDebugSolidVertex &source = vertices[i];
				rendersystem::SimpleVertex &dest = simpleVertices[i];
				dest.mPosition[0] = source.mPos[0];
				dest.mPosition[1] = source.mPos[1];
				dest.mPosition[2] = source.mPos[2];
				dest.mNormal[0] = source.mNormal[0];
				dest.mNormal[1] = source.mNormal[1];
				dest.mNormal[2] = source.mNormal[2];
				dest.mTexel[0] = 0;
				dest.mTexel[1] = 0;
				dest.mColor = source.mColor;
			}
			rendersystem::VertexBuffer *vbuffer = mRenderSystem->createVertexBuffer(tcount * 3, simpleVertices,false);
			if (vbuffer)
			{
				mDebugRenderTriangles.push_back(vbuffer);
			}
			delete[]simpleVertices;
		}

		/**
		\brief Implement this method to display messages which were queued either locally or remotely.

		\param msg A generic informational log message
		*/
		virtual void debugMessage(const char *msg) override final
		{
			if (mDebugViewConsole)
			{
				mDebugViewConsole->addLog("%s", msg);
			}
		}

		/**
		\brief Render a set of instanced triangle meshes.

		This is an optional callback to implement if your renderer can handle instanced
		triangle meshes.  If you don't implement it, then it will default to doing nothing.

		\param meshId The ID of the previously created triangle mesh
		\param textureId1 The ID of the primary texture
		\param textureTile1 The UV tiling rate of the primary texture
		\param textureId2 The ID of the secondary texture
		\param textureTile2 The UV tiling rate of the secondary texture
		\param instanceCount The number of instances to render
		\param instances The array of poses for each instance
		*/
		virtual void renderTriangleMeshInstances(uint32_t meshId,
			uint32_t textureId1,
			float textureTile1,
			uint32_t textureId2,
			float textureTile2,
			uint32_t instanceCount,
			const RENDER_DEBUG::RenderDebugInstance * instances) override final
		{
			MeshInstances *mi = new MeshInstances(meshId, textureId1, textureTile1, textureId2, textureTile2, instanceCount, instances);
			mMeshInstances.push_back(mi);
		}

		/**
		\brief Create a triangle mesh that we can render.  Assumes an indexed triangle mesh.  User provides a *unique* id.  If it is not unique, this will fail.

		This is an method for you to implement if your renderer can handle drawing instanced triangle meshes.
		If it can, then you take the source mesh provided (which may or may not contain indices) and convert it to whatever you internal mesh format is.
		Once you have converted into your own internal mesh format, you should use the meshId provided for future reference to it.

		\param meshId The unique mesh ID
		\param vcount The number of vertices in the triangle mesh
		\param meshVertices The array of vertices
		\param tcount The number of triangles (indices must contain tcount*3 values) If zero, assumed to just be a triangle list (3 vertices per triangle, no indices)
		\param indices The array of triangle mesh indices
		*/
		virtual void createTriangleMesh(uint32_t meshId,
			uint32_t vcount,
			const RENDER_DEBUG::RenderDebugMeshVertex * meshVertices,
			uint32_t tcount,
			const uint32_t * indices) override final
		{
			const auto &found = mMeshes.find(meshId);
			if (found != mMeshes.end())
			{
				(*found).second->release();
				mMeshes.erase(found);
			}
			meshsystem::Mesh *m = mMeshSystem->createMesh(vcount, (const meshsystem::MeshVertex *)meshVertices, tcount, indices);
			mMeshes[meshId] = m;
		}

		/**
		\brief Refreshes a subset of the vertices in the previously created triangle mesh; this is primarily designed to be used for real-time updates of heightfield or similar data.

		This is an method for you to implement if your renderer can handle refreshing the vertices in a previously created triangle mesh

		\param meshId The mesh id of the triangle mesh we are refreshing
		\param vcount The number of vertices to refresh
		\param refreshVertices The array of vertices to update
		\param refreshIndices The array of indices corresponding to which vertices are to be revised.
		*/
		virtual void refreshTriangleMeshVertices(uint32_t meshId,
			uint32_t vcount,
			const RENDER_DEBUG::RenderDebugMeshVertex * refreshVertices,
			const uint32_t * refreshIndices) override final
		{
			const auto &found = mMeshes.find(meshId);
			if (found != mMeshes.end())
			{
				meshsystem::Mesh *m = (*found).second;
				m->refreshVertices(vcount, (const meshsystem::MeshVertex *)refreshVertices, refreshIndices);
			}
		}


		/**
		\brief Release a previously created triangle mesh

		\param meshId The meshId of the previously created triangle mesh.
		*/
		virtual void releaseTriangleMesh(uint32_t meshId) override final
		{
			const auto &found = mMeshes.find(meshId);
			if (found != mMeshes.end())
			{
				(*found).second->release();
				mMeshes.erase(found);
			}
		}

		/**
		\brief Debug visualize a text string rendered using a simple 2d font.

		\param x The X position of the text in normalized screen space 0 is the left of the screen and 1 is the right of the screen.
		\param y The Y position of the text in normalized screen space 0 is the top of the screen and 1 is the bottom of the screen.
		\param scale The scale of the font; these are not true-type fonts, so this is simple sprite scales.  A scale of 0.5 is a nice default value.
		\param shadowOffset The font is displayed with a drop shadow to make it easier to distinguish against the background; a value between 1 to 6 looks ok.
		\param forceFixWidthNumbers This bool controls whether numeric values are printed as fixed width or not.
		\param textColor the 32 bit ARGB value color to use for this piece of text.
		\param textString The string to print on the screen
		*/
		virtual void debugText2D(float	x,
			float	y,
			float	scale,
			float	shadowOffset,
			bool	forceFixWidthNumbers,
			uint32_t textColor,
			const char *textString) override final
		{

		}

		/**
		\brief Create a custom texture associated with this name and id number

		\param id The id number to associated with this texture, id must be greater than 28
		\param textureName The name of the texture associated with this creation call
		*/
		virtual void createCustomTexture(uint32_t id, const char *textureName) override final
		{

		}

		/**
		\brief Render a set of data points, either as wire-frame cross hairs or as a small solid instanced mesh.

		This callback provides the ability to (as rapidly as possible) render a large number of

		\param mode Determines what mode to render the point data
		\param meshId The ID of the previously created triangle mesh if rendering in mesh mode
		\param pointColor The color to render the points with, based on the current arrow color in the render state.
		\param pointScale The scale of the points, based on the arrow size in the current render state.
		\param textureId1 The ID of the primary texture
		\param textureTile1 The UV tiling rate of the primary texture
		\param textureId2 The ID of the secondary texture
		\param textureTile2 The UV tiling rate of the secondary texture
		\param pointCount The number of points to render
		\param points The array of points to render
		*/
		virtual void debugPoints(RENDER_DEBUG::PointRenderMode mode,
			uint32_t meshId,
			uint32_t pointColor,
			float pointScale,
			uint32_t textureId1,
			float textureTile1,
			uint32_t textureId2,
			float textureTile2,
			uint32_t	pointCount,
			const float *points) override final
		{

		}

		/**
		\brief register a digital input event (maps to windows keyboard commands)

		\param eventId The eventId for this input event; if it is a custom event it must be greater than NUM_SAMPLE_FRAMEWORK_INPUT_EVENT_IDS
		\param inputId This the pre-defined keyboard code for this input event.
		*/
		virtual void registerDigitalInputEvent(RENDER_DEBUG::InputEventIds::Enum eventId, RENDER_DEBUG::InputIds::Enum inputId) override final
		{
			InputEvent ie(inputId, 1);
			const auto &found = mInputEvents.find(eventId);
			if (found != mInputEvents.end())
			{
				mInputEvents[eventId].addInputEvent(ie);
			}
			else
			{
				InputEvents evt;
				evt.addInputEvent(ie);
				mInputEvents[eventId] = evt;
			}
		}

		/**
		\brief register a digital input event (maps to windows keyboard commands)

		\param eventId The eventId for this input event; if it is a custom event it must be greater than NUM_SAMPLE_FRAMEWORK_INPUT_EVENT_IDS
		\param sensitivity The sensitivity value associated with this anaglog devent; default value is 1.0
		\param inputId This the pre-defined analog code for this input event.
		*/
		virtual void registerAnalogInputEvent(RENDER_DEBUG::InputEventIds::Enum eventId, float sensitivity, RENDER_DEBUG::InputIds::Enum inputId) override final
		{
			InputEvent ie(inputId, sensitivity);
			const auto &found = mInputEvents.find(eventId);
			if (found != mInputEvents.end())
			{
				mInputEvents[eventId].addInputEvent(ie);
			}
			else
			{
				InputEvents evt;
				evt.addInputEvent(ie);
				mInputEvents[eventId] = evt;
			}
		}

		/**
		\brief unregister a previously registered input event.

		\param eventId The id of the previously registered input event.
		*/
		virtual void unregisterInputEvent(RENDER_DEBUG::InputEventIds::Enum eventId) override final
		{
			const auto &found = mInputEvents.find(eventId);
			if (found != mInputEvents.end())
			{
				mInputEvents.erase(found);
			}
		}

		/**
		\brief Reset all input events to an empty state
		*/
		virtual void resetInputEvents(void) override final
		{
			mInputEvents.clear();
		}

		virtual bool isQuit(void) const override final
		{
			return mQuit;
		}

		virtual void render3D(SetShaderProperties *callback) override final
		{
			if (!callback) return;

			if (mGroundPlane)
			{
				mGroundPlane->render(callback, mRenderOptions->isZup());
			}

			if (mLogo)
			{
				if (mRenderDebug )
				{
					if (!mRenderDebug->isConnected())
					{
						mLogo->render(callback,mRenderOptions->isZup());
					}
				}
				else
				{
					mLogo->render(callback,mRenderOptions->isZup());
				}
			}

			if (mRenderDebug && mRenderDebug->isConnected())
			{
				callback->setCullMode(debugview::SetShaderProperties::FRONT);
				if (!mDebugRenderTriangles.empty())
				{
					rendersystem::Texture *t = mTextures[RENDER_DEBUG::DebugTextures::WHITE];
					if (t)
					{
						callback->setTexture(t->getTextureID());
					}
					RENDER_DEBUG::RenderDebugInstance rinstance;
					callback->setModelMatrix(rinstance.mTransform);
					for (auto &i : mDebugRenderTriangles)
					{
						i->render(nullptr);
					}
				}
				rendersystem::Texture *t = mTextures[RENDER_DEBUG::DebugTextures::IDETAIL02];
				if (t)
				{
					callback->setTexture(t->getTextureID());
				}
				for (auto &mi : mMeshInstances)
				{
					uint32_t meshId = mi->mMeshId;
					const auto &found = mMeshes.find(meshId);
					if (found != mMeshes.end())
					{
						if (mi->mTextureID1 < RENDER_DEBUG::DebugTextures::NUM_TEXTURES)
						{
							t = mTextures[mi->mTextureID1];
							if (t)
							{
								callback->setTexture(t->getTextureID());
							}
						}
						for (uint32_t i = 0; i < mi->mInstanceCount; i++)
						{
							callback->setModelMatrix(mi->mInstances[i].mTransform);
							(*found).second->render();
						}
					}
				}
			}
		}

		void processInputEvents(void)
		{
			if (!mInputState) return;

			for (auto &i : mInputEvents)
			{
				RENDER_DEBUG::InputEventIds::Enum eventId = i.first;
				InputEvents &events = i.second;
				for (auto &ie : events.mEvents)
				{
					if (ie.mEventType == RENDER_DEBUG::InputEvent::ET_POINTER)
					{
						// Send all mouse events
						uint32_t mcount = mInputState->getMouseMovementCount();
						for (uint32_t j = 0; j < mcount; j++)
						{
							RENDER_DEBUG::InputEvent ievent;
							ievent.mEventType = ie.mEventType;
							ievent.mDigitalValue = true;
							ievent.mId = eventId;
							mInputState->getMouseMovement(j, ievent);
							mRenderDebug->sendInputEvent(ievent);
						}
						mInputState->clearMouseMovement();
					}
					else
					{
						bool state = mInputState->getKeyState(ie.mInputId);
						if (state != ie.mState)
						{
							ie.mState = state;
							RENDER_DEBUG::InputEvent ievent;
							ievent.mEventType = ie.mEventType;
							ievent.mDigitalValue = state;
							ievent.mId = eventId;
							mInputState->getInputEventProperties(ievent);
							mRenderDebug->sendInputEvent(ievent);
						}
					}
				}
			}
		}

		virtual void setInputState(InputState *inputState) override final
		{
			mInputState = inputState;
		}

		virtual bool useRemoteCamera(void) const override final
		{
			return mCustomGUI ? mUseRemoteCamera : false;
		}

		virtual renderoptions::RenderOptions *getRenderOptions(void) override final
		{
			return mRenderOptions;
		}

		void loadDebugTextures(void)
		{
			for (auto &i : mTextures)
			{
				i = nullptr;
			}
			mTextures[RENDER_DEBUG::DebugTextures::TNULL] = mRenderSystem->createTexture("media/textures/null.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL01] = mRenderSystem->createTexture("media/textures/idetail01.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL02] = mRenderSystem->createTexture("media/textures/idetail02.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL03] = mRenderSystem->createTexture("media/textures/idetail03.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL04] = mRenderSystem->createTexture("media/textures/idetail04.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL05] = mRenderSystem->createTexture("media/textures/idetail05.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL06] = mRenderSystem->createTexture("media/textures/idetail06.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL07] = mRenderSystem->createTexture("media/textures/idetail07.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL08] = mRenderSystem->createTexture("media/textures/idetail08.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL09] = mRenderSystem->createTexture("media/textures/idetail09.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL10] = mRenderSystem->createTexture("media/textures/idetail10.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL11] = mRenderSystem->createTexture("media/textures/idetail11.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL12] = mRenderSystem->createTexture("media/textures/idetail12.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL13] = mRenderSystem->createTexture("media/textures/idetail13.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL14] = mRenderSystem->createTexture("media/textures/idetail14.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL15] = mRenderSystem->createTexture("media/textures/idetail15.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL16] = mRenderSystem->createTexture("media/textures/idetail16.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL17] = mRenderSystem->createTexture("media/textures/idetail17.dds");
			mTextures[RENDER_DEBUG::DebugTextures::IDETAIL18] = mRenderSystem->createTexture("media/textures/idetail18.dds");
			mTextures[RENDER_DEBUG::DebugTextures::WHITE] = mRenderSystem->createTexture("media/textures/white.dds");
			mTextures[RENDER_DEBUG::DebugTextures::BLUE_GRAY] = mRenderSystem->createTexture("media/textures/blue_gray.dds");
			mTextures[RENDER_DEBUG::DebugTextures::BROWN] = mRenderSystem->createTexture("media/textures/brown.dds");
			mTextures[RENDER_DEBUG::DebugTextures::DARK_RED] = mRenderSystem->createTexture("media/textures/dark_red.dds");
			mTextures[RENDER_DEBUG::DebugTextures::GOLD] = mRenderSystem->createTexture("media/textures/gold.dds");
			mTextures[RENDER_DEBUG::DebugTextures::GRAY] = mRenderSystem->createTexture("media/textures/gray.dds");
			mTextures[RENDER_DEBUG::DebugTextures::GREEN] = mRenderSystem->createTexture("media/textures/green.dds");
			mTextures[RENDER_DEBUG::DebugTextures::INDIGO] = mRenderSystem->createTexture("media/textures/indigo.dds");
			mTextures[RENDER_DEBUG::DebugTextures::LAVENDER] = mRenderSystem->createTexture("media/textures/lavender.dds");
			mTextures[RENDER_DEBUG::DebugTextures::LIGHT_TORQUISE] = mRenderSystem->createTexture("media/textures/light_torquise.dds");
			mTextures[RENDER_DEBUG::DebugTextures::LIGHT_YELLOW] = mRenderSystem->createTexture("media/textures/light_yellow.dds");
			mTextures[RENDER_DEBUG::DebugTextures::LIME] = mRenderSystem->createTexture("media/textures/lime.dds");
			mTextures[RENDER_DEBUG::DebugTextures::ORANGE] = mRenderSystem->createTexture("media/textures/orange.dds");
			mTextures[RENDER_DEBUG::DebugTextures::PURPLE] = mRenderSystem->createTexture("media/textures/purple.dds");
			mTextures[RENDER_DEBUG::DebugTextures::RED] = mRenderSystem->createTexture("media/textures/red.dds");
			mTextures[RENDER_DEBUG::DebugTextures::ROSE] = mRenderSystem->createTexture("media/textures/rose.dds");
			mTextures[RENDER_DEBUG::DebugTextures::TORQUISE] = mRenderSystem->createTexture("media/textures/torquise.dds");
			mTextures[RENDER_DEBUG::DebugTextures::YELLOW] = mRenderSystem->createTexture("media/textures/yellow.dds");
			mTextures[RENDER_DEBUG::DebugTextures::WOOD1] = mRenderSystem->createTexture("media/textures/wood1.dds");
			mTextures[RENDER_DEBUG::DebugTextures::WOOD2] = mRenderSystem->createTexture("media/textures/wood2.dds");
			mTextures[RENDER_DEBUG::DebugTextures::SPHERE1] = mRenderSystem->createTexture("media/textures/spheremap1.dds");
			mTextures[RENDER_DEBUG::DebugTextures::SPHERE2] = mRenderSystem->createTexture("media/textures/spheremap2.dds");
			mTextures[RENDER_DEBUG::DebugTextures::SPHERE3] = mRenderSystem->createTexture("media/textures/spheremap3.dds");
			mTextures[RENDER_DEBUG::DebugTextures::SPHERE4] = mRenderSystem->createTexture("media/textures/spheremap4.dds");
		}

		virtual simplecamera::SimpleCamera * getSimpleCamera(void) const override final
		{
			return mSimpleCamera;
		}

		void initGraphicsResources(void)
		{
			if (mLogo == nullptr)
			{
				mLogo = nvlogo::NvLogo::create(mRenderSystem, mMeshSystem);
				mGroundPlane = groundplane::GroundPlane::create(mRenderSystem);
				loadDebugTextures();
			}
		}

		virtual void renderLines(SetShaderProperties *callback) override final
		{
			if (!mRenderDebug)
				return;
			if (!mRenderDebug->isConnected()) return;

			if (callback)
			{
				RENDER_DEBUG::RenderDebugInstance instance;
				callback->setModelMatrix(instance.mTransform);
			}
			for (auto &i : mDebugRenderLines)
			{
				i->render(nullptr);
			}
		}

		virtual void setViewProj(const nvmath::Mat44 &view, 
								const nvmath::Mat44 &proj, 
								uint32_t screenWidth, 
								uint32_t screenHeight) override final
		{
			mView				= view;
			mProjection			= proj;
			mScreenWidth		= screenWidth;
			mScreenHeight		= screenHeight;
			if (mRenderDebug)
			{
				nvmath::Mat44 invView = mView.inverseRT();
				mRenderDebug->setViewMatrix(&invView.column0.x);
				mRenderDebug->setProjectionMatrix(&mProjection.column0.x);
			}
		}

		// Using the previously provided view and projection matrices (and screen size) maps these mouse inputs
		// and transmits them to the remove client
		virtual void mouseDown(int32_t mouseX, int32_t mouseY) override final
		{

			float x = ((float)mouseX / (float)mScreenWidth) * 2.0f - 1.0f;
			float y = ((float)mouseY / (float)mScreenHeight) * 2.0f - 1.0f;

			nvmath::Mat44 invView = mView.inverseRT();

			nvmath::Mat44 viewProj = mProjection*invView;
			nvmath::Mat44 invViewProj = invert(viewProj);	// Must do a *full* 4x4 matrix inversion

			nvmath::Vec4 screenPoint(x, -y, 0, 1.0f);

			nvmath::Vec4 worldPos = invViewProj.transform(screenPoint);

			if (worldPos.w > 0)
			{
				float recip = 1.0f / worldPos.w;
				worldPos *= recip;
			}

			nvmath::Vec3 origin(mView.getPosition());
			nvmath::Vec3 rayDir(worldPos.x - origin.x, worldPos.y - origin.y, worldPos.z - origin.z);
			rayDir.normalize();
			if (mRenderDebug)
			{
				mMouseDown = true;
				mRenderDebug->sendRemoteCommand("mouseDown %0.5f %0.5f %0.5f  %0.5f %0.5f %0.5f %s %0.5f %0.5f %s %s %s %d %d",
					origin.x,origin.y,origin.z,
					rayDir.x,rayDir.y, rayDir.z,
					"true",
					0,0,
					"false",
					"false",
					"true",
					mouseX,
					mouseY);

			}
		}

		virtual void mouseUp(void) override final
		{
			if (mMouseDown)
			{
				mMouseDown = false;
				if (mRenderDebug)
				{
					mRenderDebug->sendRemoteCommand("mouseUp");
				}
			}
		}

		const char * getAppName(void)
		{
			const char *ret = nullptr;

			const char *appName = mRenderDebug->getRemoteApplicationName();
			if (appName && strlen(appName))
			{
				char scratch[512];
				char *dest = scratch;
				char *eod = &scratch[511];
				const char *src = appName;
				while (*src && dest < eod )
				{
					char c = *src++;
					if (c == 32)
					{
						c = '_';
					}
					*dest++ = c;
				}
				*dest = 0;
				mAppName = std::string(scratch);
				ret = mAppName.c_str();
			}


			return ret;
		}

		void saveCamera(void)
		{
			if (mRenderOptions)
			{
				keyvalueini::KeyValueIni *ini = mRenderOptions->getINI();
				if (ini)
				{
					const char *appName = getAppName(); // get the name of the currently selected app
					if (appName)
					{
						ini->setKeyValue(appName, "CAMERA_POS_X", getValue(mCameraEye.x));
						ini->setKeyValue(appName, "CAMERA_POS_Y", getValue(mCameraEye.y));
						ini->setKeyValue(appName, "CAMERA_POS_Z", getValue(mCameraEye.z));
						ini->setKeyValue(appName, "CAMERA_ROT_X", getValue(mCameraRot.x));
						ini->setKeyValue(appName, "CAMERA_ROT_Y", getValue(mCameraRot.y));
						ini->setKeyValue(appName, "CAMERA_ROT_Z", getValue(mCameraRot.z));
						mRenderOptions->needSave();
					}
				}
			}
		}

		virtual bool inMenus(void) const override final
		{
			bool ret =  mCustomGUI ? mCustomGUI->inMenus() : false;
			if (!ret) ret = mInFileMenu;
			return ret;
		}

		virtual bool isValid(void) const override final
		{
			return mRenderDebug ? true : false;
		}

		std::string						mAppName;
		bool							mMouseDown{ false };
		uint32_t						mScreenWidth{ 1024 };
		uint32_t						mScreenHeight{ 768 };
		nvmath::Mat44					mView{ nvmath::NvIdentity };
		nvmath::Mat44					mProjection{ nvmath::NvIdentity };
		simplecamera::SimpleCamera		*mSimpleCamera{ nullptr };
		renderoptions::RenderOptions	*mRenderOptions{ nullptr };
		InputEventsMap					mInputEvents;
		console::DebugViewConsole		*mDebugViewConsole{ nullptr };
		bool							mQuit{ false };
		bool							mShowConsole{ false };
		timer::Timer					mTimer;
		timer::Timer					mSleepTimer;
		RENDER_DEBUG::RenderDebug		*mRenderDebug{ nullptr };
		customgui::CustomGUI			*mCustomGUI{ nullptr };
		rendersystem::RenderSystem		*mRenderSystem{ nullptr };
		meshsystem::MeshSystem			*mMeshSystem{ nullptr };
		MeshMap							mMeshes;
		MeshInstancesVector				mMeshInstances;
		VertexBufferVector				mDebugRenderTriangles;
		VertexBufferVector				mDebugRenderLines;

		bool							mInFileMenu{ false };
		bool							mFirstAppName{ false };
		bool							mFirstRemoteCamera{ false };
		bool							mNeedRemoteCameraAck{ false };
		bool							mUseRemoteCamera{ false };
		bool							mHaveNewCamera{ false };
		nvmath::Vec3					mCameraEye{ 0,0,0 };
		nvmath::Vec3					mCameraRot{ 0,0,0, };
		InputState						*mInputState{ nullptr };
		nvlogo::NvLogo					*mLogo{ nullptr };
		rendersystem::Texture			*mTextures[RENDER_DEBUG::DebugTextures::NUM_TEXTURES];
		groundplane::GroundPlane		*mGroundPlane{ nullptr };
		bool							mLastZup{ false };
	};

DebugView *DebugView::create(const char *rootDir)
{
	auto ret = new DebugViewImpl(rootDir);
	return static_cast<DebugView *>(ret);
}


}
