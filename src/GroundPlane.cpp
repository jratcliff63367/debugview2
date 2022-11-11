#include "GroundPlane.h"
#include "RenderSystem.h"
#include "DebugView.h"
#include "NvRenderDebug.h"

#ifdef _MSC_VER
#pragma warning(disable:4100)
#endif

namespace groundplane
{

	const uint32_t baseColor = 0xFFFFFF;

	rendersystem::SimpleVertex gPlaneYUP[6] =
	{
		{ 25.0f, 0,  25.0f,  0.0f, 1.0f, 0.0f,  25.0f,  0.0f, baseColor },
		{-25.0f, 0,  25.0f,  0.0f, 1.0f, 0.0f,   0.0f,  0.0f, baseColor },
		{-25.0f, 0, -25.0f,  0.0f, 1.0f, 0.0f,   0.0f, 25.0f, baseColor },

		{ 25.0f, 0, 25.0f, 0.0f, 1.0f, 0.0f, 25.0f, 0.0f, baseColor },
		{ -25.0f, 0, -25.0f,  0.0f, 1.0f, 0.0f,   0.0f, 25.0f, baseColor },
		{ 25.0f, 0, -25.0f,  0.0f, 1.0f, 0.0f,  25.0f, 25.0f, baseColor }
	};

	rendersystem::SimpleVertex gPlaneZUP[6] =
	{
		{ 25.0f,  25.0f,  0, 0.0f, 0.0f, 1.0f,  25.0f,  0.0f, baseColor },
		{ -25.0f, 25.0f,  0, 0.0f, 0.0f, 1.0f,   0.0f,  0.0f, baseColor },
		{ -25.0f, -25.0f, 0, 0.0f, 0.0f, 1.0f,   0.0f, 25.0f, baseColor },

		{ 25.0f,  25.0f,  0,  0.0f, 0.0f, 1.0f, 25.0f, 0.0f, baseColor },
		{ -25.0f,  -25.0f,0,  0.0f, 0.0f, 1.0f,   0.0f, 25.0f, baseColor },
		{ 25.0f,  -25.0f, 0,  0.0f, 0.0f, 1.0f,  25.0f, 25.0f, baseColor }
	};

	class GroundPlaneImpl : public GroundPlane
	{
	public:
		GroundPlaneImpl(rendersystem::RenderSystem *renderSystem) : mRenderSystem(renderSystem)
		{
			if (mRenderSystem)
			{
				mGroundTexture = mRenderSystem->createTexture("media/textures/ground.dds");
				mVertexBufferY = mRenderSystem->createVertexBuffer(6, gPlaneYUP,false);
				mVertexBufferZ = mRenderSystem->createVertexBuffer(6, gPlaneZUP,false);
			}
		}

		virtual ~GroundPlaneImpl(void)
		{
			if (mGroundTexture)
			{
				mGroundTexture->release();
			}
		}

		virtual void	render(debugview::SetShaderProperties *callback,bool isZup) override final
		{
			if (mVertexBufferY && mVertexBufferZ && mGroundTexture)
			{
				if (isZup)
				{
					callback->setCullMode(debugview::SetShaderProperties::FRONT);
				}
				else
				{
					callback->setCullMode(debugview::SetShaderProperties::BACK);
				}
				callback->setTexture(mGroundTexture->getTextureID());
				RENDER_DEBUG::RenderDebugInstance instance;
				callback->setModelMatrix(instance.mTransform);
				if (isZup)
				{
					mVertexBufferZ->render(nullptr);
				}
				else
				{
					mVertexBufferY->render(nullptr);
				}
			}
		}

		virtual void 	release(void) override final
		{
			delete this;
		}

	private:
		rendersystem::Texture		*mGroundTexture{ nullptr };
		rendersystem::RenderSystem	*mRenderSystem{ nullptr };
		rendersystem::VertexBuffer	*mVertexBufferY{ nullptr };
		rendersystem::VertexBuffer	*mVertexBufferZ{ nullptr };
	};

GroundPlane *GroundPlane::create(rendersystem::RenderSystem *renderSystem)
{
	auto ret = new GroundPlaneImpl(renderSystem);
	return static_cast<GroundPlane *>(ret);
}

}

