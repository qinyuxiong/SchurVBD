#pragma once
#include "GlTexture.h"
#include "GlObject.h"

class GlFramebuffer : GlObject
{
public:
	void create();
	void release();

	void bind(unsigned int target = 0x8CA9);
	void unbind();

	void clearColor(float r = 0.f, float g = 0.f, float b = 0.f, float a = 1.f);
	void clearDepth(float depth = 1.f);

	void setTexture2D(unsigned int attachment, const GlTexture* tex, int level = 0);

	void drawBuffers(int count, const unsigned int* buffers);

	int checkStatus();

public:
	static unsigned int current();

};
