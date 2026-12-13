#include "GlMesh.h"
#include "glad/glad.h"
#include <vector>
#include <cmath>

void GlMesh::create()
{
	glGenVertexArrays(1, &id);

	ibo.create(GL_ELEMENT_ARRAY_BUFFER, GL_STATIC_DRAW);
	vbo.create(GL_ARRAY_BUFFER, GL_STATIC_DRAW);
	nbo.create(GL_ARRAY_BUFFER, GL_STATIC_DRAW);

	glBindVertexArray(id);
	GlBuffer* pBuffer = &ibo;
	if (pBuffer == 0)
	{
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	}
	else
	{
		pBuffer->bind();
	}
	glBindVertexArray(0);

	glBindVertexArray(id);
	pBuffer = &vbo;
	if (pBuffer == 0)
	{
		glDisableVertexAttribArray(0);
	}
	else
	{
		pBuffer->bind();
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
		glVertexAttribDivisor(0, 0);
	}

	glDisableVertexAttribArray(1);

	glBindVertexArray(0);
}

void GlMesh::release()
{
	glBindVertexArray(0);

	vbo.release();
	ibo.release();
	nbo.release();

	glDeleteVertexArrays(1, &id);

	id = GL_INVALID_INDEX;
}

void GlMesh::draw(int instance)
{
	glBindVertexArray(id);

	if (instance > 0)
		glDrawElementsInstanced(GL_TRIANGLES, count, GL_UNSIGNED_INT, 0, instance);
	else
		glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, 0);

	glBindVertexArray(0);
}

GlMesh* GlMesh::Sphere(float radius, int sectorCount, int stackCount)
{
	std::vector<float> vertices;
	std::vector<float> normals;
	std::vector<float> texCoords;
	std::vector<int>   indices;

	float x, y, z, xy;
	float nx, ny, nz, lengthInv = 1.0f / radius;
	float s, t;

	const float PI = 3.14159265f;
	float sectorStep = 2 * PI / sectorCount;
	float stackStep = PI / stackCount;
	float sectorAngle, stackAngle;

	for (int i = 0; i <= stackCount; ++i)
	{
		stackAngle = PI / 2 - i * stackStep;
		xy = radius * cosf(stackAngle);
		z = radius * sinf(stackAngle);

		for (int j = 0; j <= sectorCount; ++j)
		{
			sectorAngle = j * sectorStep;

			x = xy * cosf(sectorAngle);
			y = xy * sinf(sectorAngle);
			vertices.push_back(x);
			vertices.push_back(y);
			vertices.push_back(z);

			nx = x * lengthInv;
			ny = y * lengthInv;
			nz = z * lengthInv;
			normals.push_back(nx);
			normals.push_back(ny);
			normals.push_back(nz);

			s = (float)j / sectorCount;
			t = (float)i / stackCount;
			texCoords.push_back(s);
			texCoords.push_back(t);
		}
	}

	int k1, k2;
	for (int i = 0; i < stackCount; ++i)
	{
		k1 = i * (sectorCount + 1);
		k2 = k1 + sectorCount + 1;

		for (int j = 0; j < sectorCount; ++j, ++k1, ++k2)
		{
			if (i != 0)
			{
				indices.push_back(k1);
				indices.push_back(k2);
				indices.push_back(k1 + 1);
			}

			if (i != (stackCount - 1))
			{
				indices.push_back(k1 + 1);
				indices.push_back(k2);
				indices.push_back(k2 + 1);
			}
		}
	}

	GlMesh* mesh = new GlMesh;
	mesh->create();
	mesh->vbo.load(vertices.data(), vertices.size() * sizeof(float));
	mesh->ibo.load(indices.data(), indices.size() * sizeof(unsigned int));
	mesh->count = indices.size();

	if (!normals.empty())
	{
		mesh->hasNormals = true;
		mesh->nbo.load(normals.data(), normals.size() * sizeof(float));

		glBindVertexArray(mesh->id);
		glEnableVertexAttribArray(1);
		mesh->nbo.bind();
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
		glVertexAttribDivisor(1, 0);
		glBindVertexArray(0);
	}

	return mesh;
}

GlMesh* GlMesh::ScreenQuad()
{
	std::vector<float> vertices = {
		-1, -1, 0,
		-1,  1, 0,
		 1, -1, 0,
		 1,  1, 0
	};

	std::vector<unsigned int> indices = {
		0, 2, 1,
		2, 3, 1
	};

	GlMesh* mesh = new GlMesh;
	mesh->create();
	mesh->vbo.load(vertices.data(), vertices.size() * sizeof(float));
	mesh->ibo.load(indices.data(), indices.size() * sizeof(unsigned int));
	mesh->count = indices.size();
	return mesh;
}

GlMesh* GlMesh::Plane(float scale)
{
	std::vector<float> vertices = {
		-scale, -0.0001f, -scale,
		-scale, -0.0001f,  scale,
		 scale, -0.0001f, -scale,
		 scale, -0.0001f,  scale,
	};

	std::vector<float> normals = {
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
	};

	std::vector<unsigned int> indices = {
		0, 1, 2,
		2, 1, 3
	};

	GlMesh* mesh = new GlMesh;
	mesh->create();
	mesh->vbo.load(vertices.data(), vertices.size() * sizeof(float));
	mesh->ibo.load(indices.data(), indices.size() * sizeof(unsigned int));
	mesh->count = indices.size();

	mesh->hasNormals = true;
	mesh->nbo.load(normals.data(), normals.size() * sizeof(float));
	glBindVertexArray(mesh->id);
	glEnableVertexAttribArray(1);
	mesh->nbo.bind();
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
	glVertexAttribDivisor(1, 0);
	glBindVertexArray(0);

	return mesh;
}

GlMesh* GlMesh::Cube(float size)
{
	float halfSize = size * 0.5f;
	float h = halfSize;

	std::vector<float> vertices = {
		-h, -h,  h,    h, -h,  h,    h,  h,  h,   -h,  h,  h,
		 h, -h, -h,   -h, -h, -h,   -h,  h, -h,    h,  h, -h,
		-h, -h, -h,   -h, -h,  h,   -h,  h,  h,   -h,  h, -h,
		 h, -h,  h,    h, -h, -h,    h,  h, -h,    h,  h,  h,
		-h,  h,  h,    h,  h,  h,    h,  h, -h,   -h,  h, -h,
		-h, -h, -h,    h, -h, -h,    h, -h,  h,   -h, -h,  h,
	};

	std::vector<float> normals = {
		0.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.0f,
		0.0f, 0.0f,-1.0f,   0.0f, 0.0f,-1.0f,   0.0f, 0.0f,-1.0f,   0.0f, 0.0f,-1.0f,
	   -1.0f, 0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,  -1.0f, 0.0f, 0.0f,
		1.0f, 0.0f, 0.0f,   1.0f, 0.0f, 0.0f,   1.0f, 0.0f, 0.0f,   1.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f,   0.0f, 1.0f, 0.0f,   0.0f, 1.0f, 0.0f,   0.0f, 1.0f, 0.0f,
		0.0f,-1.0f, 0.0f,   0.0f,-1.0f, 0.0f,   0.0f,-1.0f, 0.0f,   0.0f,-1.0f, 0.0f,
	};

	std::vector<unsigned int> indices = {
		0, 1, 2,   2, 3, 0,
		4, 5, 6,   6, 7, 4,
		8, 9,10,  10,11, 8,
	   12,13,14,  14,15,12,
	   16,17,18,  18,19,16,
	   20,21,22,  22,23,20,
	};

	GlMesh* mesh = new GlMesh;
	mesh->create();
	mesh->vbo.load(vertices.data(), vertices.size() * sizeof(float));
	mesh->ibo.load(indices.data(), indices.size() * sizeof(unsigned int));
	mesh->count = indices.size();

	mesh->hasNormals = true;
	mesh->nbo.load(normals.data(), normals.size() * sizeof(float));
	glBindVertexArray(mesh->id);
	glEnableVertexAttribArray(1);
	mesh->nbo.bind();
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
	glVertexAttribDivisor(1, 0);
	glBindVertexArray(0);

	return mesh;
}

GlMesh* GlMesh::Cylinder(float radius, float height, int sectors)
{
	const float halfH = height * 0.5f;
	const float sectorStep = 2.0f * 3.14159265f / sectors;

	std::vector<float> vertices;
	std::vector<float> normals;
	std::vector<unsigned int> indices;

	for (int i = 0; i <= sectors; ++i)
	{
		float angle = i * sectorStep;
		float cosA = cosf(angle);
		float sinA = sinf(angle);

		vertices.push_back(radius * cosA);
		vertices.push_back(radius * sinA);
		vertices.push_back(halfH);
		normals.push_back(cosA);
		normals.push_back(sinA);
		normals.push_back(0.0f);

		vertices.push_back(radius * cosA);
		vertices.push_back(radius * sinA);
		vertices.push_back(-halfH);
		normals.push_back(cosA);
		normals.push_back(sinA);
		normals.push_back(0.0f);
	}

	for (int i = 0; i < sectors; ++i)
	{
		int top_i = 2 * i;
		int bottom_i = 2 * i + 1;
		int top_next = 2 * (i + 1);
		int bottom_next = 2 * (i + 1) + 1;

		indices.push_back(top_i);
		indices.push_back(bottom_i);
		indices.push_back(top_next);

		indices.push_back(top_next);
		indices.push_back(bottom_i);
		indices.push_back(bottom_next);
	}

	int topCenter = (int)vertices.size() / 3;
	vertices.push_back(0.0f);
	vertices.push_back(0.0f);
	vertices.push_back(halfH);
	normals.push_back(0.0f);
	normals.push_back(0.0f);
	normals.push_back(1.0f);

	int topRimStart = (int)vertices.size() / 3;
	for (int i = 0; i < sectors; ++i)
	{
		float angle = i * sectorStep;
		vertices.push_back(radius * cosf(angle));
		vertices.push_back(radius * sinf(angle));
		vertices.push_back(halfH);
		normals.push_back(0.0f);
		normals.push_back(0.0f);
		normals.push_back(1.0f);
	}

	for (int i = 0; i < sectors; ++i)
	{
		int rim_i = topRimStart + i;
		int rim_next = topRimStart + (i + 1) % sectors;
		indices.push_back(topCenter);
		indices.push_back(rim_i);
		indices.push_back(rim_next);
	}

	int bottomCenter = (int)vertices.size() / 3;
	vertices.push_back(0.0f);
	vertices.push_back(0.0f);
	vertices.push_back(-halfH);
	normals.push_back(0.0f);
	normals.push_back(0.0f);
	normals.push_back(-1.0f);

	int bottomRimStart = (int)vertices.size() / 3;
	for (int i = 0; i < sectors; ++i)
	{
		float angle = i * sectorStep;
		vertices.push_back(radius * cosf(angle));
		vertices.push_back(radius * sinf(angle));
		vertices.push_back(-halfH);
		normals.push_back(0.0f);
		normals.push_back(0.0f);
		normals.push_back(-1.0f);
	}

	for (int i = 0; i < sectors; ++i)
	{
		int rim_i = bottomRimStart + i;
		int rim_next = bottomRimStart + (i + 1) % sectors;
		indices.push_back(bottomCenter);
		indices.push_back(rim_next);
		indices.push_back(rim_i);
	}

	GlMesh* mesh = new GlMesh;
	mesh->create();
	mesh->vbo.load(vertices.data(), vertices.size() * sizeof(float));
	mesh->ibo.load(indices.data(), indices.size() * sizeof(unsigned int));
	mesh->count = (int)indices.size();

	mesh->hasNormals = true;
	mesh->nbo.load(normals.data(), normals.size() * sizeof(float));
	glBindVertexArray(mesh->id);
	glEnableVertexAttribArray(1);
	mesh->nbo.bind();
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
	glVertexAttribDivisor(1, 0);
	glBindVertexArray(0);

	return mesh;
}

GlMesh* GlMesh::FromData(
	const std::vector<float>& positions,
	const std::vector<float>& normals,
	const std::vector<unsigned int>& indices,
	bool elasticDynamic)
{
	GlMesh* mesh = new GlMesh;
	glGenVertexArrays(1, &mesh->id);

	GLenum vboUsage = elasticDynamic ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW;

	mesh->ibo.create(GL_ELEMENT_ARRAY_BUFFER, GL_STATIC_DRAW);
	mesh->vbo.create(GL_ARRAY_BUFFER, vboUsage);
	mesh->nbo.create(GL_ARRAY_BUFFER, vboUsage);

	mesh->vbo.load(const_cast<float*>(positions.data()), positions.size() * sizeof(float));
	mesh->ibo.load(const_cast<unsigned int*>(indices.data()), indices.size() * sizeof(unsigned int));
	mesh->count = indices.size();

	glBindVertexArray(mesh->id);
	mesh->ibo.bind();
	mesh->vbo.bind();
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
	glVertexAttribDivisor(0, 0);

	if (!normals.empty())
	{
		mesh->hasNormals = true;
		mesh->nbo.load(const_cast<float*>(normals.data()), normals.size() * sizeof(float));
		mesh->nbo.bind();
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, (void*)0);
		glVertexAttribDivisor(1, 0);
	}
	else
	{
		glDisableVertexAttribArray(1);
	}

	glBindVertexArray(0);

	return mesh;
}
