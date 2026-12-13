#include "GlFramebuffer.h"
#include <glad/glad.h>
#include <iostream>
#include "GlTexture.h"

void GlFramebuffer::create()
{
	glGenFramebuffers(1, &id);
}

void GlFramebuffer::release()
{
	glDeleteFramebuffers(1, &id);

	id = GL_INVALID_INDEX;
}

int GlFramebuffer::checkStatus()
{
	glBindFramebuffer(GL_FRAMEBUFFER, id);
	int status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE)
	{
		std::cerr << "Framebuffer is incomplete! status=0x" << std::hex << status << std::dec << std::endl;
	}
	return status;
}

unsigned int GlFramebuffer::current()
{
	GLint fbo;
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
	return fbo;
}

void GlFramebuffer::clearColor(float r, float g, float b, float a)
{
	glBindFramebuffer(GL_FRAMEBUFFER, id);
	glClearColor(r, g, b, a);
	glClear(GL_COLOR_BUFFER_BIT);
}

void GlFramebuffer::clearDepth(float depth)
{
	glBindFramebuffer(GL_FRAMEBUFFER, id);
	glClearDepth(depth);
	glClear(GL_DEPTH_BUFFER_BIT);
}

void GlFramebuffer::bind(unsigned int target)
{
	glBindFramebuffer(target, id);
}

void GlFramebuffer::unbind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void GlFramebuffer::setTexture2D(unsigned int attachment, const GlTexture* tex, int level)
{
	glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, tex->target, tex->id, level);
}

void GlFramebuffer::drawBuffers(int count, const unsigned int* buffers)
{
	glBindFramebuffer(GL_FRAMEBUFFER, id);
	glDrawBuffers(count, buffers);
}
