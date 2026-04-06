//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "json.hpp"
#include "File.h"

#include "pugixml.hpp"
#include "FontData.h"
#include "FontEntry.h"
#include "ConvertXML.h"
#include "ConvertErrors.h"

using namespace Azul;

namespace Azul
{
	bool ConvertXML(const char *const pFileName, const char *const pTargetName)
	{
		if (!pFileName)
		{
			return ConvertFail("xml: missing input path.");
		}
		Trace::out("%-25s", pFileName);

		std::string BaseName = pTargetName;

		pugi::xml_document doc;
		pugi::xml_parse_result result = doc.load_file(pFileName);
		if (!result)
		{
			return ConvertFailFmt("failed to parse XML '%s' (%s).", pFileName, result.description());
		}

		unsigned int count = 0;
		for (pugi::xml_node node = doc.child("fontMetrics").child("character"); node; node = node.next_sibling("character"))
		{
			count++;
		}

		FontData FontDataA(count);

		int i = -1;
		for (pugi::xml_node node = doc.child("fontMetrics").child("character"); node; node = node.next_sibling("character"))
		{
			unsigned int key = node.attribute("key").as_uint();
			if (key <= 31 || key >= 128)
			{
				return ConvertFailFmt("xml: character key %u out of range in '%s'.", key, pFileName);
			}

			float x = node.child("x").text().as_float();
			float y = node.child("y").text().as_float();
			float width = node.child("width").text().as_float();
			float height = node.child("height").text().as_float();
			if (x <= -1.0f || y <= -1.0f || width <= -1.0f || height <= -1.0f)
			{
				return ConvertFailFmt("xml: invalid metrics for key %u in '%s'.", key, pFileName);
			}

			i++;
			FontDataA.poFontEntry[i].set(key, x, y, width, height);
		}

		if ((unsigned int)(i + 1) != count)
		{
			return ConvertFailFmt("xml: character count mismatch in '%s'.", pFileName);
		}

		FontData_proto fontDataA_proto;
		FontDataA.Serialize(fontDataA_proto);

		File::Handle fh = nullptr;
		File::Error err;

		const char *pProtoFileType = ".xml";

		std::string OutputFileName = BaseName + pProtoFileType + ".proto.azul";

		Trace::out(" --> %+30s\n", OutputFileName.c_str());

		err = File::Open(fh, OutputFileName.c_str(), File::Mode::WRITE);
		if (!FileOk(err, "open for write", OutputFileName.c_str()))
		{
			return false;
		}

		std::string strOut;
		fontDataA_proto.SerializeToString(&strOut);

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
			return ConvertFail("out of memory reading font output.");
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

		delete[] poNewBuff;

		return true;
	}
}

// --- End of File ---
