#pragma once
#include <string>
#include <unordered_set>
#include <vector>
#include "glm.hpp"

struct TetMeshData;

namespace utils
{
	std::string readShaderFileToString(const std::string& filepath);
	std::string getShaderPath(const std::string& filename);
	std::string readFileToString(const std::string& filepath);

	float getMaterialParameterMu(float E, float nu);
	float getMaterialParameterLambda(float E, float nu);

	void buildColorGroups(const TetMeshData& meshData, std::vector<std::vector<int>>& outputColors);
	bool validateColoring(const std::vector<std::unordered_set<int>>& adjacency, const std::vector<int>& vertexColor);

	unsigned int gridSize(unsigned int totalSize, unsigned int blockSize);
};
