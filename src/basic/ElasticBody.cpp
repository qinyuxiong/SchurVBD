#include <glad/glad.h>
#include <cuda_gl_interop.h>
#include "ElasticBody.h"
#include "../mesh/TetMeshLoader.h"
#include <iostream>

ElasticBody::ElasticBody()
	: transform(1.0f)
{
}

ElasticBody::~ElasticBody()
{
	if (positionCudaRes)
	{
		cudaGraphicsUnregisterResource(positionCudaRes);
		positionCudaRes = nullptr;
	}
}

bool ElasticBody::initializeFromMsh(std::string& filePath)
{
	meshData = tet_mesh_loader::loadFromMSHFile(filePath);

	if (meshData.vertices.empty() || meshData.surfaceFaces.empty())
		return false;

	int numVertices = static_cast<int>(meshData.vertices.size());

	std::vector<float> positions(numVertices * 3);
	for (int i = 0; i < numVertices; i++)
	{
		positions[i * 3 + 0] = meshData.vertices[i].position.x;
		positions[i * 3 + 1] = meshData.vertices[i].position.y;
		positions[i * 3 + 2] = meshData.vertices[i].position.z;
	}

	std::vector<float> normals(numVertices * 3, 0.0f);

	std::vector<unsigned int> indices;
	indices.reserve(meshData.surfaceFaces.size() * 3);
	for (const auto& face : meshData.surfaceFaces)
	{
		indices.push_back(face.v[0]);
		indices.push_back(face.v[1]);
		indices.push_back(face.v[2]);
	}

	mesh.reset(GlMesh::FromData(positions, normals, indices, true));

	return true;
}

void ElasticBody::updateTransform()
{
}

glm::mat4 ElasticBody::getTransform() const
{
	return transform;
}

void ElasticBody::draw()
{
	if (mesh)
		mesh->draw();
}

void ElasticBody::stepSimulation(float* d_srcPos)
{
	int numVertices = static_cast<int>(meshData.vertices.size());
	syncPositionFromCuda(d_srcPos, numVertices);
}

void ElasticBody::registerInterop()
{
	if (!mesh)
	{
		std::cerr << "ElasticBody::registerInterop: mesh is null!" << std::endl;
		return;
	}

	unsigned int posVBO = mesh->getPositionVBO();

	cudaError_t err = cudaGraphicsGLRegisterBuffer(
		&positionCudaRes,
		posVBO,
		cudaGraphicsMapFlagsWriteDiscard);

	if (err != cudaSuccess)
	{
		std::cerr << "cudaGraphicsGLRegisterBuffer (position) failed: "
		          << cudaGetErrorString(err) << std::endl;
		positionCudaRes = nullptr;
	}
	else
	{
		printf("ElasticBody::registerInterop: registered VBO %u\n", posVBO);
	}
}

void ElasticBody::mapResources()
{
	if (positionCudaRes)
		cudaGraphicsMapResources(1, &positionCudaRes, 0);
}

void ElasticBody::unmapResources()
{
	if (positionCudaRes)
		cudaGraphicsUnmapResources(1, &positionCudaRes, 0);
}

void ElasticBody::syncPositionFromCuda(float* d_srcPos, int numVertices)
{
	if (!positionCudaRes || !d_srcPos)
	{
		std::cerr << "ElasticBody::syncPositionFromCuda: invalid resources!" << std::endl;
		return;
	}

	float* d_posVBO = nullptr;
	size_t size = 0;

	cudaError_t err = cudaGraphicsResourceGetMappedPointer(
		(void**)&d_posVBO, &size, positionCudaRes);

	if (err != cudaSuccess)
	{
		std::cerr << "cudaGraphicsResourceGetMappedPointer failed: "
		          << cudaGetErrorString(err) << std::endl;
		return;
	}

	size_t copySize = numVertices * 3 * sizeof(float);
	if (copySize > size)
	{
		std::cerr << "syncPositionFromCuda: size mismatch! copySize=" << copySize
		          << ", bufferSize=" << size << std::endl;
		return;
	}

	err = cudaMemcpy(d_posVBO, d_srcPos, copySize, cudaMemcpyDeviceToDevice);
	if (err != cudaSuccess)
	{
		std::cerr << "cudaMemcpy (DeviceToDevice) failed: "
		          << cudaGetErrorString(err) << std::endl;
	}
}

unsigned int ElasticBody::getPositionVBO() const
{
	return mesh ? mesh->getPositionVBO() : 0;
}
