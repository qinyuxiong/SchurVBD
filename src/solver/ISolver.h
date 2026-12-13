#pragma once
#include "../mesh/TetMesh.h"
#include "../basic/IRenderable.h"
#include <glm.hpp>
#include <cstdint>
#include <vector>

struct CylinderCollider
{
	glm::vec3 center = glm::vec3(0.0f);
	float radius = 0.0f;
	float halfLength = 0.0f;
};

class ISolver
{
public:
	virtual ~ISolver() = default;

	struct Params
	{
		float dt = 0.016f;
		float youngsModulus = 1e5f;
		float poissonsRatio = 0.3f;
		glm::vec3 gravity = glm::vec3(0.0f, -9.8f, 0.0f);
		float density = 1000.0f;
		float frictionCoeff = 0.0f;
		float collisionCoeff = 0.0f;
		std::vector<CylinderCollider> colliders;
	};

	virtual bool initialize(const IRenderable* object, const Params& params, const std::vector<int>& fixedVertexList) = 0;

	virtual float* getPosPtr() const = 0;

	virtual void step() = 0;
};
