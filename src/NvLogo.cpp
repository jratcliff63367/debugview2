#include "NvLogo.h"
#include "RenderSystem.h"
#include "MeshSystem.h"
#include "DebugView.h"
#include "NvMath.h"
#include "NvRenderDebug.h"

#ifdef _MSC_VER
#pragma warning(disable:4100)
#endif

namespace nvlogo
{

	class NvLogoImpl : public NvLogo
	{
	public:
		NvLogoImpl(rendersystem::RenderSystem *renderSystem,meshsystem::MeshSystem *meshSystem) : mRenderSystem(renderSystem), mMeshSystem(meshSystem)
		{
			if (mMeshSystem)
			{
				mMesh = mMeshSystem->loadMesh("media/meshes/nvlogo.obj",0.01f,0xD0FFD0);
			}
			if (mRenderSystem)
			{
				mLogoTexture = mRenderSystem->createTexture("media/textures/logo.dds");
			}
			mInstance.mTransform[0] = 0;
			mInstance.mTransform[1] = 0.55f;
			mInstance.mTransform[2] = 0;

		}

		virtual ~NvLogoImpl(void)
		{
			if (mLogoTexture)
			{
				mLogoTexture->release();
			}
		}

		virtual void	render(debugview::SetShaderProperties *callback,bool isZup) override final
		{
			if (callback)
			{
				callback->setCullMode(debugview::SetShaderProperties::FRONT);
				if (mLogoTexture)
				{
					callback->setTexture(mLogoTexture->getTextureID());
				}

				nvmath::Quat q(nvmath::NvIdentity);
				if (isZup)
				{
					q.fromRollPitchYaw(0, 0, mHeading);
				}
				else
				{
					q.fromRollPitchYaw(0, mHeading, 0);
				}


				nvmath::Mat33 m(q);

				mInstance.mTransform[0] = 0;
				mInstance.mTransform[1] = 0.55f;
				mInstance.mTransform[2] = 0;

				if (isZup)
				{
					nvmath::Mat33 rm = nvmath::Mat33(nvmath::Quat(0.70710677f, 0, 0, 0.70710677f));
					m *= rm;
					mInstance.mTransform[0] = 0;
					mInstance.mTransform[1] = 0;
					mInstance.mTransform[2] = 0.55f;
				}

				mInstance.mTransform[3] = m.column0.x;
				mInstance.mTransform[4] = m.column0.y;
				mInstance.mTransform[5] = m.column0.z;

				mInstance.mTransform[6] = m.column1.x;
				mInstance.mTransform[7] = m.column1.y;
				mInstance.mTransform[8] = m.column1.z;

				mInstance.mTransform[9]  = m.column2.x;
				mInstance.mTransform[10] = m.column2.y;
				mInstance.mTransform[11] = m.column2.z;

				callback->setModelMatrix(mInstance.mTransform);

				if (mMesh)
				{
					mMesh->render();
				}
			}
		}

		virtual void 	release(void) override final
		{
			delete this;
		}

		virtual void	process(float dtime) override final
		{
			mHeading += (dtime*0.5f);
		}

	private:
		float							mHeading{ 0 };
		meshsystem::Mesh				*mMesh{ nullptr };
		rendersystem::Texture			*mLogoTexture{ nullptr };
		rendersystem::RenderSystem		*mRenderSystem{ nullptr };
		meshsystem::MeshSystem			*mMeshSystem{ nullptr };
		RENDER_DEBUG::RenderDebugInstance mInstance;
	};

NvLogo *NvLogo::create(rendersystem::RenderSystem *renderSystem,meshsystem::MeshSystem *meshSystem)
{
	auto ret = new NvLogoImpl(renderSystem,meshSystem);
	return static_cast<NvLogo *>(ret);
}

}

