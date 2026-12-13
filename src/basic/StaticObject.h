#pragma once
#include "../rendering/GlMesh.h"
#include "IRenderable.h"
#include <glm.hpp>
#include <gtc/quaternion.hpp>
#include <memory>

class StaticObject : public IRenderable
{
public:
	StaticObject();
	~StaticObject();

	void setMesh(GlMesh* mesh);
	GlMesh* getMesh() const;

	void setPosition(const glm::vec3& position);
	void setRotation(const glm::quat& rotation);
	void setScale(const glm::vec3& scale);
	void setScale(float uniformScale);

	const glm::vec3& getPosition() const;
	const glm::quat& getRotation() const;
	const glm::vec3& getScale() const;

	void setTransform(const glm::mat4& transform);

	void updateTransform() override;
	glm::mat4 getTransform() const override;
	void draw() override;
	RenderableType getType() const override { return RenderableType::Static; }

	static StaticObject* createSphere(float radius = 1.0f, int sectors = 16, int stacks = 8);
	static StaticObject* createPlane(float scale = 10.0f);
	static StaticObject* createScreenQuad();
	static StaticObject* createCube(float size = 1.0f);
	static StaticObject* createCylinder(float radius = 1.0f, float height = 2.0f, int sectors = 16);

private:
	std::unique_ptr<GlMesh> mesh;
	glm::vec3 position;
	glm::quat rotation;
	glm::vec3 scale;
	glm::mat4 transform;
	bool transformDirty;
};
