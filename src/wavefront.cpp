// This CPP implements a basic Wavefront OBJ file importer
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <vector>
#include <string>
#include <cmath>
#include "InParser.h"
#include "wavefront.h"

// compatibility stuff
#ifndef _MSC_VER
inline int _stricmp(const char *a, const char *b)
{
	return strcasecmp(a, b);
}
inline int _strnicmp(const char *a, const char *b, size_t n)
{
	return strncasecmp(a, b, n);
}
#endif

namespace wavefront
{


	class Vec3
	{
	public:
		Vec3(void)
		{
			x = y = z = 0;
		}
		Vec3(const float *f)
		{
			x = f[0];
			y = f[1];
			z = f[2];
		}
		Vec3(float _x,float _y,float _z)
		{
			x = _x;
			y = _y;
			z = _z;
		}

		float ComputeNormal(const Vec3 &A,
			const Vec3 &B,
			const Vec3 &C)
		{
			float vx,vy,vz,wx,wy,wz,vw_x,vw_y,vw_z,mag;

			vx = (B.x - C.x);
			vy = (B.y - C.y);
			vz = (B.z - C.z);

			wx = (A.x - B.x);
			wy = (A.y - B.y);
			wz = (A.z - B.z);

			vw_x = vy * wz - vz * wy;
			vw_y = vz * wx - vx * wz;
			vw_z = vx * wy - vy * wx;

			mag = sqrtf((vw_x * vw_x) + (vw_y * vw_y) + (vw_z * vw_z));

			if ( mag < 0.000001f )
			{
				mag = 0;
			}
			else
			{
				mag = 1.0f/mag;
			}

			x = vw_x * mag;
			y = vw_y * mag;
			z = vw_z * mag;

			return mag;
		}


		const float * Ptr(void) const { return &x; };

		float x;
		float y;
		float z;
	};

	class Vec2
	{
	public:
		Vec2(void)
		{
			x = y = 0;
		}
		float x;
		float y;
	};

	typedef std::vector< Vec2 > Vec2Vector;
	typedef std::vector< Vec3 > Vec3Vector;

	class ObjMaterial
	{
	public:
		ObjMaterial(const std::string &name)
		{
			mName = name;
		}


		std::string mName; //name of the material
		float Ns;
		Vec3          Ka;
		Vec3          Kd;
		Vec3          Ks;
		std::string     map_kd; // texture map to use.
	};

	typedef std::vector< ObjMaterial *> ObjMaterialVector;

	// reads file format as output from Qhull
	class MeshImportOBJ : public IN_PARSER::InPlaceParserInterface
	{
	public:
		MeshImportOBJ(void);
		virtual ~MeshImportOBJ(void);

		bool importMesh(const void *data,uint32_t len,MeshImportCallback *callback);

		int32_t ParseLine(uint32_t lineno,uint32_t argc,const char **argv);  // return TRUE to continue parsing, return FALSE to abort parsing process
		bool preParseLine(uint32_t lineno,const char * line); // optional chance to pre-parse the line as raw data.  If you return 'true' the line will be skipped assuming you snarfed it.

		void release(void);

	private:

		void sendTri(const MeshVertex &v1,const MeshVertex &v2,const MeshVertex &v3);
		void GetVertex(MeshVertex &v,const char *face,bool minusIndexing=true) const;

		Vec3Vector  mVerts;
		Vec2Vector  mTexels;
		Vec3Vector  mNormals;
		float       mPlane[4];

		std::string            mCurrentMat;
		MeshImportCallback		*mCallback{ nullptr };
		bool                 mProcessMaterials; // flag to indicate I am processing material data.
		ObjMaterial         *mCurrentMaterial;
		ObjMaterialVector    mMaterials;
	};


	static char * nextDir(char *start)
	{

		while ( *start )
		{
			if ( *start == '\\' ) return start;
			if ( *start == '/' ) return start;
			start++;
		}
		return 0;
	}

#ifdef _MSC_VER
#pragma warning(disable:4127)
#endif
	char * skipDir(char *start)
	{
		char *slash = start;
		while ( 1 )
		{
			slash = nextDir(slash);
			if ( slash )
			{
				start = slash+1;
				slash = start;
			}
			else
				break;
		}
		return start;
	}

#ifdef _MSC_VER
#pragma warning(disable:4100)
#endif
	bool MeshImportOBJ::importMesh(const void *_data,uint32_t len,MeshImportCallback *callback)
	{
		bool ret = true;

		release();

		mCallback = callback;

		char *data = (char *)malloc(len+1);
		memcpy(data,_data,len);
		data[len] = 0;
		mProcessMaterials = false;
		IN_PARSER::InPlaceParser ipp(data,len);

//        mCallback->importAssetName(fname,0);

		{
			ObjMaterialVector::iterator i;
			for (i=mMaterials.begin(); i!=mMaterials.end(); ++i)
			{
				ObjMaterial *o = (*i);
				(void)(o);
#if 0 // TODO
				char scratch[2048];
				MESH_IMPORT_STRING::sprintf_s(scratch,2048,"diffuse=\"%s\",Ns=%s,Ka=(%s,%s,%s),Kd=(%s,%s,%s),Ks=(%s,%s,%s)",
					o->map_kd.Get(),
					FloatString(o->Ns),
					FloatString(o->Ka.x),
					FloatString(o->Ka.y),
					FloatString(o->Ka.z),
					FloatString(o->Kd.x),
					FloatString(o->Kd.y),
					FloatString(o->Kd.z),
					FloatString(o->Ks.x),
					FloatString(o->Ks.y),
					FloatString(o->Ks.z) );

				mCallback->importMaterial( o->mName.Get(), scratch );
#endif
			}
		}

		ipp.Parse(this);

		free(data);

		return ret;
	}

	const char * GetArg(const char **argv,int32_t i,int32_t argc)
	{
		const char * ret = 0;
		if ( i < argc ) ret = argv[i];
		return ret;
	}

	void MeshImportOBJ::GetVertex(MeshVertex &v,const char *face,bool minusIndexing) const
	{
		v.mPos[0] = 0;
		v.mPos[1] = 0;
		v.mPos[2] = 0;

		v.mTexel1[0] = 0;
		v.mTexel1[1] = 0;

		v.mTexel2[0] = 0;
		v.mTexel2[1] = 0;

		v.mNormal[0] = 0;
		v.mNormal[1] = 1;
		v.mNormal[2] = 0;

		int32_t index = atoi( face );
		if ( minusIndexing )
			index--;

		if ( index < 0 )
			index = (int32_t)mVerts.size()+index+1;

		if ( index >= 0 && index < (int32_t)mVerts.size() )
		{

			const Vec3 &p = mVerts[index];

			v.mPos[0] = p.x;
			v.mPos[1] = p.y;
			v.mPos[2] = p.z;
		}


		const char *texel = strstr(face,"/");

		if ( texel )
		{
			int32_t tindex = atoi( texel+1) - 1;

			if ( tindex < 0 )
				tindex = (int32_t)mTexels.size()+tindex+1;

			if ( tindex >=0 && tindex < (int32_t)mTexels.size() )
			{
				v.mTexel1[0] = mTexels[tindex].x;
				v.mTexel1[1] = mTexels[tindex].y;

				v.mTexel2[0] = v.mTexel1[0];
				v.mTexel2[1] = v.mTexel1[1];

			}

			const char *normal = strstr(texel+1,"/");
			if ( normal )
			{
				int32_t nindex = atoi( normal+1 ) - 1;
				if ( nindex < 0 )
					nindex = (int32_t)mNormals.size()+nindex+1;

				if (nindex >= 0 && nindex < (int32_t)mNormals.size() )
				{
					v.mNormal[0] = mNormals[nindex].x;
					v.mNormal[1] = mNormals[nindex].y;
					v.mNormal[2] = mNormals[nindex].z;
				}
			}
		}

	}

	int32_t MeshImportOBJ::ParseLine(uint32_t lineno,uint32_t argc,const char **argv)  // return TRUE to continue parsing, return FALSE to abort parsing process
	{
		int32_t ret = 0;

		if ( argc >= 1 )
		{
			const char *foo = argv[0];
			if ( *foo != '#' )
			{

				if ( mProcessMaterials )
				{
					if ( _stricmp(foo,"newmtl") == 0 )
					{
						std::string matname;
						if ( argc >=2 ) matname = std::string(argv[1]);
						mCurrentMaterial = new ObjMaterial(matname);
						mMaterials.push_back(mCurrentMaterial);
					}
					else if ( mCurrentMaterial && _stricmp(foo,"Ns") == 0 && argc >= 2 )
					{
						mCurrentMaterial->Ns = (float)atof(argv[1]);
					}
					else if ( mCurrentMaterial && _stricmp(foo,"Ka") == 0 && argc >= 4 )
					{
						mCurrentMaterial->Ka.x = (float)atof(argv[1]);
						mCurrentMaterial->Ka.y = (float)atof(argv[2]);
						mCurrentMaterial->Ka.z = (float)atof(argv[3]);
					}
					else if ( mCurrentMaterial && _stricmp(foo,"Kd") == 0 && argc >= 4 )
					{
						mCurrentMaterial->Kd.x = (float)atof(argv[1]);
						mCurrentMaterial->Kd.y = (float)atof(argv[2]);
						mCurrentMaterial->Kd.z = (float)atof(argv[3]);
					}
					else if ( mCurrentMaterial && _stricmp(foo,"Ks") == 0 && argc >= 4 )
					{
						mCurrentMaterial->Ks.x = (float)atof(argv[1]);
						mCurrentMaterial->Ks.y = (float)atof(argv[2]);
						mCurrentMaterial->Ks.z = (float)atof(argv[3]);
					}
					else if ( mCurrentMaterial && _stricmp(foo,"map_kd") == 0 && argc >= 2 )
					{
						mCurrentMaterial->map_kd = std::string( argv[1] );
					}
				}
				else
				{
					if ( strcmp(argv[0],"mtllib") == 0 && argc >= 2 )
					{
						// ok, load this material library...
						const char *fname = argv[1];
						mProcessMaterials = true;
						IN_PARSER::InPlaceParser ipp(fname);
						ipp.Parse(this);
						mProcessMaterials = false;
					}
					else if ( strcmp(argv[0],"usemtl") == 0 && argc>= 2 )
					{
						for (size_t i=0; i<mMaterials.size(); i++)
						{
							ObjMaterial *mat = mMaterials[i];
							if ( strcmp(argv[1],mat->mName.c_str()) == 0 )
							{
								mCurrentMat = mat->mName;
								break;
							}
						}
					}
					else if ( _stricmp(argv[0],"v") == 0 && argc == 4 )
					{
						Vec3 v;
						v.x = (float) atof( argv[1] );
						v.y = (float) atof( argv[2] );
						v.z = (float) atof( argv[3] );

						mVerts.push_back(v);
					}
					else if ( _stricmp(argv[0],"p") == 0 && argc == 5 )
					{
						mPlane[0] = (float) atof( argv[1] );
						mPlane[1] = (float) atof( argv[2] );
						mPlane[2] = (float) atof( argv[3] );
						mPlane[3] = (float) atof( argv[4] );
//TODO                        mCallback->importPlane(mPlane);
					}

					else if ( _stricmp(argv[0],"vt") == 0 && argc >= 3 )
					{
						Vec2 t;
						t.x = (float)atof( argv[1] );
						t.y = (float)atof( argv[2] );
						t.x = t.x;
						t.y = t.y;
						mTexels.push_back(t);
					}
					else if ( _stricmp(argv[0],"vn") == 0 && argc == 4 )
					{
						Vec3 normal;
						normal.x = (float) atof(argv[1]);
						normal.y = (float) atof(argv[2]);
						normal.z = (float) atof(argv[3]);
						mNormals.push_back(normal);
					}
					else if ( _stricmp(argv[0],"t") == 0 && argc == 5 )
					{
						MeshVertex v[4];

						GetVertex(v[0],argv[1],false );
						GetVertex(v[1],argv[2],false );
						GetVertex(v[2],argv[3],false );
						GetVertex(v[3],argv[4],false );
						sendTri(v[2],v[1],v[0]);
						sendTri(v[0],v[1],v[3]);
						sendTri(v[1],v[2],v[3]);
						sendTri(v[2],v[0],v[3]);
					}
					else if ( _stricmp(argv[0],"f") == 0 && argc >= 4 )
					{
						MeshVertex v[32];

						int32_t vcount = argc-1;

						for (uint32_t i=1; i<argc; i++)
						{
							GetVertex(v[i-1],argv[i] );
						}

						// need to generate a normal!
						if ( mNormals.empty() )
						{
							Vec3 p1( v[0].mPos );
							Vec3 p2( v[1].mPos );
							Vec3 p3( v[2].mPos );

							Vec3 n;
							n.ComputeNormal(p3,p2,p1);

							for (int32_t i=0; i<vcount; i++)
							{
								v[i].mNormal[0] = n.x;
								v[i].mNormal[1] = n.y;
								v[i].mNormal[2] = n.z;
							}

						}

						sendTri(v[0],v[1],v[2]);

						if ( vcount >=3 ) // do the fan
						{
							for (int32_t i=2; i<(vcount-1); i++)
							{
								sendTri(v[0],v[i],v[i+1]);
							}
						}

					}
				}
			}
		}

		return ret;
	}

	bool MeshImportOBJ::preParseLine(uint32_t lineno,const char * line) // optional chance to pre-parse the line as raw data.  If you return 'true' the line will be skipped assuming you snarfed it.
	{
		bool ret = false;

		if( line != NULL )
		{
			while( *line > '\0' && *line <= ' ' ) ++line;	// eat spaces
			if( *line != '#' )
			{
				if( mProcessMaterials )
				{
					if ( mCurrentMaterial && _strnicmp(line,"map_kd ",7) == 0 )
					{
						line += 7;
						mCurrentMaterial->map_kd = std::string( line );
						ret = true;	// snarfed!?
					}
				}
			}
		}

		return ret;
	}

	MeshImportOBJ::MeshImportOBJ(void)
	{
		mCurrentMaterial = 0;
	}

	MeshImportOBJ::~MeshImportOBJ(void)
	{
		release();
	}

	void MeshImportOBJ::release(void)
	{
		mCurrentMaterial = 0;
		for (size_t i=0; i<mMaterials.size(); i++)
		{
			ObjMaterial *om = mMaterials[i];
			delete om;
		}
		mMaterials.clear();
		mVerts.clear();
		mTexels.clear();
		mNormals.clear();
	}


	static void set(float *d,const Vec3 &t)
	{
		d[0] = t.x;
		d[1] = t.y;
		d[2] = t.z;
	}

	void MeshImportOBJ::sendTri(const MeshVertex &tv1,const MeshVertex &tv2,const MeshVertex &tv3)
	{

		MeshVertex v1 = tv1;
		MeshVertex v2 = tv2;
		MeshVertex v3 = tv3;

		Vec3 p1( v1.mPos );
		Vec3 p2( v2.mPos );
		Vec3 p3( v3.mPos );

		if ( mNormals.empty() )
		{
			Vec3 n;
			n.ComputeNormal(p3,p2,p1);

			set(v1.mNormal,n);
			set(v2.mNormal,n);
			set(v3.mNormal,n);
		}

		if ( mTexels.empty() ) // if we don't have any texture co-ordinates then synthesize something
		{
#define TSCALE1 (1.0f/4.0f)

			const float *tp1 = p1.Ptr();
			const float *tp2 = p2.Ptr();
			const float *tp3 = p3.Ptr();

			int32_t i1 = 0;
			int32_t i2 = 0;

			float nx = fabsf(v1.mNormal[0]);
			float ny = fabsf(v1.mNormal[1]);
			float nz = fabsf(v1.mNormal[2]);

			if ( nx <= ny && nx <= nz )
				i1 = 0;
			if ( ny <= nx && ny <= nz )
				i1 = 1;
			if ( nz <= nx && nz <= ny )
				i1 = 2;

			switch ( i1 )
			{
			case 0:
				if ( ny < nz )
					i2 = 1;
				else
					i2 = 2;
				break;
			case 1:
				if ( nx < nz )
					i2 = 0;
				else
					i2 = 2;
				break;
			case 2:
				if ( nx < ny )
					i2 = 0;
				else
					i2 = 1;
				break;
			}

			v1.mTexel1[0] = tp1[i1]*TSCALE1;
			v1.mTexel1[1] = tp1[i2]*TSCALE1;

			v2.mTexel1[0] = tp2[i1]*TSCALE1;
			v2.mTexel1[1] = tp2[i2]*TSCALE1;

			v3.mTexel1[0] = tp3[i1]*TSCALE1;
			v3.mTexel1[1] = tp3[i2]*TSCALE1;

		}
		if (mCallback)
		{
			mCallback->importTriangle(mCurrentMat.c_str(),v1, v2, v3);
		}
	}

	void importWavefront(const void *data, uint32_t dlen, MeshImportCallback *callback)
	{
		MeshImportOBJ mio;
		mio.importMesh(data, dlen, callback);
	}


} // end of namespace

