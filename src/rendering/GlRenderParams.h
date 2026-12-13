#pragma once
#include <glm.hpp>

struct GlRenderParams
{
	struct Transform {
		glm::mat4 model = glm::mat4{ 1.f };
		glm::mat4 view  = glm::mat4{ 1.f };
		glm::mat4 proj  = glm::mat4{ 1.f };
	} transforms;

	struct Light
	{
		glm::vec3	ambientColor = glm::vec3(0.05f);
		float		ambientScale = 3.f;

		glm::vec3	mainLightColor = glm::vec3(1.f);
		float		mainLightScale = 5.f;
		glm::vec3	mainLightDirection = glm::vec3(0.4f, 0.6f, -0.8f);
		float		mainLightShadow = 1.f;

		glm::vec3	cameraLightColor = glm::vec3(0.1f);
		float		cameraLightScale = 1.f;
	} light;

	int width = 0;
	int height = 0;

	int index = -1;

	int mode = 0;

};
