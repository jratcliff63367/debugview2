#pragma once
// This header file defines the public API to import Wavefront OBJ files

namespace wavefront
{
	class MeshVertex
	{
	public:
		MeshVertex(void)
		{
			mPos[0] = 0;
			mPos[1] = 0;
			mPos[2] = 0;
			mNormal[0] = 0;
			mNormal[1] = 1;
			mNormal[2] = 0;
			mTexel1[0] = 0;
			mTexel1[1] = 0;
			mTexel2[0] = 0;
			mTexel2[1] = 0;
		}
		float		mPos[3];		// Position of this vertex
		float		mNormal[3];			// Normal vector for this vertex
		float		mTexel1[2];			// Texture co-ordinates
		float		mTexel2[2];			// Texture co-ordinates
	};


	class MeshImportCallback
	{
	public:
		// A single triangle in the current mesh
		virtual void importTriangle(const char *materialName,const MeshVertex &v1,
			const MeshVertex &v2,
			const MeshVertex &v3) = 0;

	};

	void importWavefront(const void *data, uint32_t dlen, MeshImportCallback *callback);

} 