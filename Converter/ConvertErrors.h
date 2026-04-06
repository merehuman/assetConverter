//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#ifndef CONVERT_ERRORS_H
#define CONVERT_ERRORS_H

#include <cstdarg>
#include <cstdio>

#include "File.h"

namespace Azul
{

	inline bool ConvertFail(const char* message)
	{
		std::fprintf(stderr, "assetconverter: %s\n", message);
		return false;
	}

	inline bool ConvertFailFmt(const char* fmt, ...)
	{
		std::fprintf(stderr, "assetconverter: ");
		va_list ap;
		va_start(ap, fmt);
		std::vfprintf(stderr, fmt, ap);
		va_end(ap);
		std::fprintf(stderr, "\n");
		return false;
	}

	inline bool FileOk(File::Error err, const char* what, const char* path)
	{
		if (err == File::Error::SUCCESS)
		{
			return true;
		}
		std::fprintf(stderr, "assetconverter: %s", what);
		if (path && path[0])
		{
			std::fprintf(stderr, " ('%s')", path);
		}
		std::fprintf(stderr, ".\n");
		return false;
	}

} // namespace Azul

#endif

// --- End of File ---
