#include "Background.h"
#include "glad/glad.h"

Background::Background()
{
	screenQuad = GlMesh::ScreenQuad();
	backgroundProgram = GlProgram::createProgram(
		"screen.vert",
		"background.frag",
		""
	);
}

Background::~Background()
{
	screenQuad->release();
	delete screenQuad;
	backgroundProgram->release();
	delete backgroundProgram;
}

void Background::draw(const glm::vec3& color0, const glm::vec3& color1)
{
	backgroundProgram->use();
	backgroundProgram->setVec3("uColor0", color0);
	backgroundProgram->setVec3("uColor1", color1);
	screenQuad->draw();
}
