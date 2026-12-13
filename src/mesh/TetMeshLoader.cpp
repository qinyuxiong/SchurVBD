#include "TetMeshLoader.h"
#include <cmath>
#include <map>
#include <set>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sstream>

namespace
{
	struct FaceKey
	{
		uint32_t v[3];
		FaceKey(uint32_t a, uint32_t b, uint32_t c)
		{
			v[0] = a; v[1] = b; v[2] = c;
			std::sort(v, v + 3);
		}
		bool operator<(const FaceKey& o) const
		{
			return std::lexicographical_compare(v, v + 3, o.v, o.v + 3);
		}
	};

	void extractSurfaceFaces(TetMeshData& data)
	{
		std::map<FaceKey, std::pair<TriFace, int>> faceCount;

		for (const auto& tet : data.tetrahedra)
		{
			TriFace faces[4] = {
				{tet.v[0], tet.v[1], tet.v[2]},
				{tet.v[0], tet.v[1], tet.v[3]},
				{tet.v[0], tet.v[2], tet.v[3]},
				{tet.v[1], tet.v[2], tet.v[3]}
			};

			for (int f = 0; f < 4; f++)
			{
				FaceKey key(faces[f].v[0], faces[f].v[1], faces[f].v[2]);
				auto it = faceCount.find(key);
				if (it == faceCount.end())
					faceCount[key] = {faces[f], 1};
				else
					it->second.second++;
			}
		}

		for (const auto& pair : faceCount)
		{
			if (pair.second.second == 1)
				data.surfaceFaces.push_back(pair.second.first);
		}
	}
}

namespace tet_mesh_loader
{

TetMeshData loadFromMSHFile(const std::string& path)
{
	TetMeshData data;

	std::ifstream file(path);
	if (!file.is_open())
	{
		std::cerr << "Error: Could not open file " << path << std::endl;
		return data;
	}

	std::string line;

	std::map<int, glm::vec3> nodeMap;
	std::map<int, uint32_t> tagToIndex;
	std::vector<TriFace> surfaceFaceCandidates;

	while (std::getline(file, line))
	{
		if (line.empty()) continue;

		if (line == "$Nodes")
		{
			std::getline(file, line);
			std::istringstream headerIss(line);
			int numEntityBlocks, numNodes, minTag, maxTag;
			headerIss >> numEntityBlocks >> numNodes >> minTag >> maxTag;

			for (int block = 0; block < numEntityBlocks; block++)
			{
				std::getline(file, line);
				std::istringstream blockHeaderIss(line);
				int entityDim, entityTag, parametric, numNodesInBlock;
				blockHeaderIss >> entityDim >> entityTag >> parametric >> numNodesInBlock;

				std::vector<int> nodeTags(numNodesInBlock);
				for (int i = 0; i < numNodesInBlock; i++)
				{
					std::getline(file, line);
					nodeTags[i] = std::stoi(line);
				}

				for (int i = 0; i < numNodesInBlock; i++)
				{
					std::getline(file, line);
					std::istringstream coordIss(line);
					glm::vec3 pos(0.0f);
					coordIss >> pos.x >> pos.y >> pos.z;
					nodeMap[nodeTags[i]] = pos;
				}
			}
		}
		else if (line == "$Elements")
		{
			std::getline(file, line);
			std::istringstream headerIss(line);
			int numEntityBlocks, numElements, minTag, maxTag;
			headerIss >> numEntityBlocks >> numElements >> minTag >> maxTag;

			for (int block = 0; block < numEntityBlocks; block++)
			{
				std::getline(file, line);
				std::istringstream blockHeaderIss(line);
				int entityDim, entityTag, elementType, numElementsInBlock;
				blockHeaderIss >> entityDim >> entityTag >> elementType >> numElementsInBlock;

				if (elementType == 4)
				{
					for (int i = 0; i < numElementsInBlock; i++)
					{
						std::getline(file, line);
						std::istringstream elemIss(line);
						int elemTag;
						int n1, n2, n3, n4;
						elemIss >> elemTag >> n1 >> n2 >> n3 >> n4;
						data.tetrahedra.push_back({static_cast<uint32_t>(n1),
						                           static_cast<uint32_t>(n2),
						                           static_cast<uint32_t>(n3),
						                           static_cast<uint32_t>(n4)});
					}
				}
				else if (elementType == 2)
				{
					for (int i = 0; i < numElementsInBlock; i++)
					{
						std::getline(file, line);
						std::istringstream elemIss(line);
						int elemTag;
						int n1, n2, n3;
						elemIss >> elemTag >> n1 >> n2 >> n3;
						surfaceFaceCandidates.push_back({static_cast<uint32_t>(n1),
						                                 static_cast<uint32_t>(n2),
						                                 static_cast<uint32_t>(n3)});
					}
				}
				else
				{
					for (int i = 0; i < numElementsInBlock; i++)
						std::getline(file, line);
				}
			}
		}
	}

	file.close();

	if (nodeMap.empty() || data.tetrahedra.empty())
	{
		std::cerr << "Warning: No nodes or tetrahedra found in " << path << std::endl;
		return data;
	}

	std::set<int> usedTags;
	for (const auto& tet : data.tetrahedra)
	{
		for (int i = 0; i < 4; i++)
			usedTags.insert(static_cast<int>(tet.v[i]));
	}

	data.vertices.resize(usedTags.size());
	uint32_t idx = 0;
	for (int tag : usedTags)
	{
		tagToIndex[tag] = idx;
		data.vertices[idx].position = nodeMap[tag];
		idx++;
	}

	for (auto& tet : data.tetrahedra)
	{
		for (int i = 0; i < 4; i++)
		{
			auto it = tagToIndex.find(static_cast<int>(tet.v[i]));
			if (it != tagToIndex.end())
				tet.v[i] = it->second;
			else
				std::cerr << "Warning: tetrahedron references unknown node tag " << tet.v[i] << std::endl;
		}
	}

	if (!surfaceFaceCandidates.empty())
	{
		for (auto& face : surfaceFaceCandidates)
		{
			bool valid = true;
			for (int i = 0; i < 3; i++)
			{
				auto it = tagToIndex.find(static_cast<int>(face.v[i]));
				if (it != tagToIndex.end())
					face.v[i] = it->second;
				else
				{
					valid = false;
					break;
				}
			}
			if (valid)
				data.surfaceFaces.push_back(face);
		}
	}
	else
	{
		extractSurfaceFaces(data);
	}

	std::cout << "Loaded MSH file: " << path << std::endl;
	std::cout << "  Nodes: " << data.vertices.size()
	          << ", Tets: " << data.tetrahedra.size()
	          << ", Surface faces: " << data.surfaceFaces.size() << std::endl;

	return data;
}

}
