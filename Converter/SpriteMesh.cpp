//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "SpriteMesh.h"
#include "meshData.h"
#include "GLTF.h"
#include "File.h"
#include "ConvertErrors.h"

using namespace tinygltf;

namespace Azul
{
	uint32_t g_SpriteIndices[] =
	{
		1, 0, 2,
		3, 2, 0
	};

	VertexPos g_SpriteVertices_pos[] =
	{
		Vec3f(-0.5f,  0.5f, 0.0f),
		Vec3f(0.5f,  0.5f, 0.0f),
		Vec3f(0.5f, -0.5f, 0.0f),

		Vec3f(-0.5f, -0.5f, 0.0f)
	};

	VertexTexCoord g_SpriteVertices_texCoord[] =
	{
		Vec2f(0.0f, 0.0f),
		Vec2f(1.0f, 0.0f),
		Vec2f(1.0f, 1.0f),

		Vec2f(0.0f, 1.0f)

	};

	bool CreateSpriteMesh()
	{
		meshData  runModel;

		std::string BaseName = "SpriteMesh";

		Trace::out("%-25s", BaseName.c_str());

		unsigned int numTris = (sizeof(g_SpriteIndices) / sizeof(g_SpriteIndices[0])) / 3;
		unsigned int numVerts = sizeof(g_SpriteVertices_pos) / sizeof(g_SpriteVertices_pos[0]);

		const char *pMeshName = "SpriteMesh";
		memcpy_s(runModel.pMeshName, meshData::FILE_NAME_SIZE, pMeshName, strlen(pMeshName));

		GLTF::SetCustomVBO(runModel.vbo_vert,
						   g_SpriteVertices_pos,
						   sizeof(g_SpriteVertices_pos),
						   numVerts,
						   vboData::VBO_COMPONENT::FLOAT,
						   vboData::VBO_TYPE::VEC3,
						   vboData::VBO_TARGET::ARRAY_BUFFER
		);

		GLTF::SetCustomVBO(runModel.vbo_uv,
						   g_SpriteVertices_texCoord,
						   sizeof(g_SpriteVertices_texCoord),
						   numVerts,
						   vboData::VBO_COMPONENT::FLOAT,
						   vboData::VBO_TYPE::VEC2,
						   vboData::VBO_TARGET::ARRAY_BUFFER
		);

		GLTF::SetCustomVBO_index(runModel.vbo_index,
								 g_SpriteIndices,
								 sizeof(g_SpriteIndices),
								 sizeof(g_SpriteIndices) / sizeof(g_SpriteIndices[0]),
								 vboData::VBO_COMPONENT::UNSIGNED_INT,
								 vboData::VBO_TYPE::SCALAR,
								 vboData::VBO_TARGET::ELEMENT_ARRAY_BUFFER
		);

		runModel.triCount = numTris;
		runModel.vertCount = numVerts;

		meshData_proto mA_proto;
		runModel.Serialize(mA_proto);

		File::Handle fh = nullptr;
		File::Error err;
		bool status;

		const char *pProtoFileType = nullptr;
		status = GLTF::GetAzulProtoType(pProtoFileType, runModel);
		if (!status)
		{
			return ConvertFail("sprite-mesh: could not determine protobuf output type.");
		}

		std::string OutputFileName = BaseName + pProtoFileType + ".proto.azul";
		Trace::out(" --> %+30s\n", OutputFileName.c_str());

		err = File::Open(fh, OutputFileName.c_str(), File::Mode::WRITE);
		if (!FileOk(err, "open for write", OutputFileName.c_str()))
		{
			return false;
		}

		std::string strOut;
		mA_proto.SerializeToString(&strOut);

		err = File::Write(fh, strOut.data(), strOut.length());
		if (!FileOk(err, "write", OutputFileName.c_str()))
		{
			(void)File::Close(fh);
			return false;
		}

		err = File::Close(fh);
		if (!FileOk(err, "close after write", OutputFileName.c_str()))
		{
			return false;
		}

		err = File::Open(fh, OutputFileName.c_str(), File::Mode::READ);
		if (!FileOk(err, "open for read", OutputFileName.c_str()))
		{
			return false;
		}

		err = File::Seek(fh, File::Position::END, 0);
		if (!FileOk(err, "seek end", OutputFileName.c_str()))
		{
			(void)File::Close(fh);
			return false;
		}

		DWORD FileLength = 0;
		err = File::Tell(fh, FileLength);
		if (!FileOk(err, "tell", OutputFileName.c_str()))
		{
			(void)File::Close(fh);
			return false;
		}

		char *poNewBuff = new char[FileLength]();
		if (!poNewBuff)
		{
			(void)File::Close(fh);
			return ConvertFail("sprite-mesh: out of memory reading output.");
		}

		err = File::Seek(fh, File::Position::BEGIN, 0);
		if (!FileOk(err, "seek begin", OutputFileName.c_str()))
		{
			delete[] poNewBuff;
			(void)File::Close(fh);
			return false;
		}

		err = File::Read(fh, poNewBuff, FileLength);
		if (!FileOk(err, "read", OutputFileName.c_str()))
		{
			delete[] poNewBuff;
			(void)File::Close(fh);
			return false;
		}

		err = File::Close(fh);
		if (!FileOk(err, "close after read", OutputFileName.c_str()))
		{
			delete[] poNewBuff;
			return false;
		}

		std::string strIn(poNewBuff, FileLength);
		meshData_proto mB_proto;

		mB_proto.ParseFromString(strIn);

		meshData mB;
		mB.Deserialize(mB_proto);

		delete[] poNewBuff;

		return true;
	}


}

// --- End of File ---
