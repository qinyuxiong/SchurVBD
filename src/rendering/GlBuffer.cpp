#include "GlBuffer.h"
#include "glad/glad.h"

void GlBuffer::create()
{
	glGenBuffers(1, &id);
}

void GlBuffer::create(int target, int usage)
{
	glGenBuffers(1, &id);
	this->target = target;
	this->usage = usage;
}

void GlBuffer::release()
{
	glDeleteBuffers(1, &id);

	id = GL_INVALID_INDEX;
}

void GlBuffer::bind()
{
	glBindBuffer(target, id);
}

void GlBuffer::unbind()
{
	glBindBuffer(target, 0);
}

void GlBuffer::allocate(int size)
{
	if (size == this->size)
		return;

	this->size = size;
	glBindBuffer(target, id);
	glBufferData(target, size, 0, usage);
	glBindBuffer(target, 0);
}

void GlBuffer::load(void* data, int size, int offset)
{
	if ((size + offset) > this->size)
		allocate(size + offset);

	glBindBuffer(target, id);
	glBufferSubData(target, offset, size, data);
	glBindBuffer(target, 0);
}
