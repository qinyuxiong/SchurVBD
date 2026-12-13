#pragma once
#include "GlTexture.h"
#include "GlFramebuffer.h"
#include "GlRenderParams.h"
#include "../basic/Background.h"
#include "../basic/Camera.h"
#include "../basic/IRenderable.h"
#include "GlShader.h"
#include "../basic/LightSource.h"
#include <memory>
#include <vector>

class GlRender
{
public:
	GlRender();
	~GlRender();

	void initialize();

	void draw();

	void terminate();

	void setWindowSize(int w, int h);

	void draw(const Camera& camera, const std::vector<IRenderable*>& renderables = std::vector<IRenderable*>());

private:
	void createFramebuffer();
	void resizeFramebuffer(int w, int h, int samples);

private:
	GlTexture			glColorTex;
	GlTexture			glDepthTex;
	GlTexture			glIndexTex;
	GlFramebuffer		glFramebuffer;

	Background background;

	glm::vec3 bgColor0 = glm::vec3(1.0f);
	glm::vec3 bgColor1 = glm::vec3(1.0f);

	GlProgram* objectProgram = nullptr;
	GlProgram* postprocessProgram = nullptr;
	GlProgram* fxaaProgram = nullptr;
	GlMesh* postprocessQuad = nullptr;

	LightSource lightSource;

	GlRenderParams renderParams;

	int lastFboWidth = 0;
	int lastFboHeight = 0;
};
