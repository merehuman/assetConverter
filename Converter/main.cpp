//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "Cli.h"

#include <google/protobuf/stubs/common.h>

#include <cstdlib>
#include <string>

#if defined(_WIN32)

// Remove staged source assets from the solution Data folder (same intent as the old
// main: system("del *.png") etc.), using the compile-time solution path.
static void CleanupDataFolder()
{
#if defined(SOLUTION_DIR)
	const std::string base = std::string(SOLUTION_DIR) + "Data\\";
#else
	const std::string base = std::string("Data\\");
#endif
	const char* const patterns[] = { "*.png", "*.tga", "*.glb", "*.xml" };
	for (const char* const pat : patterns)
	{
		const std::string cmd = std::string("cmd /C del /Q \"") + base + pat + "\" >nul 2>&1";
		std::system(cmd.c_str());
	}
}

#endif

int main(int argc, char** argv)
{
	// Verify that the version of the library that we linked against is
	// compatible with the version of the headers we compiled against.
	GOOGLE_PROTOBUF_VERIFY_VERSION;

	const int exitCode = RunCli(argc, argv);

#if defined(_WIN32)
	CleanupDataFolder();
#endif

	google::protobuf::ShutdownProtobufLibrary();

	return exitCode;
}

// ---  End of File ---
