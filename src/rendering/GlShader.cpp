#include "GlShader.h"
#include "glad/glad.h"
#include <sstream>
#include <iostream>
#include "GLFW/glfw3.h"
#include <vector>
#include "utils/utils.h"
#include "glm.hpp"

void GlProgram::create()
{
	id = glCreateProgram();
}

void GlProgram::release()
{
	glDeleteProgram(id);

	id = GL_INVALID_INDEX;
}

void GlProgram::attachShader(const GlShader& shader)
{
	glAttachShader(id, shader.id);
}

bool GlProgram::link()
{
	glLinkProgram(id);

	GLint success;
	GLchar infoLog[2048];
	glGetProgramiv(id, GL_LINK_STATUS, &success);
	if (!success) {
		glGetProgramInfoLog(id, 2048, NULL, infoLog);
		printf("Shader Program Linking Error:\n%s\n", infoLog);
		return false;
	}

	return true;
}

void GlProgram::use()
{
	glUseProgram(id);
}

void GlProgram::setFloat(const char* name, float v)
{
	GLuint location = glGetUniformLocation(id, name);
	glUniform1f(location, v);
}

void GlProgram::setInt(const char* name, int v)
{
	GLuint location = glGetUniformLocation(id, name);
	glUniform1i(location, v);
}

void GlProgram::setVec2(const char* name, const glm::vec2& v)
{
	GLuint location = glGetUniformLocation(id, name);
	glUniform2f(location, v.x, v.y);
}

void GlProgram::setVec3(const char* name, const glm::vec3& v)
{
	GLuint location = glGetUniformLocation(id, name);
	glUniform3f(location, v.x, v.y, v.z);
}

void GlProgram::setMat4(const char* name, const glm::mat4& mat)
{
	GLuint location = glGetUniformLocation(id, name);
	glUniformMatrix4fv(location, 1, GL_FALSE, &mat[0][0]);
}

void GlProgram::setMat3(const char* name, const glm::mat3& mat)
{
	GLuint location = glGetUniformLocation(id, name);
	glUniformMatrix3fv(location, 1, GL_FALSE, &mat[0][0]);
}

GlProgram* GlProgram::createProgram(const std::string& vertPath, const std::string& fragPath, const std::string& geomPath)
{
	GlProgram* program = new GlProgram;
	program->create();

	GlShader vshader;
	GlShader fshader;
	GlShader gshader;

	if (!vertPath.empty())
	{
		std::string vertSource = utils::readShaderFileToString(vertPath);
		if (!vertSource.empty()) {
			if (vshader.createFromSource(GL_VERTEX_SHADER, vertSource.c_str())) {
				program->attachShader(vshader);
			}
			else {
				printf("Failed to compile vertex shader: %s\n", vertPath.c_str());
			}
		}
	}

	if (!fragPath.empty())
	{
		std::string fragSource = utils::readShaderFileToString(fragPath);
		if (!fragSource.empty()) {
			if (fshader.createFromSource(GL_FRAGMENT_SHADER, fragSource.c_str())) {
				program->attachShader(fshader);
			}
			else {
				printf("Failed to compile fragment shader: %s\n", fragPath.c_str());
			}
		}
	}

	if (!geomPath.empty())
	{
		std::string geomSource = utils::readShaderFileToString(geomPath);
		if (!geomSource.empty()) {
			if (gshader.createFromSource(GL_GEOMETRY_SHADER, geomSource.c_str())) {
				program->attachShader(gshader);
			}
			else {
				printf("Failed to compile geometry shader: %s\n", geomPath.c_str());
			}
		}
	}

	if (!program->link())
	{
		delete program;
		printf("Failed to link shader program\n");
		return nullptr;
	}

	vshader.release();
	fshader.release();
	gshader.release();

	return program;
}

bool GlShader::createFromSource(unsigned int type, const std::string& src)
{
	const static char* path = "/";

	const char* source = src.c_str();
	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 1, &source, 0);
	glCompileShader(shader);

	GLint success;
	GLchar infoLog[2048];
	glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		glGetShaderInfoLog(shader, 2048, NULL, infoLog);
		printf("Shader Compiling Error:\n%s\n", infoLog);
		return false;
	}

	id = shader;

	return true;
}

void GlShader::release()
{
	if (0xFFFFFFFF == id)
		return;
	glDeleteShader(id);

	id = GL_INVALID_INDEX;
}
