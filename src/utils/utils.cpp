#include "utils.h"
#include <fstream>
#include <sstream>
#include <filesystem>
#include <numeric>
#include <algorithm>
#include "../mesh/TetMesh.h"
#include <iostream>
#include <map>

namespace utils
{
	std::string readShaderFileToString(const std::string& filepath)
	{
		return readFileToString(getShaderPath(filepath));
	}

	std::string getShaderPath(const std::string& filename)
	{
		std::filesystem::path exePath = std::filesystem::current_path();
		std::filesystem::path shaderPath = exePath / filename;

		if (!std::filesystem::exists(shaderPath)) {

			std::filesystem::path fallbackPath = exePath.parent_path().parent_path();
			shaderPath = fallbackPath / "src" / "rendering" / "shaders" / filename;
		}

		return shaderPath.string();
	}

	std::string readFileToString(const std::string& filepath)
	{
		std::ifstream file(filepath);
		if (!file.is_open()) {
			printf("Failed to open file: %s\n", filepath.c_str());
			return "";
		}

		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}

	float getMaterialParameterMu(float E, float nu)
	{
		return E / (2.0f * (1.0f + nu));
	}

	float getMaterialParameterLambda(float E, float nu)
	{
		return (E * nu) / ((1.0f + nu) * (1.0f - 2.0f * nu));
	}

	void buildColorGroups(const TetMeshData& meshData, std::vector<std::vector<int>>& outputColors)
	{
		int tetSize = meshData.tetrahedra.size();
		int pointSize = meshData.vertices.size();

		std::vector<std::unordered_set<int>> adjacency(pointSize);

		for (int i = 0; i < tetSize; i++) {
			const auto& tet = meshData.tetrahedra[i];

			for (int j = 0; j < 4; j++) {
				for (int k = 0; k < 4; k++) {
					if (j != k) {
						adjacency[tet.v[j]].insert(tet.v[k]);
					}
				}
			}
		}

		std::vector<int> vertexColor(pointSize, -1);
		int maxColor = -1;

		std::vector<int> order(pointSize);
		std::iota(order.begin(), order.end(), 0);
		std::sort(order.begin(), order.end(),
			[&adjacency](int a, int b) {
				return adjacency[a].size() > adjacency[b].size();
			});

		for (int vertex : order) {
			std::vector<bool> usedColors(maxColor + 2, false);

			for (int neighbor : adjacency[vertex]) {
				if (vertexColor[neighbor] != -1) {
					int color = vertexColor[neighbor];
					if (color < usedColors.size()) {
						usedColors[color] = true;
					}
				}
			}

			int color = 0;
			while (color < usedColors.size() && usedColors[color]) {
				color++;
			}

			vertexColor[vertex] = color;
			maxColor = maxColor > color ? maxColor : color;
		}

		outputColors.resize(maxColor + 1);
		for (int i = 0; i < pointSize; i++) {
			outputColors[vertexColor[i]].push_back(i);
		}

		bool valid = validateColoring(adjacency, vertexColor);
		if (!valid) {
			std::cerr << "Warning: Coloring validation failed!" << std::endl;
		}
	}

	bool validateColoring(const std::vector<std::unordered_set<int>>& adjacency, const std::vector<int>& vertexColor)
	{
		for (int i = 0; i < adjacency.size(); i++) {
			for (int neighbor : adjacency[i]) {
				if (vertexColor[i] == vertexColor[neighbor]) {
					std::cerr << "Error: Adjacent vertices " << i
						<< " and " << neighbor
						<< " have same color " << vertexColor[i] << std::endl;
					return false;
				}
			}
		}

		std::map<int, int> colorCount;
		for (int color : vertexColor) {
			colorCount[color]++;
		}
		std::cout << "Coloring summary:" << std::endl;
		for (const auto& [color, count] : colorCount) {
			std::cout << "  Color " << color << ": " << count << " vertices" << std::endl;
		}

		return true;
	}

	unsigned int gridSize(unsigned int totalSize, unsigned int blockSize)
	{
		int dim = (totalSize % blockSize != 0) ? (totalSize / blockSize + 1) : (totalSize / blockSize);
		return dim == 0 ? 1 : dim;
	}
}
