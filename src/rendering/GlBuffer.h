#pragma once
#include "GlObject.h"

class GlBuffer : GlObject
{
public:
	void create(int target, int usage);
	void release();

	void bind();
	void unbind();

	void allocate(int size);
	void load(void* data, int size, int offset = 0);

	void bindBufferBase(int idx);

	unsigned int getId() const { return id; }

private:
	void create();

protected:
	int target = -1;
	int usage = -1;
	int size = -1;
};
