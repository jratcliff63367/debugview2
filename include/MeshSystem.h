#pragma once

#include <stdint.h>

namespace rendersystem
{
	class RenderSystem;
	class SimpleVertex;
}

namespace meshsystem
{


class MeshVertex
{
public:
	float	mPosition[3];
	float	mNormal[3];
	float	mTexel[2];
};

class SubMesh
{
public:
};

class Mesh
{
public:
	virtual uint32_t getSubMeshCount(void) const = 0;
	virtual const SubMesh *getSubMesh(uint32_t index) const = 0;

	virtual void refreshVertices(uint32_t vertexCount,
		const MeshVertex *vertices,
		const uint32_t *indices) = 0;

	virtual void render(void) = 0;

	virtual void release(void) = 0;

};


class MeshSystem
{
public:
	static MeshSystem *create(rendersystem::RenderSystem *rsystem);

	virtual Mesh *loadMesh(const char *meshFileName,float uniformScale, uint32_t baseColor) = 0;

	virtual Mesh *createMesh(uint32_t vertexCount,
		const MeshVertex *vertices,
		uint32_t tcount, // number of triangles if indices provides
		const uint32_t *indices) = 0;

	virtual void release(void) = 0;
};

}
