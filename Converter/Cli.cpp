//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "Cli.h"

#include "ConvertAnim.h"
#include "ConvertHierarchy.h"
#include "ConvertJoint.h"
#include "ConvertMesh.h"
#include "ConvertSkeleton.h"
#include "ConvertSkin.h"
#include "ConvertXML.h"
#include "CreateTexture.h"
#include "GLTF.h"
#include "SpriteMesh.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#if defined(_WIN32) && defined(SOLUTION_DIR)
#include <io.h>
#endif

using namespace Azul;

namespace
{
	const char kVersion[] = "0.1.0";

	bool StrEq(const char* a, const char* b)
	{
		return std::strcmp(a, b) == 0;
	}

	// Relative paths resolve against <solution>/Data then <solution>/OriginalData (if present).
	std::string ResolveAssetInputPath(const char* input)
	{
		if (!input || !*input)
		{
			return std::string();
		}
#if defined(_WIN32) && defined(SOLUTION_DIR)
		if ((input[0] != '\0' && input[1] == ':') || (input[0] == '\\' && input[1] == '\\'))
		{
			return std::string(input);
		}
		const std::string rel(input);
		const std::string base = std::string(SOLUTION_DIR);
		const std::string inData = base + "Data\\" + rel;
		if (_access(inData.c_str(), 0) == 0)
		{
			return inData;
		}
		const std::string inOrig = base + "OriginalData\\" + rel;
		if (_access(inOrig.c_str(), 0) == 0)
		{
			return inOrig;
		}
#endif
		return std::string(input);
	}

	std::vector<std::string> SplitWhitespace(const char* line)
	{
		std::vector<std::string> tokens;
		if (!line)
		{
			return tokens;
		}
		const char* p = line;
		while (*p != '\0')
		{
			while (*p != '\0' && std::isspace(static_cast<unsigned char>(*p)))
			{
				++p;
			}
			if (*p == '\0')
			{
				break;
			}
			const char* start = p;
			while (*p != '\0' && !std::isspace(static_cast<unsigned char>(*p)))
			{
				++p;
			}
			tokens.emplace_back(start, p);
		}
		return tokens;
	}

	void PrintHelp()
	{
		std::printf(
			"Welcome to the assetconverter!\n"
			"Convert graphics assets to serialized protobuf.\n"
			"------------------------------------------------------------------------\n"
			"At the '>' prompt, type the below commands.\n"
			"Type 'quit' or 'exit' to leave (or close stdin with Ctrl+Z then Enter on Windows).\n"
			"\n"
			"Input files: use a path relative to the current directory, or a full path.\n"
			"If a relative path is not found, the tool also tries <solution>/Data/ and\n"
			"<solution>/OriginalData/ (when built with SOLUTION_DIR).\n"
			"\n"
			"Options (when used as the initial command):\n"
			"  -h, --help       Show this help\n"
			"  -v, --version    Print version\n"
			"\n"
			"Commands:\n"
			"  texture <png|tga|glb> <input-file> <output-basename>\n"
			"  xml <input-file> <output-basename>\n"
			"  mesh <glb-file> <output-basename>\n"
			"  joint <glb-file> <output-basename>\n"
			"  skin <glb-file> <output-basename>\n"
			"  skeleton <glb-file> <output-basename>\n"
			"  hierarchy <glb-file> <output-basename>\n"
			"  anim <glb-file> <output-basename>\n"
			"  sprite-mesh\n"
			"  export-json <glb-file> <output-json>\n"
			"  batch <batch-file>\n"
			"  help [command]\n"
			"\n"
			"Batch file: one command per line (same as interactive). Empty lines and lines\n"
			"starting with # are ignored. Run: assetconverter batch <file> to run and exit.\n"
			"\n"
			"See: assetconverter help <command>\n"
			"\n"
			"Exit codes:\n"
			"  0   Success\n"
			"  1   Invalid usage or conversion failure\n"
		);
	}

	void PrintVersion()
	{
		std::printf("assetconverter %s\n", kVersion);
	}

	void PrintHelpTexture()
	{
		std::printf(
			"texture - build texture protobuf from an image\n"
			"\n"
			"Usage:\n"
			"  assetconverter texture <png|tga|glb> <input-file> <output-basename>\n"
			"\n"
			"Examples:\n"
			"  assetconverter texture png FontArial36.png FontArial36\n"
			"  assetconverter texture tga diffuse.tga MyTexture\n"
		);
	}

	void PrintHelpXml()
	{
		std::printf(
			"xml - convert font metrics XML to protobuf\n"
			"\n"
			"Usage:\n"
			"  assetconverter xml <input-file> <output-basename>\n"
			"\n"
			"Example:\n"
			"  assetconverter xml MetricsArial36.xml MetricsArial36\n"
		);
	}

	void PrintHelpGlbPair(const char* name, const char* blurb)
	{
		std::printf(
			"%s - %s\n"
			"\n"
			"Usage:\n"
			"  assetconverter %s <glb-file> <output-basename>\n",
			name,
			blurb,
			name
		);
	}

	void PrintHelpSpriteMesh()
	{
		std::printf(
			"sprite-mesh - generate built-in sprite quad mesh protobuf\n"
			"\n"
			"Usage:\n"
			"  assetconverter sprite-mesh\n"
		);
	}

	void PrintHelpExportJson()
	{
		std::printf(
			"export-json - extract embedded glTF JSON from a .glb file\n"
			"\n"
			"Usage:\n"
			"  assetconverter export-json <glb-file> <output-json>\n"
		);
	}

	void PrintHelpBatch()
	{
		std::printf(
			"batch - run many commands from a text file\n"
			"\n"
			"Usage:\n"
			"  assetconverter batch <batch-file>\n"
			"\n"
			"Each non-empty line is one command (same words as the interactive prompt).\n"
			"Lines starting with # are comments. Example file:\n"
			"\n"
			"  # convert_assets.txt\n"
			"  texture png FontArial36.png FontArial36\n"
			"  xml MetricsArial36.xml MetricsArial36\n"
			"\n"
			"Exit code is 0 only if every line succeeds.\n"
		);
	}

	int PrintHelpFor(const char* cmd)
	{
		if (StrEq(cmd, "texture"))
		{
			PrintHelpTexture();
			return 0;
		}
		if (StrEq(cmd, "xml"))
		{
			PrintHelpXml();
			return 0;
		}
		if (StrEq(cmd, "mesh"))
		{
			PrintHelpGlbPair("mesh", "convert glTF mesh to protobuf");
			return 0;
		}
		if (StrEq(cmd, "joint"))
		{
			PrintHelpGlbPair("joint", "convert joint data from glb");
			return 0;
		}
		if (StrEq(cmd, "skin"))
		{
			PrintHelpGlbPair("skin", "convert skin data from glb");
			return 0;
		}
		if (StrEq(cmd, "skeleton"))
		{
			PrintHelpGlbPair("skeleton", "convert skeleton from glb");
			return 0;
		}
		if (StrEq(cmd, "hierarchy"))
		{
			PrintHelpGlbPair("hierarchy", "convert node hierarchy from glb");
			return 0;
		}
		if (StrEq(cmd, "anim"))
		{
			PrintHelpGlbPair("anim", "convert animation clips from glb");
			return 0;
		}
		if (StrEq(cmd, "sprite-mesh"))
		{
			PrintHelpSpriteMesh();
			return 0;
		}
		if (StrEq(cmd, "export-json"))
		{
			PrintHelpExportJson();
			return 0;
		}
		if (StrEq(cmd, "batch"))
		{
			PrintHelpBatch();
			return 0;
		}

		std::fprintf(stderr, "assetconverter: no help for '%s'. Try assetconverter --help.\n", cmd);
		return 1;
	}

	int CmdTexture(int argc, char** argv)
	{
		if (argc >= 3 && (StrEq(argv[2], "-h") || StrEq(argv[2], "--help")))
		{
			PrintHelpTexture();
			return 0;
		}
		if (argc != 5)
		{
			std::fprintf(
				stderr,
				"usage: assetconverter texture <png|tga|glb> <input-file> <output-basename>\n");
			return 1;
		}

		const char* const fmt = argv[2];
		const std::string inputPath = ResolveAssetInputPath(argv[3]);
		const char* const target = argv[4];

		if (StrEq(fmt, "png"))
		{
			if (!CreateTexturePNG(inputPath.c_str(), target))
			{
				return 1;
			}
		}
		else if (StrEq(fmt, "tga"))
		{
			if (!CreateTextureTGA(inputPath.c_str(), target))
			{
				return 1;
			}
		}
		else if (StrEq(fmt, "glb"))
		{
			if (!CreateTextureGLB(inputPath.c_str(), target))
			{
				return 1;
			}
		}
		else
		{
			std::fprintf(stderr, "assetconverter: texture format must be png, tga, or glb.\n");
			return 1;
		}

		return 0;
	}

	int CmdTwoArg(const char* cmdName, bool (*fn)(const char*, const char*), int argc, char** argv)
	{
		if (argc >= 3 && (StrEq(argv[2], "-h") || StrEq(argv[2], "--help")))
		{
			return PrintHelpFor(cmdName);
		}
		if (argc != 4)
		{
			std::fprintf(
				stderr,
				"usage: assetconverter %s <input-file> <output-basename>\n",
				cmdName);
			return 1;
		}
		const std::string inPath = ResolveAssetInputPath(argv[2]);
		if (!fn(inPath.c_str(), argv[3]))
		{
			return 1;
		}
		return 0;
	}

	int CmdGlbPair(const char* cmdName, bool (*fn)(const char*, const char*), int argc, char** argv)
	{
		if (argc >= 3 && (StrEq(argv[2], "-h") || StrEq(argv[2], "--help")))
		{
			return PrintHelpFor(cmdName);
		}
		if (argc != 4)
		{
			std::fprintf(
				stderr,
				"usage: assetconverter %s <glb-file> <output-basename>\n",
				cmdName);
			return 1;
		}
		const std::string inPath = ResolveAssetInputPath(argv[2]);
		if (!fn(inPath.c_str(), argv[3]))
		{
			return 1;
		}
		return 0;
	}

	int Dispatch(int argc, char** argv);

	int RunBatchFile(const char* progName, const char* batchPath)
	{
		FILE* f = nullptr;
#if defined(_MSC_VER)
		if (fopen_s(&f, batchPath, "r") != 0 || !f)
#else
		f = std::fopen(batchPath, "r");
		if (!f)
#endif
		{
			std::fprintf(stderr, "assetconverter: cannot open batch file '%s'.\n", batchPath);
			return 1;
		}

		char line[4096];
		int lineNum = 0;
		int anyFail = 0;
		while (std::fgets(line, sizeof(line), f))
		{
			++lineNum;
			char* nl = std::strchr(line, '\n');
			if (nl)
			{
				*nl = '\0';
			}
			char* cr = std::strchr(line, '\r');
			if (cr)
			{
				*cr = '\0';
			}

			std::vector<std::string> tokens = SplitWhitespace(line);
			if (tokens.empty())
			{
				continue;
			}
			if (tokens[0][0] == '#')
			{
				continue;
			}
			if (tokens[0].size() >= 2 && tokens[0][0] == '/' && tokens[0][1] == '/')
			{
				continue;
			}

			std::vector<std::string> storage;
			storage.reserve(tokens.size() + 1);
			storage.emplace_back(progName ? progName : "assetconverter");
			for (auto& t : tokens)
			{
				storage.push_back(std::move(t));
			}

			std::vector<char*> argvPtr;
			argvPtr.reserve(storage.size());
			for (auto& s : storage)
			{
				argvPtr.push_back(&s[0]);
			}

			const int r = Dispatch(static_cast<int>(argvPtr.size()), argvPtr.data());
			if (r != 0)
			{
				std::fprintf(
					stderr,
					"assetconverter: batch line %d failed (exit %d).\n",
					lineNum,
					r);
				anyFail = 1;
			}
		}

		std::fclose(f);
		return anyFail ? 1 : 0;
	}

	int Dispatch(int argc, char** argv)
	{
		const char* const cmd = argv[1];

		if (StrEq(cmd, "help"))
		{
			if (argc == 2)
			{
				PrintHelp();
				return 0;
			}
			return PrintHelpFor(argv[2]);
		}

		if (StrEq(cmd, "texture"))
		{
			return CmdTexture(argc, argv);
		}

		if (StrEq(cmd, "xml"))
		{
			return CmdTwoArg("xml", ConvertXML, argc, argv);
		}

		if (StrEq(cmd, "mesh"))
		{
			return CmdGlbPair("mesh", ConvertMesh, argc, argv);
		}

		if (StrEq(cmd, "joint"))
		{
			return CmdGlbPair("joint", ConvertJoint, argc, argv);
		}

		if (StrEq(cmd, "skin"))
		{
			return CmdGlbPair("skin", ConvertSkin, argc, argv);
		}

		if (StrEq(cmd, "skeleton"))
		{
			return CmdGlbPair("skeleton", ConvertSkeleton, argc, argv);
		}

		if (StrEq(cmd, "hierarchy"))
		{
			return CmdGlbPair("hierarchy", ConvertHierarchy, argc, argv);
		}

		if (StrEq(cmd, "anim"))
		{
			return CmdGlbPair("anim", ConvertAnim, argc, argv);
		}

		if (StrEq(cmd, "sprite-mesh"))
		{
			if (argc >= 3 && (StrEq(argv[2], "-h") || StrEq(argv[2], "--help")))
			{
				PrintHelpSpriteMesh();
				return 0;
			}
			if (argc != 2)
			{
				std::fprintf(stderr, "usage: assetconverter sprite-mesh\n");
				return 1;
			}
			if (!CreateSpriteMesh())
			{
				return 1;
			}
			return 0;
		}

		if (StrEq(cmd, "export-json"))
		{
			if (argc >= 3 && (StrEq(argv[2], "-h") || StrEq(argv[2], "--help")))
			{
				PrintHelpExportJson();
				return 0;
			}
			if (argc != 4)
			{
				std::fprintf(
					stderr,
					"usage: assetconverter export-json <glb-file> <output-json>\n");
				return 1;
			}
			const std::string glbPath = ResolveAssetInputPath(argv[2]);
			if (!GLTF::ExportJSONFile(glbPath.c_str(), argv[3]))
			{
				std::fprintf(
					stderr,
					"assetconverter: export-json failed (check paths and that the file is a valid .glb).\n");
				return 1;
			}
			return 0;
		}

		if (StrEq(cmd, "batch"))
		{
			if (argc >= 3 && (StrEq(argv[2], "-h") || StrEq(argv[2], "--help")))
			{
				PrintHelpBatch();
				return 0;
			}
			if (argc != 3)
			{
				std::fprintf(stderr, "usage: assetconverter batch <batch-file>\n");
				return 1;
			}
			const std::string path = ResolveAssetInputPath(argv[2]);
			return RunBatchFile(argv[0], path.c_str());
		}

		std::fprintf(stderr, "assetconverter: unknown command '%s'. Try assetconverter help.\n", cmd);
		return 1;
	}

	// Single argv[] invocation (used by the normal CLI and by interactive mode).
	int RunOneShot(int argc, char** argv)
	{
		if (argc >= 2 && (StrEq(argv[1], "-h") || StrEq(argv[1], "--help")))
		{
			PrintHelp();
			return 0;
		}

		if (argc >= 2 && (StrEq(argv[1], "-v") || StrEq(argv[1], "--version")))
		{
			PrintVersion();
			return 0;
		}

		if (argc < 2)
		{
			std::fprintf(stderr, "assetconverter: no command given. Try --help.\n");
			return 1;
		}

		return Dispatch(argc, argv);
	}

	int RunInteractiveSession(const char* progName, int argc, char** argv)
	{
		if (argc >= 2 && StrEq(argv[1], "batch"))
		{
			if (argc == 3 && (StrEq(argv[2], "-h") || StrEq(argv[2], "--help")))
			{
				PrintHelpBatch();
				return 0;
			}
			if (argc != 3)
			{
				std::fprintf(stderr, "usage: assetconverter batch <batch-file>\n");
				return 1;
			}
			const std::string path = ResolveAssetInputPath(argv[2]);
			return RunBatchFile(progName, path.c_str());
		}

		if (argc >= 2)
		{
			(void)RunOneShot(argc, argv);
			std::printf("\n");
		}

		std::printf(
			"Welcome to the assetconverter!\n"
			"Convert graphics assets to serialized protobuf.\n"
			"------------------------------------------------------------------------\n"
			"For a list of commands:  help\n"
			"To quit:  quit  |  exit\n"
			"\n> ");
		std::fflush(stdout);

		char line[4096];
		while (std::fgets(line, sizeof(line), stdin))
		{
			char* nl = std::strchr(line, '\n');
			if (nl)
			{
				*nl = '\0';
			}
			char* cr = std::strchr(line, '\r');
			if (cr)
			{
				*cr = '\0';
			}

			std::vector<std::string> tokens = SplitWhitespace(line);

			if (tokens.empty())
			{
				std::printf("> ");
				std::fflush(stdout);
				continue;
			}

			if (StrEq(tokens[0].c_str(), "quit") || StrEq(tokens[0].c_str(), "exit"))
			{
				return 0;
			}

			std::vector<std::string> storage;
			storage.reserve(tokens.size() + 1);
			storage.emplace_back(progName ? progName : "assetconverter");
			for (auto& t : tokens)
			{
				storage.push_back(std::move(t));
			}

			std::vector<char*> argvPtr;
			argvPtr.reserve(storage.size());
			for (auto& s : storage)
			{
				argvPtr.push_back(&s[0]);
			}

			(void)RunOneShot(static_cast<int>(argvPtr.size()), argvPtr.data());
			std::printf("\n> ");
			std::fflush(stdout);
		}

		return 0;
	}
} // namespace

int RunCli(int argc, char** argv)
{
	return RunInteractiveSession(argv[0], argc, argv);
}

// ---  End of File ---
