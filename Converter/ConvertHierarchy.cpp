//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "GLTF.h"
#include "meshData.h"
#include "meshDataConverter.h"
#include "json.hpp"
#include "File.h"
#include "MathEngine.h"
#include "ConvertSkeleton.h"
#include "Skeleton.h"
#include "Anim.h"
#include "ConvertErrors.h"

using namespace Azul;
using namespace tinygltf;
using json = nlohmann::json;

namespace Azul
{
	bool ConvertHierarchy(const char *const pFileName, const char * const pTargetName)
	{
		if (!pFileName)
		{
			return ConvertFail("hierarchy: missing input path.");
		}
		Trace::out("%-25s", pFileName);

		bool status;
		tinygltf::Model gltfModel;

		status = GLTF::LoadBinary(gltfModel, pFileName);
		if (!status)
		{
			return ConvertFailFmt("failed to load glTF file '%s'.", pFileName);
		}

		SKEL skelData;
		return skelData.CreateHierarchy(gltfModel, pTargetName);
	}

}

// --- End of File ---
