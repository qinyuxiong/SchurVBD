#pragma once
#include "../rendering/GlMesh.h"
#include "../rendering/GlShader.h"
#include <glm.hpp>

class Background
{
public:
	Background();
	~Background();

	void draw(const glm::vec3& color0, const glm::vec3& color1);

private:
	GlProgram* backgroundProgram;
	GlMesh* screenQuad;
};
