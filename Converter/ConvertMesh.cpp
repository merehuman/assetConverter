//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------
#include "GLTF.h"
#include "GLTF_Helper.h"
#include "meshData.h"
#include "meshDataConverter.h"
#include "File.h"
#include "ConvertErrors.h"
#include "ConvertMesh.h"

using namespace tinygltf;

namespace Azul
{
	bool ConvertMesh(const char *const pFileName, const char *const pTargetName)
	{
		bool status;
		tinygltf::Model gltfModel;

		// runtime model
		meshData  runModel;

		if (!pFileName)
		{
			return ConvertFail("mesh: missing input path.");
		}

		Trace::out("%-25s", pFileName);

		unsigned int len = strlen(pFileName);
		char *pTmp = new char[len + 1]();
		memset(pTmp, 0, len);
		memcpy(pTmp, pFileName, len - strlen(".glb"));

		std::string BaseName = pTargetName;
		delete[] pTmp;

		status = GLTF::LoadBinary(gltfModel, pFileName);
		if (!status)
		{
			return ConvertFailFmt("failed to load glTF mesh file '%s'.", pFileName);
		}

		char *poBuff = nullptr;
		unsigned int BuffSize(0);

		status = GLTF::GetGLBRawBuffer(poBuff, BuffSize, pFileName);
		if (!status)
		{
			return ConvertFailFmt("failed to read GLB data for '%s'.", pFileName);
		}

		GLB_header glbHeader;
		status = GLTF::GetGLBHeader(glbHeader, poBuff, BuffSize);
		if (!status)
		{
			delete[] poBuff;
			return ConvertFailFmt("invalid GLB header in '%s'.", pFileName);
		}

		char *poJSON = nullptr;
		unsigned int JsonSize(0);
		status = GLTF::GetRawJSON(poJSON, JsonSize, poBuff, BuffSize);
		if (!status)
		{
			delete[] poBuff;
			return ConvertFailFmt("could not read JSON chunk from '%s'.", pFileName);
		}

		char *pBinaryBuff = nullptr;
		unsigned int BinaryBuffSize = 0;
		status = GLTF::GetBinaryBuffPtr(pBinaryBuff, BinaryBuffSize, poBuff, BuffSize);
		if (!status)
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFailFmt("could not read binary buffer from '%s'.", pFileName);
		}

		memcpy_s(runModel.pMeshName, meshData::FILE_NAME_SIZE, gltfModel.materials[0].name.c_str(), gltfModel.materials[0].name.length());

		GLTF::SetVBO(gltfModel, "POSITION", runModel.vbo_vert, pBinaryBuff);
		GLTF::SetVBO(gltfModel, "NORMAL", runModel.vbo_norm, pBinaryBuff);
		GLTF::SetVBO(gltfModel, "TEXCOORD_0", runModel.vbo_uv, pBinaryBuff);
		GLTF::SetVBO(gltfModel, "COLOR_0", runModel.vbo_color, pBinaryBuff);
		GLTF::SetVBO_index(gltfModel, "INDICES", runModel.vbo_index, pBinaryBuff);

		runModel.triCount = runModel.vbo_index.count / 3;
		runModel.vertCount = runModel.vbo_vert.count;

		runModel.mode = meshDataConverter::GetMode(gltfModel.meshes[0].primitives[0].mode);

		delete[] poBuff;

		meshData_proto mA_proto;
		runModel.Serialize(mA_proto);

		File::Handle fh = nullptr;
		File::Error err;

		const char *pProtoFileType = nullptr;
		status = GLTF::GetAzulProtoType(pProtoFileType, runModel);
		if (!status)
		{
			delete[] poJSON;
			return ConvertFail("could not determine protobuf type for mesh output.");
		}

		std::string OutputFileName = BaseName + pProtoFileType + ".proto.azul";
		Trace::out(" --> %+30s\n", OutputFileName.c_str());

		err = File::Open(fh, OutputFileName.c_str(), File::Mode::WRITE);
		if (!FileOk(err, "open for write", OutputFileName.c_str()))
		{
			delete[] poJSON;
			return false;
		}

		std::string strOut;
		mA_proto.SerializeToString(&strOut);

		err = File::Write(fh, strOut.data(), strOut.length());
		if (!FileOk(err, "write", OutputFileName.c_str()))
		{
			(void)File::Close(fh);
			delete[] poJSON;
			return false;
		}

		err = File::Close(fh);
		if (!FileOk(err, "close after write", OutputFileName.c_str()))
		{
			delete[] poJSON;
			return false;
		}

		unsigned char *poNewBuff = nullptr;
		unsigned int newBuffSize = 0;

		err = File::GetFileAsBuffer(OutputFileName.c_str(), poNewBuff, newBuffSize);
		if (!FileOk(err, "read output", OutputFileName.c_str()))
		{
			delete[] poJSON;
			return false;
		}

		std::string strIn((const char *)poNewBuff, newBuffSize);
		meshData_proto mB_proto;

		mB_proto.ParseFromString(strIn);

		meshData mB;
		mB.Deserialize(mB_proto);

		delete[] poJSON;

		delete[] poNewBuff;

		return true;
	}
}

// --- End of File ---
