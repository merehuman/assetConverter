//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#include "Skeleton.h"
#include "File.h"
#include "HierarchyData.h"
#include "ConvertErrors.h"
#include <algorithm>
#include <vector>

namespace Azul
{
	skeleton::skeleton()
		:nodeIndex(-1),
		nodeName(),
		parentIndex(-1),
		parentName("unknown")
	{

	};

	bool SKEL::CreateSkeleton(Model &model, const char *const pTargetName)
	{
		if (!pTargetName || !pTargetName[0])
		{
			return ConvertFail("skeleton: missing output basename.");
		}

		this->skeletonVector.reserve(model.nodes.size());
		for (size_t i = 0; i < model.nodes.size(); i++)
		{
			skeleton tmpSkeleton;
			this->skeletonVector.push_back(tmpSkeleton);
		}

		for (size_t i = 0; i < this->skeletonVector.size(); i++)
		{
			auto pNode = model.nodes[i];
			skeletonVector[i].nodeIndex = (int)i;
			skeletonVector[i].nodeName = pNode.name;
			for (size_t j = 0; j < pNode.children.size(); j++)
			{
				skeletonVector[(size_t)pNode.children[j]].nodeIndex = pNode.children[j];
				skeletonVector[(size_t)pNode.children[j]].nodeName = model.nodes[(size_t)pNode.children[j]].name;
				skeletonVector[(size_t)pNode.children[j]].parentIndex = (int)i;
				skeletonVector[(size_t)pNode.children[j]].parentName = pNode.name;
			}
		}

		skeletonTable.reserve(skeletonVector.size());
		for (size_t i = 0; i < skeletonVector.size(); i++)
		{
			skeleton_table table;

			table.nodeIndex = skeletonVector[i].nodeIndex;
			table.parentIndex = skeletonVector[i].parentIndex;

			memset(table.nodeName, 0, SkelEntry::SKELETON_NAME_SIZE);
			strncpy_s(table.nodeName,
					  SkelEntry::SKELETON_NAME_SIZE,
					  skeletonVector[i].nodeName.c_str(),
					  SkelEntry::SKELETON_NAME_SIZE - 1);

			table.nodeIndex = table.nodeIndex;
			table.parentIndex = table.parentIndex;
			if (table.parentIndex < -1)
			{
				table.parentIndex = -1;
			}
			skeletonTable.push_back(table);
		}

		unsigned int numBones = skeletonTable.size();
		SkelData *pSkelData = new SkelData(numBones);
		if (!pSkelData)
		{
			return ConvertFail("skeleton: out of memory.");
		}

		for (size_t i = 0; i < numBones; i++)
		{
			pSkelData->poSkelEntry[i].set(skeletonTable[i].nodeIndex,
										  skeletonTable[i].parentIndex,
										  &skeletonTable[i].nodeName[0]);
		}

		SkelData_proto mA_proto;
		pSkelData->Serialize(mA_proto);

		File::Handle fh = nullptr;
		File::Error err;

		std::string sProtoFileType = "s";
		std::string sBaseName = pTargetName;

		std::string OutputFileName = sBaseName + "." + sProtoFileType + ".proto.azul";
		Trace::out(" --> %+30s\n", OutputFileName.c_str());
		err = File::Open(fh, OutputFileName.c_str(), File::Mode::WRITE);
		if (!FileOk(err, "open for write", OutputFileName.c_str()))
		{
			delete pSkelData;
			return false;
		}

		std::string strOut;
		mA_proto.SerializeToString(&strOut);

		err = File::Write(fh, strOut.data(), strOut.length());
		if (!FileOk(err, "write", OutputFileName.c_str()))
		{
			(void)File::Close(fh);
			delete pSkelData;
			return false;
		}

		err = File::Close(fh);
		if (!FileOk(err, "close after write", OutputFileName.c_str()))
		{
			delete pSkelData;
			return false;
		}

		err = File::Open(fh, OutputFileName.c_str(), File::Mode::READ);
		if (!FileOk(err, "open for read", OutputFileName.c_str()))
		{
			delete pSkelData;
			return false;
		}

		err = File::Seek(fh, File::Position::END, 0);
		if (!FileOk(err, "seek end", OutputFileName.c_str()))
		{
			(void)File::Close(fh);
			delete pSkelData;
			return false;
		}

		DWORD FileLength = 0;
		err = File::Tell(fh, FileLength);
		if (!FileOk(err, "tell", OutputFileName.c_str()))
		{
			(void)File::Close(fh);
			delete pSkelData;
			return false;
		}

		char *poNewBuff = new char[FileLength]();
		if (!poNewBuff)
		{
			(void)File::Close(fh);
			delete pSkelData;
			return ConvertFail("skeleton: out of memory reading output.");
		}

		err = File::Seek(fh, File::Position::BEGIN, 0);
		if (!FileOk(err, "seek begin", OutputFileName.c_str()))
		{
			delete[] poNewBuff;
			(void)File::Close(fh);
			delete pSkelData;
			return false;
		}

		err = File::Read(fh, poNewBuff, FileLength);
		if (!FileOk(err, "read", OutputFileName.c_str()))
		{
			delete[] poNewBuff;
			(void)File::Close(fh);
			delete pSkelData;
			return false;
		}

		err = File::Close(fh);
		if (!FileOk(err, "close after read", OutputFileName.c_str()))
		{
			delete[] poNewBuff;
			delete pSkelData;
			return false;
		}

		SkelData_proto mB_proto;
		mB_proto.ParseFromArray(poNewBuff, (int)FileLength);

		SkelData mB;
		mB.Deserialize(mB_proto);

		delete[] poNewBuff;
		delete pSkelData;

		return true;
	}


	bool SKEL::CreateHierarchy(Model &model, const char *const pTargetName)
	{
		if (!pTargetName || !pTargetName[0])
		{
			return ConvertFail("hierarchy: missing output basename.");
		}

		if (model.skins.empty())
		{
			return ConvertFail("hierarchy: glTF has no skin (required for joint table).");
		}

		this->skeletonVector.reserve(model.nodes.size());
		for (size_t i = 0; i < model.nodes.size(); i++)
		{
			skeleton tmpSkeleton;
			this->skeletonVector.push_back(tmpSkeleton);
		}

		size_t StartNodeIndex = 0;

		for (size_t i = StartNodeIndex; i < StartNodeIndex + this->skeletonVector.size(); i++)
		{
			auto pNode = model.nodes[i];
			skeletonVector[i - StartNodeIndex].nodeIndex = (int)i;
			skeletonVector[i - StartNodeIndex].nodeName = pNode.name;
			for (size_t j = 0; j < pNode.children.size(); j++)
			{
				skeletonVector[(size_t)pNode.children[j] - StartNodeIndex].nodeIndex = pNode.children[j];
				skeletonVector[(size_t)pNode.children[j] - StartNodeIndex].nodeName = model.nodes[(size_t)pNode.children[j]].name;
				skeletonVector[(size_t)pNode.children[j] - StartNodeIndex].parentIndex = (int)i;
				skeletonVector[(size_t)pNode.children[j] - StartNodeIndex].parentName = pNode.name;
			}
		}

		skeletonTable.reserve(skeletonVector.size());

		for (size_t i = 0; i < skeletonVector.size(); i++)
		{
			skeleton_table table;

			table.nodeIndex = skeletonVector[i].nodeIndex;
			table.parentIndex = skeletonVector[i].parentIndex;

			memset(table.nodeName, 0, SkelEntry::SKELETON_NAME_SIZE);
			strncpy_s(table.nodeName,
					  SkelEntry::SKELETON_NAME_SIZE,
					  skeletonVector[i].nodeName.c_str(),
					  SkelEntry::SKELETON_NAME_SIZE - 1);

			skeletonTable.push_back(table);
		}

		int MaxDepth = -1;
		for (size_t i = 0; i < skeletonTable.size(); i++)
		{
			int start = (int)i;
			int curr = start;
			int count = 0;
			while (curr != -1)
			{
				curr = (int)skeletonTable[(size_t)curr].parentIndex;
				count++;
			}

			if (count > MaxDepth)
			{
				MaxDepth = count;
			}
		}

		std::vector<std::vector<int>> TableA;
		for (size_t i = 0; i < skeletonTable.size(); i++)
		{
			std::vector<int> entry;

			int start = (int)i;
			int curr = start;
			int count = 0;
			while (curr != -1)
			{
				entry.push_back(skeletonTable[(size_t)curr].nodeIndex);

				curr = (int)skeletonTable[(size_t)curr].parentIndex;
				count++;
			}

			std::reverse(entry.begin(), entry.end());

			size_t extra = ((size_t)MaxDepth - entry.size());
			for (size_t j = 0; j < extra; j++)
			{
				entry.push_back(-1);
			}

			TableA.push_back(entry);
		}

		std::vector<std::vector<int>> CorrectedTableA;

		for (size_t k = 0; k < model.skins[0].joints.size(); k++)
		{
			size_t i = (unsigned int)model.skins[0].joints[k];
			CorrectedTableA.push_back(TableA[i]);
		}

		HierarchyData hData(CorrectedTableA.size(), (unsigned int)MaxDepth);
		size_t k = 0;
		for (size_t i = 0; i < CorrectedTableA.size(); i++)
		{
			for (size_t j = 0; j < CorrectedTableA[i].size(); j++)
			{
				hData.poData[k++] = (unsigned int)CorrectedTableA[i][j];
			}
		}

		HierarchyData_proto hA_proto;
		hData.Serialize(hA_proto);

		HierarchyData hB;
		hB.Deserialize(hA_proto);

		File::Handle fh = nullptr;
		File::Error err;

		std::string sProtoFileType = "h";
		std::string sBaseName = pTargetName;

		std::string OutputFileName = sBaseName + "." + sProtoFileType + ".proto.azul";
		Trace::out(" --> %+30s\n", OutputFileName.c_str());
		err = File::Open(fh, OutputFileName.c_str(), File::Mode::WRITE);
		if (!FileOk(err, "open for write", OutputFileName.c_str()))
		{
			return false;
		}

		std::string strOut;
		hA_proto.SerializeToString(&strOut);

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
			return ConvertFail("hierarchy: out of memory reading output.");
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
