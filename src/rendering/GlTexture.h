#pragma once
#include "GlObject.h"
#include "glad/glad.h"

class GlTexture : GlObject
{
public:
	GlTexture();
	~GlTexture();

	void create();
	void resize(int w, int h, unsigned int nSamples);
	void release();

	unsigned int target = 0xFFFFFFFF;
	unsigned int id = 0xFFFFFFFF;

	unsigned int internalFormat;
	unsigned int format;
	unsigned int type;
	unsigned int minFilter = GL_LINEAR;
	unsigned int maxFilter = GL_LINEAR;

private:
	unsigned int samples;
};
