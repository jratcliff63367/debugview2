#pragma once

#include <stdint.h>

namespace rendersystem
{

class SimpleVertex
{
public:
	float		mPosition[3];
	float		mNormal[3];
	float		mTexel[2];
	uint32_t	mColor;
};

class LineVertex
{
public:
	float		mPosition[3];
	uint32_t	mColor;
};

class IndexBuffer
{
public:
	virtual void release(void) = 0;
};

class VertexBuffer
{
public:
	virtual void render(IndexBuffer *indexBuffer) = 0;

	// Refresh the vertex buffer.  'indices' is optional.  If true, then only update the vertices based on
	// the indices provided.
	virtual void refreshVertexBuffer(uint32_t vertexCount,uint32_t startVertex,const SimpleVertex *vertices) = 0;


	virtual void release(void) = 0;
};

class Texture
{
public:
	virtual uint32_t getTextureID(void) = 0;
	virtual void release(void) = 0;
};

class RenderSystem
{
public:
	static RenderSystem *create(void);

	// draw triangles
	virtual void drawMesh(const VertexBuffer *vb,const IndexBuffer *ib) = 0;

	virtual VertexBuffer	*createVertexBuffer(uint32_t vertexCount,const SimpleVertex *vertices,bool isDynamicDraw) = 0;
	virtual VertexBuffer	*createVertexBuffer(uint32_t vertexCount, const LineVertex *vertices,bool isDynamicDraw) = 0;
	virtual IndexBuffer		*createIndexBuffer(uint32_t indexCount,const uint32_t *indices) = 0;
	virtual Texture			*createTexture(const char *fileName) = 0;

	virtual void release(void) = 0;
};

}
