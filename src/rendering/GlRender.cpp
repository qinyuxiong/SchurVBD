#include "GlRender.h"
#include "../basic/StaticObject.h"
#include "glad/glad.h"
#include "glm.hpp"
#include <vector>
#include <iostream>

GlRender::GlRender()
{
}

GlRender::~GlRender()
{
	terminate();
}

void GlRender::initialize()
{
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_PROGRAM_POINT_SIZE);
	glDepthFunc(GL_LEQUAL);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

	createFramebuffer();

	objectProgram = GlProgram::createProgram("object.vert", "object.frag", "");
	if (!objectProgram)
	{
		printf("Failed to create object shader program\n");
	}
	else
	{
		printf("Object shader program created successfully (id=%u)\n", objectProgram->id);
	}

	postprocessProgram = GlProgram::createProgram("screen.vert", "postprocess.frag", "");
	if (!postprocessProgram)
	{
		printf("Failed to create postprocess shader program\n");
	}
	else
	{
		printf("Postprocess shader program created successfully (id=%u)\n", postprocessProgram->id);
	}

	fxaaProgram = GlProgram::createProgram("screen.vert", "fxaa.frag", "");
	if (!fxaaProgram)
	{
		printf("Failed to create FXAA shader program\n");
	}
	else
	{
		printf("FXAA shader program created successfully (id=%u)\n", fxaaProgram->id);
	}

	postprocessQuad = GlMesh::ScreenQuad();
}

void GlRender::createFramebuffer()
{
	glColorTex.target = GL_TEXTURE_2D;
	glColorTex.maxFilter = GL_LINEAR;
	glColorTex.minFilter = GL_LINEAR;
	glColorTex.format = GL_RGBA;
	glColorTex.internalFormat = GL_RGBA;
	glColorTex.type = GL_UNSIGNED_BYTE;
	glColorTex.create();
	glColorTex.resize(1, 1, 1);

	glDepthTex.target = GL_TEXTURE_2D;
	glDepthTex.internalFormat = GL_DEPTH_COMPONENT32;
	glDepthTex.format = GL_DEPTH_COMPONENT;
	glDepthTex.type = GL_FLOAT;
	glDepthTex.create();
	glDepthTex.resize(1, 1, 1);

	glIndexTex.target = GL_TEXTURE_2D;
	glIndexTex.internalFormat = GL_RGBA32I;
	glIndexTex.format = GL_RGBA_INTEGER;
	glIndexTex.type = GL_INT;
	glIndexTex.create();
	glIndexTex.resize(1, 1, 1);

	glFramebuffer.create();

	glFramebuffer.bind();
	glFramebuffer.setTexture2D(GL_DEPTH_ATTACHMENT, &glDepthTex);
	glFramebuffer.setTexture2D(GL_COLOR_ATTACHMENT0, &glColorTex);
	glFramebuffer.setTexture2D(GL_COLOR_ATTACHMENT1, &glIndexTex);

	const GLenum buffers[] = {
	GL_COLOR_ATTACHMENT0,
	GL_COLOR_ATTACHMENT1
	};
	glFramebuffer.drawBuffers(2, buffers);

	glFramebuffer.checkStatus();
	glFramebuffer.unbind();
}

void GlRender::resizeFramebuffer(int w, int h, int samples)
{
	glColorTex.resize(w, h, 1);
	glDepthTex.resize(w, h, 1);
	glIndexTex.resize(w, h, 1);
}

void GlRender::draw(const Camera& camera, const std::vector<IRenderable*>& renderables)
{
	renderParams.width = camera.viewportWidth();
	renderParams.height = camera.viewportHeight();
	renderParams.transforms.model = glm::mat4(1);
	renderParams.transforms.view = camera.getViewMat();
	renderParams.transforms.proj = camera.getProjMat();

	if (renderParams.width != lastFboWidth || renderParams.height != lastFboHeight)
	{
		resizeFramebuffer(renderParams.width, renderParams.height, 1);
		lastFboWidth = renderParams.width;
		lastFboHeight = renderParams.height;
	}

	glFramebuffer.bind(GL_FRAMEBUFFER);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glViewport(0, 0, renderParams.width, renderParams.height);

	{
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_BLEND);
		glDepthMask(GL_FALSE);
		background.draw(this->bgColor0, this->bgColor1);
		glDepthMask(GL_TRUE);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);
	}

	if (objectProgram && !renderables.empty())
	{
		objectProgram->use();

		GLuint viewLoc       = glGetUniformLocation(objectProgram->id, "view");
		GLuint projLoc       = glGetUniformLocation(objectProgram->id, "projection");
		GLuint modelLoc      = glGetUniformLocation(objectProgram->id, "model");
		GLuint baseColorLoc  = glGetUniformLocation(objectProgram->id, "baseColor");
		GLuint metallicLoc   = glGetUniformLocation(objectProgram->id, "metallic");
		GLuint roughnessLoc  = glGetUniformLocation(objectProgram->id, "roughness");

		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &camera.getViewMat()[0][0]);
		glUniformMatrix4fv(projLoc, 1, GL_FALSE, &camera.getProjMat()[0][0]);

		GLuint mainLightDirLoc   = glGetUniformLocation(objectProgram->id, "mainLightDirection");
		GLuint mainLightColLoc   = glGetUniformLocation(objectProgram->id, "mainLightColor");
		GLuint mainLightScaleLoc = glGetUniformLocation(objectProgram->id, "mainLightScale");

		GLuint camLightColLoc    = glGetUniformLocation(objectProgram->id, "cameraLightColor");
		GLuint camLightScaleLoc  = glGetUniformLocation(objectProgram->id, "cameraLightScale");

		GLuint ambColLoc   = glGetUniformLocation(objectProgram->id, "ambientColor");
		GLuint ambScaleLoc = glGetUniformLocation(objectProgram->id, "ambientScale");

		GLuint viewPosLoc = glGetUniformLocation(objectProgram->id, "viewPos");

		glm::vec3 lightDir = glm::normalize(lightSource.mainLightDirection);

		glUniform3f(mainLightDirLoc,   lightDir.x, lightDir.y, lightDir.z);
		glUniform3f(mainLightColLoc,   lightSource.mainLightColor.x, lightSource.mainLightColor.y, lightSource.mainLightColor.z);
		glUniform1f(mainLightScaleLoc, lightSource.mainLightScale);

		glUniform3f(camLightColLoc,   lightSource.cameraLightColor.x, lightSource.cameraLightColor.y, lightSource.cameraLightColor.z);
		glUniform1f(camLightScaleLoc, lightSource.cameraLightScale);

		glUniform3f(ambColLoc,   lightSource.ambientColor.x, lightSource.ambientColor.y, lightSource.ambientColor.z);
		glUniform1f(ambScaleLoc, lightSource.ambientScale);

		glm::vec3 eyePos = camera.getEyePos();
		glUniform3f(viewPosLoc, eyePos.x, eyePos.y, eyePos.z);

		int objIndex = 0;
		for (IRenderable* r : renderables)
		{
			if (!r)
				continue;

			r->updateTransform();
			glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &r->getTransform()[0][0]);

			if (objIndex == 0) {
				glUniform3f(baseColorLoc, 0.0f, 1.0f, 0.0f);
				glUniform1f(metallicLoc,  0.0f);
				glUniform1f(roughnessLoc, 0.3f);
			} else if (objIndex == 1) {
				glUniform3f(baseColorLoc, 1.0f, 0.0f, 0.0f);
				glUniform1f(metallicLoc,  0.0f);
				glUniform1f(roughnessLoc, 0.7f);
			} else if (objIndex == 2) {
				glUniform3f(baseColorLoc, 0.2f, 0.2f, 1.0f);
				glUniform1f(metallicLoc,  0.5f);
				glUniform1f(roughnessLoc, 0.3f);
			} else {
				glUniform3f(baseColorLoc, 1.0f, 1.0f, 0.0f);
				glUniform1f(metallicLoc,  0.0f);
				glUniform1f(roughnessLoc, 0.5f);
			}

			r->draw();
			objIndex++;
		}
	}

	glFramebuffer.unbind();
	glViewport(0, 0, renderParams.width, renderParams.height);
	glClear(GL_COLOR_BUFFER_BIT);

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);

	if (fxaaProgram)
	{
		fxaaProgram->use();
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, glColorTex.id);
		fxaaProgram->setInt("uScreenTexture", 0);
		fxaaProgram->setVec2("uInvTexSize", glm::vec2(
			1.0f / renderParams.width,
			1.0f / renderParams.height
		));
		fxaaProgram->setVec2("uFxaaParams", glm::vec2(
			0.125f,
			0.25f
		));
		postprocessQuad->draw();
	}
	else if (postprocessProgram)
	{
		postprocessProgram->use();
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, glColorTex.id);
		postprocessProgram->setInt("uScreenTexture", 0);
		postprocessQuad->draw();
	}

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
}

void GlRender::terminate()
{
	glFramebuffer.release();
	glColorTex.release();
	glDepthTex.release();
	glIndexTex.release();

	if (objectProgram)
	{
		objectProgram->release();
		delete objectProgram;
		objectProgram = nullptr;
	}

	if (postprocessProgram)
	{
		postprocessProgram->release();
		delete postprocessProgram;
		postprocessProgram = nullptr;
	}

	if (postprocessQuad)
	{
		postprocessQuad->release();
		delete postprocessQuad;
		postprocessQuad = nullptr;
	}

	if (fxaaProgram)
	{
		fxaaProgram->release();
		delete fxaaProgram;
		fxaaProgram = nullptr;
	}
}

void GlRender::setWindowSize(int w, int h)
{
	Camera::getInstance().setWidth(w);
	Camera::getInstance().setHeight(h);
}
