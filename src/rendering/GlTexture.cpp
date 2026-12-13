#include "GlTexture.h"
#include <glad/glad.h>
#include <iostream>

GlTexture::GlTexture()
{
	this->target = GL_TEXTURE_2D_MULTISAMPLE;
}

GlTexture::~GlTexture()
{
}

void GlTexture::create()
{
	if (target != GL_TEXTURE_2D && target != GL_TEXTURE_2D_MULTISAMPLE) {
		std::cerr << "Failed to create texture, wrong target id: " << target << std::endl;
		return;
	}

	glGenTextures(1, &id);
}

void GlTexture::resize(int w, int h, unsigned int nSamples)
{
	this->samples = nSamples;

	glBindTexture(target, id);

	if (target == GL_TEXTURE_2D_MULTISAMPLE)
	{
		glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, samples, internalFormat, w, h, GL_TRUE);
	}
	else
	{
		glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, type, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, maxFilter);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
}

void GlTexture::release()
{
	glDeleteTextures(1, &id);
	id = GL_INVALID_INDEX;
}
