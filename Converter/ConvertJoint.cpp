//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "GLTF.h"
#include "meshData.h"
#include "meshDataConverter.h"
#include "json.hpp"
#include "File.h"
#include "MathEngine.h"
#include "ConvertJoint.h"
#include "ConvertErrors.h"

#include "JointData.h"

using namespace Azul;
using namespace tinygltf;
using json = nlohmann::json;

namespace Azul
{
	bool ConvertJoint(const char *const pFileName, const char *const pTargetName)
	{
		bool status;
		tinygltf::Model gltfModel;

		meshData  runModel;

		if (!pFileName)
		{
			return ConvertFail("joint: missing input path.");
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
			return ConvertFailFmt("failed to load glTF file '%s'.", pFileName);
		}

		char *poBuff = nullptr;
		unsigned int BuffSize(0);

		status = GLTF::GetGLBRawBuffer(poBuff, BuffSize, pFileName);
		if (!status)
		{
			return ConvertFailFmt("failed to read GLB data for '%s'.", pFileName);
		}

		char *pBinaryBuff = nullptr;
		unsigned int BinaryBuffSize = 0;
		status = GLTF::GetBinaryBuffPtr(pBinaryBuff, BinaryBuffSize, poBuff, BuffSize);
		if (!status)
		{
			delete[] poBuff;
			return ConvertFailFmt("could not read binary buffer from '%s'.", pFileName);
		}

		(void)pBinaryBuff;
		(void)BinaryBuffSize;
		(void)runModel;

		auto attrIt = gltfModel.meshes[0].primitives[0].attributes.find("JOINTS_0");
		if (attrIt == gltfModel.meshes[0].primitives[0].attributes.end())
		{
			delete[] poBuff;
			return ConvertFailFmt("mesh in '%s' has no JOINTS_0 attribute.", pFileName);
		}

		if (gltfModel.skins.empty())
		{
			delete[] poBuff;
			return ConvertFailFmt("file '%s' has no skin data (joint conversion requires a skin).", pFileName);
		}

		size_t jointAccessorIndex = (size_t)attrIt->second;

		auto JointAccessor = gltfModel.accessors[jointAccessorIndex];
		if (JointAccessor.componentType != TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT ||
			JointAccessor.type != TINYGLTF_TYPE_VEC4)
		{
			delete[] poBuff;
			return ConvertFail("joint: unexpected accessor type (expected uvec4 joints).");
		}

		auto data = gltfModel.skins[0].joints;

		if (data.empty())
		{
			delete[] poBuff;
			return ConvertFailFmt("skin in '%s' has no joints.", pFileName);
		}

		JointData mA((unsigned int)data.size(),
					 (unsigned int *)&data[0]);

		JointData_proto mA_proto;
		mA.Serialize(mA_proto);

		File::Handle fh = nullptr;
		File::Error err;

		const char *pProtoFileType = ".j";

		std::string OutputFileName = BaseName + pProtoFileType + ".proto.azul";
		Trace::out(" --> %+30s\n", OutputFileName.c_str());

		err = File::Open(fh, OutputFileName.c_str(), File::Mode::WRITE);
		if (!FileOk(err, "open for write", OutputFileName.c_str()))
		{
			delete[] poBuff;
			return false;
		}

		std::string strOut;
		mA_proto.SerializeToString(&strOut);

		err = File::Write(fh, strOut.data(), strOut.length());
		if (!FileOk(err, "write", OutputFileName.c_str()))
		{
			(void)File::Close(fh);
			delete[] poBuff;
			return false;
		}

		err = File::Close(fh);
		if (!FileOk(err, "close after write", OutputFileName.c_str()))
		{
			delete[] poBuff;
			return false;
		}

		unsigned char *poNewBuff = nullptr;
		unsigned int newBuffSize = 0;

		err = File::GetFileAsBuffer(OutputFileName.c_str(), poNewBuff, newBuffSize);
		if (!FileOk(err, "read output", OutputFileName.c_str()))
		{
			delete[] poBuff;
			return false;
		}

		std::string strIn((const char *)poNewBuff, newBuffSize);
		JointData_proto mB_proto;

		mB_proto.ParseFromString(strIn);

		JointData mB;
		mB.Deserialize(mB_proto);

		delete[] poBuff;
		delete[] poNewBuff;

		return true;
	}
}

// --- End of File ---
