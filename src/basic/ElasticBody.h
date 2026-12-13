#pragma once
#include "IRenderable.h"
#include "../mesh/TetMesh.h"
#include "../rendering/GlMesh.h"
#include <glm.hpp>
#include <memory>
#include <string>
#include <cuda_runtime.h>

class ElasticBody : public IRenderable
{
public:
	ElasticBody();
	~ElasticBody();

	bool initializeFromMsh(std::string& filePath);

	void updateTransform() override;
	glm::mat4 getTransform() const override;
	void draw() override;
	RenderableType getType() const override { return RenderableType::Elastic; }

	const TetMeshData& getMeshData() const { return meshData; };

	void stepSimulation(float* d_srcPos);

	void registerInterop();

	void mapResources();

	void unmapResources();

	void syncPositionFromCuda(float* d_srcPos, int numVertices);

	unsigned int getPositionVBO() const;

private:
	std::unique_ptr<GlMesh> mesh;

	TetMeshData meshData;

	glm::mat4 transform;

	cudaGraphicsResource* positionCudaRes = nullptr;
};
