#pragma once
#include <glm.hpp>

class LightSource
{
public:
	glm::vec3 ambientColor = glm::vec3(0.05f);
	float     ambientScale = 10.0f;

	glm::vec3 mainLightDirection = glm::vec3(0.4f, 0.6f, -0.8f);
	glm::vec3 mainLightColor     = glm::vec3(1.0f);
	float     mainLightScale	 = 2.0f;

	glm::vec3 cameraLightColor = glm::vec3(0.1f);
	float     cameraLightScale = 0.0f;

	float defaultMetallic  = 0.0f;
	float defaultRoughness = 0.5f;

	void setMainDirection(const glm::vec3& dir) { mainLightDirection = glm::normalize(dir); }
	glm::vec3 getMainDirection() const { return glm::normalize(mainLightDirection); }
};
