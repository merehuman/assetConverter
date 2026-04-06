//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "GLTF.h"
#include "MathEngine.h"
#include "ConvertAnim.h"
#include "Anim.h"
#include "ConvertErrors.h"

using namespace Azul;
using namespace tinygltf;

namespace Azul
{
	bool ConvertAnim(const char *const pFileName, const char *const pTargetName)
	{
		if (!pFileName)
		{
			return ConvertFail("anim: missing input path.");
		}

		Trace::out("%-25s", pFileName);

		bool status;
		tinygltf::Model gltfModel;

		status = GLTF::LoadBinary(gltfModel, pFileName);
		if (!status)
		{
			return ConvertFailFmt("failed to load glTF file '%s'.", pFileName);
		}

		ANIM animData;
		return animData.CreateAnim(gltfModel, pTargetName);
	}
}

// --- End of File ---
