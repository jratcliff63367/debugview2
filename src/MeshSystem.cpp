#include "MeshSystem.h"
#include "RenderSystem.h"
#include "wavefront.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <string>

#ifdef _MSC_VER
#pragma warning(disable:4100)
#endif

namespace meshsystem
{

	typedef std::vector< rendersystem::SimpleVertex > SimpleVertexVector;

	class SubMeshImpl : public SubMesh
	{
	public:
		SubMeshImpl(const char *materialName) : mMaterial(materialName)
		{

		}

		SubMeshImpl(uint32_t vertexCount, const MeshVertex *vertices,uint32_t tcount,const uint32_t *indices,rendersystem::RenderSystem *renderSystem)
		{
			mVertexCount = vertexCount;
			mBackingStore = new rendersystem::SimpleVertex[vertexCount];
			for (uint32_t i = 0; i < vertexCount; i++)
			{
				const MeshVertex &source = vertices[i];
				rendersystem::SimpleVertex &dest = mBackingStore[i];

				dest.mPosition[0] = source.mPosition[0];
				dest.mPosition[1] = source.mPosition[1];
				dest.mPosition[2] = source.mPosition[2];

				dest.mNormal[0] = source.mNormal[0];
				dest.mNormal[1] = source.mNormal[1];
				dest.mNormal[2] = source.mNormal[2];

				dest.mTexel[0] = source.mTexel[0];
				dest.mTexel[1] = source.mTexel[1];

				dest.mColor = 0xFFFFFFFF;
			}
			mVertexBuffer = renderSystem->createVertexBuffer(vertexCount, mBackingStore, false);
			if (indices)
			{
				mIndexBuffer = renderSystem->createIndexBuffer(tcount * 3, indices);
			}
		}

		virtual ~SubMeshImpl(void)
		{
			delete[]mBackingStore;
			if (mVertexBuffer)
			{
				mVertexBuffer->release();
			}
		}

		void render(void)
		{
			if (mVertexBuffer)
			{
				mVertexBuffer->render(mIndexBuffer);
			}
		}

		void initRenderSystem(rendersystem::RenderSystem *renderSystem)
		{
			if (!mVertices.empty() && renderSystem )
			{
				mVertexBuffer = renderSystem->createVertexBuffer(uint32_t(mVertices.size()), &mVertices[0],false);
				mVertices.clear();
			}
		}

		void refreshVertices(uint32_t vertexCount,
			const MeshVertex *vertices,
			const uint32_t *indices,
			rendersystem::RenderSystem *renderSystem)
		{
			if (!mIsDynamic)
			{
				// Release the old vertex buffer because it was declared as static, but now that we know
				// this mesh is using refresh vertices, we reallocate it as dynamic
				if (mVertexBuffer)
				{
					mVertexBuffer->release();
				}
				mVertexBuffer = renderSystem->createVertexBuffer(mVertexCount, mBackingStore, true);
				mIsDynamic = true;
			}
			if (mIsDynamic && mVertexBuffer)
			{
				uint32_t startVertex = 0;

				if (indices)
				{
					startVertex = 0xFFFFFFFF;
					uint32_t stopVertex = 0;

					for (uint32_t i = 0; i < vertexCount; i++)
					{
						uint32_t index = indices[i];
						if (index < startVertex)
						{
							startVertex = index;
						}
						else if (index > stopVertex)
						{
							stopVertex = index;
						}

						const MeshVertex &source = vertices[i];
						rendersystem::SimpleVertex &dest = mBackingStore[index];
						dest.mPosition[0] = source.mPosition[0];
						dest.mPosition[1] = source.mPosition[1];
						dest.mPosition[2] = source.mPosition[2];

						dest.mNormal[0] = source.mNormal[0];
						dest.mNormal[1] = source.mNormal[1];
						dest.mNormal[2] = source.mNormal[2];

						dest.mTexel[0] = source.mTexel[0];
						dest.mTexel[1] = source.mTexel[1];

						dest.mColor = 0xFFFFFFFF;
					}
					vertexCount = (stopVertex + 1) - startVertex;
				}
				else
				{
					for (uint32_t i = 0; i < vertexCount; i++)
					{
						const MeshVertex &source = vertices[i];
						rendersystem::SimpleVertex &dest = mBackingStore[i];

						dest.mPosition[0] = source.mPosition[0];
						dest.mPosition[1] = source.mPosition[1];
						dest.mPosition[2] = source.mPosition[2];

						dest.mNormal[0] = source.mNormal[0];
						dest.mNormal[1] = source.mNormal[1];
						dest.mNormal[2] = source.mNormal[2];

						dest.mTexel[0] = source.mTexel[0];
						dest.mTexel[1] = source.mTexel[1];

						dest.mColor = 0xFFFFFFFF;
					}
				}
#if 0
				if (mVertexBuffer)
				{
					mVertexBuffer->release();
				}
				mVertexBuffer = renderSystem->createVertexBuffer(mVertexCount, mBackingStore, true);
#else
				mVertexBuffer->refreshVertexBuffer(vertexCount, startVertex, &mBackingStore[startVertex]);
#endif
			}
		}


		std::string					mMaterial;
		rendersystem::VertexBuffer	*mVertexBuffer{ nullptr };
		rendersystem::IndexBuffer	*mIndexBuffer{ nullptr };
		SimpleVertexVector			mVertices;
		bool						mIsDynamic{ false };
		uint32_t					mVertexCount{ 0 };
		rendersystem::SimpleVertex *mBackingStore{ nullptr };
	};

	rendersystem::SimpleVertex getSimpleVertex(const wavefront::MeshVertex &mv,float uniformScale,uint32_t baseColor)
	{
		rendersystem::SimpleVertex ret;
		ret.mPosition[0] = mv.mPos[0]*uniformScale;
		ret.mPosition[1] = mv.mPos[1] * uniformScale;
		ret.mPosition[2] = mv.mPos[2] * uniformScale;
		ret.mNormal[0] = mv.mNormal[0];
		ret.mNormal[1] = mv.mNormal[1];
		ret.mNormal[2] = mv.mNormal[2];
		ret.mTexel[0] = mv.mTexel1[0];
		ret.mTexel[1] = mv.mTexel1[1];
		ret.mColor = baseColor;
		return ret;
	}

	typedef std::vector< SubMeshImpl * > SubMeshVector;

	class MeshImpl : public Mesh, public wavefront::MeshImportCallback
	{
	public:
		MeshImpl(const void *data, size_t dlen,rendersystem::RenderSystem *renderSystem,float uniformScale, uint32_t baseColor) : mUniformScale(uniformScale), mBaseColor(baseColor), mRenderSystem(renderSystem)
		{
			wavefront::importWavefront(data, uint32_t(dlen), this);
			initRenderSystem(renderSystem);
		}

		MeshImpl(uint32_t vertexCount,const MeshVertex *vertices,uint32_t tcount,const uint32_t *indices,rendersystem::RenderSystem *renderSystem) : mRenderSystem(renderSystem)
		{
			SubMeshImpl *sm = new SubMeshImpl(vertexCount, vertices,tcount,indices,renderSystem);
			mSubMeshes.push_back(sm);
		}

		virtual ~MeshImpl(void)
		{
			for (auto &i : mSubMeshes)
			{
				delete i;
			}
		}

		void initRenderSystem(rendersystem::RenderSystem *renderSystem)
		{
			for (auto &i : mSubMeshes)
			{
				i->initRenderSystem(renderSystem);
			}
		}

		virtual uint32_t getSubMeshCount(void) const override final
		{
			return uint32_t(mSubMeshes.size());
		}

		virtual const SubMesh *getSubMesh(uint32_t index) const override final
		{
			const SubMesh *ret = nullptr;

			if (index < mSubMeshes.size())
			{
				ret = mSubMeshes[index];
			}

			return ret;
		}

		virtual void render(void) override final
		{
			for (auto &i : mSubMeshes)
			{
				i->render();
			}
		}

		virtual void release(void) override final
		{
			delete this;
		}

		// A single triangle in the current mesh
		virtual void importTriangle(const char *materialName, const wavefront::MeshVertex &v1,
			const wavefront::MeshVertex &v2,
			const wavefront::MeshVertex &v3) override final
		{
			SubMeshImpl *sm = getSubMesh(materialName);
			if (sm)
			{
				rendersystem::SimpleVertex sv1 = getSimpleVertex(v1,mUniformScale, mBaseColor);
				rendersystem::SimpleVertex sv2 = getSimpleVertex(v2,mUniformScale, mBaseColor);
				rendersystem::SimpleVertex sv3 = getSimpleVertex(v3,mUniformScale, mBaseColor);
				sm->mVertices.push_back(sv1);
				sm->mVertices.push_back(sv2);
				sm->mVertices.push_back(sv3);
			}
		}

		SubMeshImpl *getSubMesh(const char *materialName)
		{
			SubMeshImpl *ret = nullptr;

			if (mCurrentSubMesh && strcmp(materialName, mCurrentSubMesh->mMaterial.c_str()) == 0)
			{
				ret = mCurrentSubMesh;
			}
			else
			{
				for (auto &i : mSubMeshes)
				{
					if (strcmp(materialName, i->mMaterial.c_str()) == 0)
					{
						ret = i;
						break;
					}
				}
				if (ret == nullptr)
				{
					ret = new SubMeshImpl(materialName);
					mSubMeshes.push_back(ret);
				}
				mCurrentSubMesh = ret;
			}

			return ret;
		}

		virtual void refreshVertices(uint32_t vertexCount,
			const MeshVertex *vertices,
			const uint32_t *indices) override final
		{
			if (mSubMeshes.size() == 1)
			{
				SubMeshImpl *sm = mSubMeshes[0];
				sm->refreshVertices(vertexCount, vertices, indices,mRenderSystem);
			}
		}
		float			mUniformScale{ 1 };
		uint32_t		mBaseColor{ 0xFFFFFF };
		rendersystem::RenderSystem	*mRenderSystem{ nullptr };
		SubMeshImpl		*mCurrentSubMesh{ nullptr };
		SubMeshVector	mSubMeshes;
	};

	class MeshSystemImpl : public MeshSystem
	{
	public:
		MeshSystemImpl(rendersystem::RenderSystem *renderSystem) : mRenderSystem(renderSystem)
		{

		}

		virtual ~MeshSystemImpl(void)
		{

		}

		virtual Mesh *loadMesh(const char *meshFileName,float uniformScale,uint32_t baseColor) override final
		{
			Mesh *ret = nullptr;

			FILE *fph = fopen(meshFileName, "rb");
			if (fph)
			{
				fseek(fph, 0L, SEEK_END);
				size_t flen = ftell(fph);
				fseek(fph, 0L, SEEK_SET);
				if (flen)
				{
					void *data = malloc(flen);
					if (data)
					{
						size_t r = fread(data, flen, 1, fph);
						if (r == 1)
						{
							MeshImpl *mi = new MeshImpl(data, flen,mRenderSystem, uniformScale,baseColor);
							ret = static_cast<Mesh *>(mi);
						}
						free(data);
					}
				}
				fclose(fph);
			}



			return ret;
		}

		virtual void release(void) override final
		{
			delete this;
		}

		virtual Mesh *createMesh(uint32_t vertexCount, const MeshVertex *vertices,uint32_t tcount,const uint32_t *indices) override final
		{
			auto ret = new MeshImpl(vertexCount, vertices,tcount,indices,mRenderSystem);
			return static_cast<Mesh *>(ret);
		}

		rendersystem::RenderSystem	*mRenderSystem{ nullptr };
	};


MeshSystem *MeshSystem::create(rendersystem::RenderSystem *rsystem)
{
	auto ret = new MeshSystemImpl(rsystem);
	return static_cast<MeshSystem *>(ret);
}

}
