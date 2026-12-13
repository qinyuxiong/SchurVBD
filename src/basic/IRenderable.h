#pragma once
#include <glm.hpp>

enum class RenderableType { Static, Elastic };

class IRenderable
{
public:
	virtual ~IRenderable() = default;

	virtual void updateTransform() = 0;
	virtual glm::mat4 getTransform() const = 0;
	virtual void draw() = 0;
	virtual RenderableType getType() const = 0;
};
