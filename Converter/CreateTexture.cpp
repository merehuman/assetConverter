//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "CreateTexture.h"
#include "textureData.h"
#include "GLTF.h"
#include "File.h"
#include "ConvertErrors.h"
#include "stb_image.h"

#include <cstring>

using namespace tinygltf;

namespace Azul
{
	static bool gltReadTGABits(const char *pFileName, textureData &textData);
	static bool gltReadPNGBits(const char *pFileName, textureData &textData);

	// textureData::pFileName is FILE_NAME_SIZE bytes; full OS paths can exceed that.
	static void CopyTextureFileNameToField(char* const dest, const size_t destCapacity, const char* const src)
	{
		if (!dest || destCapacity == 0)
		{
			return;
		}
		dest[0] = '\0';
		if (!src)
		{
			return;
		}
		const size_t len = strlen(src);
		const size_t maxCopy = destCapacity - 1;
		const size_t n = (len < maxCopy) ? len : maxCopy;
		memcpy_s(dest, destCapacity, src, n);
		dest[n] = '\0';
	}

	// Define targa header. This is only used locally.
#pragma pack(1)
	typedef struct
	{
		char	identsize;               // Size of ID field that follows header (0)
		char	colorMapType;            // 0 = None, 1 = paletted
		char	imageType;               // 0 = none, 1 = indexed, 2 = rgb, 3 = grey, +8=rle
		unsigned short	colorMapStart;   // First colour map entry
		unsigned short	colorMapLength;  // Number of colors
		unsigned char 	colorMapBits;    // bits per palette entry
		unsigned short	xstart;          // image x origin
		unsigned short	ystart;          // image y origin
		unsigned short	width;           // width in pixels
		unsigned short	height;          // height in pixels
		char	bits;                    // bits per pixel (8 16, 24, 32)
		char	descriptor;              // image descriptor
	} TGAHEADER;
#pragma pack(8)


	bool CreateTexturePNG(const char *const pFileName, const char *const pTargetName)
	{
		if (!pFileName)
		{
			return ConvertFail("texture: missing input path.");
		}
		Trace::out("%-25s", pFileName);

		std::string BaseName = pTargetName;

		textureData  runModel;

		runModel.enabled = true;
		runModel.textType = textureData::TEXTURE_TYPE::PNG;
		runModel.magFilter = textureData::TEXTURE_MAG_FILTER::MAG_LINEAR;
		runModel.minFilter = textureData::TEXTURE_MIN_FILTER::MIN_LINEAR;
		runModel.wrapS = textureData::TEXTURE_WRAP::WRAP_CLAMP_TO_EDGE;
		runModel.wrapT = textureData::TEXTURE_WRAP::WRAP_CLAMP_TO_EDGE;
		runModel.pixel_type = textureData::TEXTURE_COMPONENT::UNSIGNED_BYTE;
		runModel.as_is = false;

		CopyTextureFileNameToField(runModel.pFileName, textureData::FILE_NAME_SIZE, pFileName);

		if (!gltReadPNGBits(pFileName, runModel))
		{
			return false;
		}

		textureData_proto mA_proto;
		runModel.Serialize(mA_proto);

		File::Handle fh = nullptr;
		File::Error err;
		bool status;

		const char *pProtoFileType = nullptr;
		status = GLTF::GetAzulProtoType(pProtoFileType, runModel);
		if (!status)
		{
			return ConvertFail("texture: could not determine protobuf output type.");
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

		return true;
	}

	bool CreateTextureTGA(const char *const pFileName, const char *const pTargetName)
	{
		if (!pFileName)
		{
			return ConvertFail("texture: missing input path.");
		}

		Trace::out("%-25s", pFileName);

		unsigned int len = strlen(pFileName);
		char *pTmp = new char[len + 1]();
		memset(pTmp, 0, len);
		memcpy(pTmp, pFileName, len - strlen(".tga"));

		std::string BaseName = pTargetName;
		delete[] pTmp;

		textureData  runModel;

		runModel.enabled = true;
		runModel.textType = textureData::TEXTURE_TYPE::TGA;
		runModel.magFilter = textureData::TEXTURE_MAG_FILTER::MAG_LINEAR;
		runModel.minFilter = textureData::TEXTURE_MIN_FILTER::MIN_LINEAR;
		runModel.wrapS = textureData::TEXTURE_WRAP::WRAP_CLAMP_TO_EDGE;
		runModel.wrapT = textureData::TEXTURE_WRAP::WRAP_CLAMP_TO_EDGE;
		runModel.pixel_type = textureData::TEXTURE_COMPONENT::UNSIGNED_BYTE;
		runModel.as_is = false;

		CopyTextureFileNameToField(runModel.pFileName, textureData::FILE_NAME_SIZE, pFileName);

		if (!gltReadTGABits(pFileName, runModel))
		{
			return false;
		}

		textureData_proto mA_proto;
		runModel.Serialize(mA_proto);

		File::Handle fh = nullptr;
		File::Error err;
		bool status;

		const char *pProtoFileType = nullptr;
		status = GLTF::GetAzulProtoType(pProtoFileType, runModel);
		if (!status)
		{
			return ConvertFail("texture: could not determine protobuf output type.");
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
			return ConvertFail("texture: out of memory reading output.");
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

	bool CreateTextureGLB(const char* const pFileName, const char* const pTargetName)
	{
		if (!pFileName)
		{
			return ConvertFail("texture: missing input path.");
		}

		bool status;
		tinygltf::Model gltfModel;

		textureData runTexture;

		Trace::out("%-25s", pFileName);

		status = GLTF::LoadBinary(gltfModel, pFileName);
		if (!status)
		{
			return ConvertFailFmt("failed to load glTF file '%s'.", pFileName);
		}

		char* poBuff = nullptr;
		unsigned int BuffSize(0);
		status = GLTF::GetGLBRawBuffer(poBuff, BuffSize, pFileName);
		if (!status)
		{
			return ConvertFailFmt("failed to read GLB data for '%s'.", pFileName);
		}

		char* poJSON = nullptr;
		unsigned int JsonSize(0);
		status = GLTF::GetRawJSON(poJSON, JsonSize, poBuff, BuffSize);
		if (!status)
		{
			delete[] poBuff;
			return ConvertFailFmt("could not read JSON chunk from '%s'.", pFileName);
		}

		char* pBinaryBuff = nullptr;
		unsigned int BinaryBuffSize(0);
		status = GLTF::GetBinaryBuffPtr(pBinaryBuff, BinaryBuffSize, poBuff, BuffSize);
		if (!status)
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFailFmt("could not read binary buffer from '%s'.", pFileName);
		}

		(void)pBinaryBuff;
		(void)BinaryBuffSize;

		if (gltfModel.materials.empty() ||
			gltfModel.materials[0].pbrMetallicRoughness.baseColorTexture.index < 0)
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFailFmt("file '%s' has no base color texture.", pFileName);
		}

		int textureIndex = gltfModel.materials[0].pbrMetallicRoughness.baseColorTexture.index;
		if (textureIndex < 0 || (size_t)textureIndex >= gltfModel.textures.size())
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFail("texture glb: invalid texture index.");
		}

		int imageIndex = gltfModel.textures[textureIndex].source;
		if (imageIndex < 0 || (size_t)imageIndex >= gltfModel.images.size())
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFail("texture glb: invalid image index.");
		}

		const tinygltf::Image& image = gltfModel.images[imageIndex];
		if (image.mimeType != "image/png")
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFail("texture glb: embedded image must be PNG.");
		}

		int bufferViewIndex = image.bufferView;
		if (bufferViewIndex < 0 || (size_t)bufferViewIndex >= gltfModel.bufferViews.size())
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFail("texture glb: invalid buffer view for image.");
		}

		const tinygltf::BufferView& bufferView = gltfModel.bufferViews[bufferViewIndex];
		if (bufferView.buffer < 0 || (size_t)bufferView.buffer >= gltfModel.buffers.size())
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFail("texture glb: invalid buffer index.");
		}

		const tinygltf::Buffer& buffer = gltfModel.buffers[bufferView.buffer];

		runTexture.dataSize = bufferView.byteLength;
		runTexture.poData = new unsigned char[runTexture.dataSize];
		if (!runTexture.poData)
		{
			delete[] poBuff;
			delete[] poJSON;
			return ConvertFail("texture glb: out of memory for image data.");
		}
		memcpy(runTexture.poData, &buffer.data[bufferView.byteOffset], runTexture.dataSize);

		std::string outputFileName = std::string(pTargetName) + ".png";
		Trace::out(" --> %+30s\n", outputFileName.c_str());

		File::Handle fh = nullptr;
		File::Error err = File::Open(fh, outputFileName.c_str(), File::Mode::WRITE);
		if (!FileOk(err, "open for write", outputFileName.c_str()))
		{
			delete[] poBuff;
			delete[] poJSON;
			delete[] runTexture.poData;
			return false;
		}

		err = File::Write(fh, runTexture.poData, runTexture.dataSize);
		if (!FileOk(err, "write", outputFileName.c_str()))
		{
			(void)File::Close(fh);
			delete[] poBuff;
			delete[] poJSON;
			delete[] runTexture.poData;
			return false;
		}

		err = File::Close(fh);
		if (!FileOk(err, "close after write", outputFileName.c_str()))
		{
			delete[] poBuff;
			delete[] poJSON;
			delete[] runTexture.poData;
			return false;
		}

		delete[] poBuff;
		delete[] poJSON;
		delete[] runTexture.poData;

		return true;
	}

	//-----------------------------------------------------------------------------
	// Allocate memory and load targa bits. Returns pointer to new buffer,
	// height, and width of texture, and the OpenGL format of data.
	// Call free() on buffer when finished!
	// This only works on pretty vanilla targas... 8, 24, or 32 bit color
	// only, no palettes, no RLE encoding.
	//-----------------------------------------------------------------------------
	static bool gltReadTGABits(const char *pFileName, textureData &textData)
	{
		int Width = 0;
		int Height = 0;
		int comp = 0;
		const int req_comp = 4;

		unsigned char* pBits = stbi_load(pFileName, &Width, &Height, &comp, req_comp);

		if (!pBits)
		{
			return ConvertFailFmt("failed to load TGA image '%s'.", pFileName);
		}

		const textureData::TEXTURE_EFORMAT eFormat = (comp == 3)
			? textureData::TEXTURE_EFORMAT::EFORMAT_RGB
			: textureData::TEXTURE_EFORMAT::EFORMAT_RGBA;
		const textureData::TEXTURE_NCOMPONENT nComponents = (comp == 3)
			? textureData::TEXTURE_NCOMPONENT::NCOMPONENT_RGB
			: textureData::TEXTURE_NCOMPONENT::NCOMPONENT_RGBA;

		textData.eFormat = eFormat;
		textData.nComponent = nComponents;
		textData.width = (unsigned int)Width;
		textData.height = (unsigned int)Height;
		textData.component = (unsigned int)req_comp;
		textData.bits = (unsigned int)comp;
		textData.dataSize = (unsigned long)(Width * Height * req_comp);
		textData.poData = pBits;

		return true;
	}

	static bool gltReadPNGBits(const char *pFileName, textureData &textData)
	{
		unsigned long ImageSize = 0;
		unsigned char *pBits = nullptr;

		int Width = 0;
		int Height = 0;
		int comp = 0;
		const int req_comp = 4;

		textureData::TEXTURE_EFORMAT eFormat = textureData::TEXTURE_EFORMAT::EFORMAT_RGB;
		textureData::TEXTURE_NCOMPONENT nComponents = textureData::TEXTURE_NCOMPONENT::NCOMPONENT_RGB;

		pBits = stbi_load(pFileName, &Width, &Height, &comp, req_comp);

		if (!pBits)
		{
			return ConvertFailFmt("failed to load PNG '%s' (missing or unreadable).", pFileName);
		}

		ImageSize = (unsigned int)(Width * Height * req_comp);

		if (comp == 1)
		{
			eFormat = textureData::TEXTURE_EFORMAT::EFORMAT_RGB;
			nComponents = textureData::TEXTURE_NCOMPONENT::NCOMPONENT_RGB;
		}
		else if (comp == 2)
		{
			eFormat = textureData::TEXTURE_EFORMAT::EFORMAT_RGBA;
			nComponents = textureData::TEXTURE_NCOMPONENT::NCOMPONENT_RGBA;
		}
		else if (comp == 3)
		{
			eFormat = textureData::TEXTURE_EFORMAT::EFORMAT_RGB;
			nComponents = textureData::TEXTURE_NCOMPONENT::NCOMPONENT_RGB;
		}
		else if (comp == 4)
		{
			eFormat = textureData::TEXTURE_EFORMAT::EFORMAT_RGBA;
			nComponents = textureData::TEXTURE_NCOMPONENT::NCOMPONENT_RGBA;
		}
		else
		{
			stbi_image_free(pBits);
			return ConvertFailFmt("unsupported PNG channel count comp=%d for '%s'.", comp, pFileName);
		}

		textData.eFormat = eFormat;
		textData.nComponent = nComponents;
		textData.width = (unsigned int)Width;
		textData.height = (unsigned int)Height;
		textData.component = (unsigned int)req_comp;
		textData.bits = (unsigned int)comp;
		textData.dataSize = ImageSize;
		textData.poData = (unsigned char *)pBits;

		return true;
	}
}

// --- End of File ---
