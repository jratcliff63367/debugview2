#include "RenderSystem.h"

#define USE_OPENGL 1
#define USE_CARBONITE 0

#if USE_OPENGL
#include <glad/glad.h>
#include <GLFW/glfw3.h>

static bool s_supportsConversion = false;

#endif

#ifdef _MSC_VER
#pragma warning(disable:4100)
#endif

#include "NvImage.h"
#include <assert.h>

namespace rendersystem
{

	class IndexBufferImpl : public IndexBuffer
	{
	public:
		IndexBufferImpl(uint32_t indexCount, const uint32_t *indices)
		{
#if USE_OPENGL
			mIndexCount = indexCount;
			glGenBuffers(1, &mElementBuffer);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mElementBuffer);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint32_t)*indexCount, indices, GL_STATIC_DRAW);
#endif
		}
		virtual ~IndexBufferImpl(void)
		{
#if USE_OPENGL
			glDeleteBuffers(1, &mElementBuffer);
#endif
		}

		virtual void release(void) override final
		{
			delete this;
		}
#if USE_OPENGL
		uint32_t	mIndexCount{ 0 };
		uint32_t	mElementBuffer{ 0 };
#endif
	};



	class VertexBufferImpl : public VertexBuffer
	{
	public:
		VertexBufferImpl(uint32_t vertexCount, const SimpleVertex *vertices,bool isDynamicData)
		{
			mVertexCount = vertexCount;
			mIsDynamic = isDynamicData;
#if USE_OPENGL
			glGenVertexArrays(1, &mVAO);			// Generate the vertex array object
			glGenBuffers(1, &mVBO);					// Generate the vertex buffer object
			glBindVertexArray(mVAO);				// Bind the vertex array object
			glBindBuffer(GL_ARRAY_BUFFER, mVBO);	// Bind the vertex buffer object

			// Assign the vertex buffer data
			glBufferData(GL_ARRAY_BUFFER, sizeof(SimpleVertex)*vertexCount, vertices, isDynamicData ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);

			// Set up attributes for positions
			glEnableVertexAttribArray(0);
			glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), (void *)0);

			// Set up attributes for the normals
			glEnableVertexAttribArray(1);
			glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), (void *)(3 * sizeof(float)));

			// Set up the attributes for the texels
			glEnableVertexAttribArray(2);
			glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(SimpleVertex), (void *)(6 * sizeof(float)));

			// Set up the attributes for the uint32_t color
			glEnableVertexAttribArray(3);
			glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(SimpleVertex), (void *)(8 * sizeof(float)));


			glBindVertexArray(0); // back to default
#endif
		}

		VertexBufferImpl(uint32_t vertexCount, const LineVertex *vertices,bool isDynamic)
		{
			mVertexCount = vertexCount;
			mIsDynamic = isDynamic;
			mIsLines = true;
#if USE_OPENGL
			glGenVertexArrays(1, &mVAO);			// Generate the vertex array object
			glGenBuffers(1, &mVBO);					// Generate the vertex buffer object
			glBindVertexArray(mVAO);				// Bind the vertex array object
			glBindBuffer(GL_ARRAY_BUFFER, mVBO);	// Bind the vertex buffer object

													// Assign the vertex buffer data
			glBufferData(GL_ARRAY_BUFFER, sizeof(LineVertex)*vertexCount, vertices, isDynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);

			// Set up attributes for positions
			glEnableVertexAttribArray(0);
			glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex), (void *)0);
			// Set up the attributes for the uint32_t color
			glEnableVertexAttribArray(1);
			glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(LineVertex), (void *)(3 * sizeof(float)));


			glBindVertexArray(0); // back to default
#endif
		}


		virtual ~VertexBufferImpl(void)
		{
#if USE_OPENGL
			glDeleteVertexArrays(1, &mVAO);
			glDeleteBuffers(1, &mVBO);
#endif
		}

		// Refresh the vertex buffer.  'indices' is optional.  If true, then only update the vertices based on
		// the indices provided.
		virtual void refreshVertexBuffer(uint32_t vertexCount,uint32_t startVertex,const SimpleVertex *vertices) override final
		{
#if USE_OPENGL
			if (mVBO && !mIsLines )
			{
				glBindBuffer(GL_ARRAY_BUFFER, mVBO);
				glBufferSubData(GL_ARRAY_BUFFER, startVertex * sizeof(SimpleVertex), vertexCount * sizeof(SimpleVertex), vertices);
			}
#endif
		}

		virtual void render(IndexBuffer *indexBuffer) override final
		{
#if USE_OPENGL
			if (mVAO)
			{
				glBindVertexArray(mVAO);
				if (mIsLines)
				{
					glDrawArrays(GL_LINES, 0, mVertexCount);
				}
				else
				{
					if (indexBuffer)
					{
						IndexBufferImpl *ib = static_cast<IndexBufferImpl *>(indexBuffer);
						glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib->mElementBuffer);
						glDrawElements(GL_TRIANGLES, ib->mIndexCount, GL_UNSIGNED_INT, (void *)0);
					}
					else
					{
						glDrawArrays(GL_TRIANGLES, 0, mVertexCount);
					}
				}
			}
#endif
		}

		virtual void release(void) override final
		{
			delete this;
		}

		bool		mIsDynamic{ false };	// True if the buffer was created as a dynamic
		uint32_t	mVertexCount{ 0 };
		bool		mIsLines{ false };
#if USE_OPENGL
		uint32_t	mVAO{ 0 };		// Vertex array object
		uint32_t	mVBO{ 0 };		// Vertex buffer object
#endif
	};

	class TextureImpl : public Texture
	{
	public:
		TextureImpl(const char *fileName)
		{
			NvImage *image = NvImage::CreateFromDDSFile(fileName);
			if (image)
			{
#if USE_OPENGL
				mTextureID = uploadTexture(image);
				assert(mTextureID);
#endif
				delete image;
			}
			else
			{
				assert(0);
			}
		}

		virtual ~TextureImpl(void)
		{

		}

		bool isValid(void) const
		{
			return mTextureID ? true : false;
		}

		virtual uint32_t getTextureID(void) override final
		{
			return mTextureID;
		}

		virtual void release(void) override final
		{
			delete this;
		}

#if USE_OPENGL
		uint32_t uploadTexture(NvImage* image) 
		{
			GLuint texID = 0;

			if (!image)
				return 0;

			glGenTextures(1, &texID);

			uint32_t internalFormat = (s_supportsConversion) ? image->getInternalFormat() : image->getFormat();

			if (image->isCubeMap()) 
			{
				int32_t error = glGetError();
				(void)error;
				glBindTexture(GL_TEXTURE_CUBE_MAP, texID);
				error = glGetError();
				for (int32_t f = GL_TEXTURE_CUBE_MAP_POSITIVE_X; f <= GL_TEXTURE_CUBE_MAP_NEGATIVE_Z; f++) 
				{
					int32_t w = image->getWidth();
					int32_t h = image->getHeight();
					for (int32_t l = 0; l < image->getMipLevels(); l++) 
					{
						if (image->isCompressed()) 
						{
							glCompressedTexImage2D(f, l, internalFormat, w, h,0, image->getImageSize(l), image->getLevel(l, f));
						}
						else 
						{
							glTexImage2D(f, l, internalFormat, w, h, 0,image->getFormat(), image->getType(), image->getLevel(l, f));
						}
						error = glGetError();
						w >>= 1;
						h >>= 1;
						w = w ? w : 1;
						h = h ? h : 1;
					}
				}
			}
			else 
			{
				glBindTexture(GL_TEXTURE_2D, texID);

				int32_t w = image->getWidth();
				int32_t h = image->getHeight();
				for (int32_t l = 0; l < image->getMipLevels(); l++) 
				{
					if (image->isCompressed()) 
					{
						glCompressedTexImage2D(GL_TEXTURE_2D, l, internalFormat, w, h,0, image->getImageSize(l), image->getLevel(l));
					}
					else 
					{
						glTexImage2D(GL_TEXTURE_2D, l, internalFormat, w, h, 0,image->getFormat(), image->getType(), image->getLevel(l));
					}
					w >>= 1;
					h >>= 1;
					w = w ? w : 1;
					h = h ? h : 1;
				}
			}

			return texID;
		}
#endif

		uint32_t	mTextureID{ 0 };
	};

	class RenderSystemImpl : public RenderSystem
	{
	public:
		RenderSystemImpl(void)
		{

		}
		virtual ~RenderSystemImpl(void)
		{

		}

		// draw triangles
		virtual void drawMesh(const VertexBuffer *vb, const IndexBuffer *ib) override final
		{

		}

		virtual VertexBuffer *createVertexBuffer(uint32_t vertexCount, const SimpleVertex *vertices,bool isDynamic) override final
		{
			auto vb = new VertexBufferImpl(vertexCount, vertices,isDynamic);
			return static_cast<VertexBuffer *>(vb);
		}

		virtual VertexBuffer *createVertexBuffer(uint32_t vertexCount, const LineVertex *vertices,bool isDynamic) override final
		{
			auto vb = new VertexBufferImpl(vertexCount, vertices,isDynamic);
			return static_cast<VertexBuffer *>(vb);
		}


		virtual IndexBuffer *createIndexBuffer(uint32_t indexCount, const uint32_t *indices) override final
		{
			auto ib = new IndexBufferImpl(indexCount, indices);
			return static_cast<IndexBuffer *>(ib);
		}

		virtual Texture			*createTexture(const char *fileName) override final
		{
			auto t = new TextureImpl(fileName);
			if (!t->isValid())
			{
				t->release();
				t = nullptr;
			}
			return static_cast<Texture *>(t);
		}

		virtual void release(void) override final
		{
			delete this;
		}
	};

RenderSystem *RenderSystem::create(void)
{
	auto ret = new RenderSystemImpl;
	return static_cast<RenderSystem *>(ret);
}

}
