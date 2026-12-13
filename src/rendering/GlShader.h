#pragma once
#include "GlObject.h"
#include <string>
#include <glm.hpp>

class GlShader : public GlObject
{
public:
	bool createFromSource(unsigned int type, const std::string& src);
	void release();
};

class GlProgram : public GlObject
{
public:
	void create();
	void release();
	void attachShader(const GlShader& shader);
	bool link();

	void use();
	void setFloat(const char* name, float v);
	void setInt(const char* name, int v);
	void setVec2(const char* name, const glm::vec2& v);
	void setVec3(const char* name, const glm::vec3& v);
	void setMat4(const char* name, const glm::mat4& mat);
	void setMat3(const char* name, const glm::mat3& mat);

public:
	static GlProgram* createProgram(const std::string& vertPath, const std::string& fragPath, const std::string& geomPath);
};
