#include "Camera.h"
#include <ext/matrix_transform.hpp>
#include <ext/matrix_clip_space.hpp>
#include <ext/quaternion_common.hpp>
#include <ext/quaternion_trigonometric.hpp>
#include <gtc/quaternion.hpp>
#include <algorithm>

Camera& Camera::getInstance()
{
	static Camera instance;
	return instance;
}

Camera::Camera()
	: mViewportWidth(1024)
	, mViewportHeight(1024)
{
	mFocusDist = 5.0f;
	mEyePos = glm::vec3(0.0f, 2.0f, 5.0f);
	mFov = 1.047f;

	mFar = 100.0f;
}

void Camera::registerPoint(float x, float y)
{
	mRegX = float(x) / float(mViewportWidth);
	mRegY = float(mViewportHeight - y) / float(mViewportHeight);
}

void Camera::rotateToPoint(float x, float y)
{
	float tx = float(x) / float(mViewportWidth);
	float ty = float(mViewportHeight - y) / float(mViewportHeight);

	float dx = tx - mRegX;
	float dy = ty - mRegY;
	rotate(mSpeed * dx, -mSpeed * dy);

	registerPoint(x, y);
}

void Camera::rotate(float dx, float dy)
{
	float newYaw = mYaw + dx;
	float newPitch = mPitch + dy;

	glm::quat oldQuat = getQuaternion(mYaw, mPitch);
	glm::quat oldQuatInv = glm::inverse(oldQuat);
	glm::vec3 curViewdir = oldQuatInv * glm::vec3(0, 0, -1);
	glm::vec3 eyeCenter = mEyePos + mFocusDist * curViewdir;

	glm::quat newQuat = getQuaternion(newYaw, newPitch);
	glm::quat newQuatInv = glm::inverse(newQuat);

	glm::vec3 newViewdir = newQuatInv * glm::vec3(0, 0, -1);

	mEyePos = eyeCenter - mFocusDist * newViewdir;

	mYaw = newYaw;
	mPitch = newPitch;
}

glm::quat Camera::getQuaternion(float x1, float y1, float x2, float y2)
{
	if ((x1 == x2) && (y1 == y2)) {
		return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
	}
	glm::vec3 pos1 = getPosition(x1, y1);
	glm::vec3 pos2 = getPosition(x2, y2);
	glm::vec3 rotaxis = glm::cross(pos1, pos2);
	rotaxis = glm::normalize(rotaxis);
	float rotangle = 2 * sqrt((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1));
	return glm::angleAxis(rotangle, rotaxis);
}

glm::quat Camera::getQuaternion(float yaw, float pitch) const
{
	glm::quat pitchQuat = glm::angleAxis(pitch, glm::vec3(1.0f, 0.0f, 0.0f));
	glm::quat yawQuat = glm::angleAxis(yaw, glm::vec3(0.0f, 1.0f, 0.0f));
	glm::quat oldQuat = yawQuat * pitchQuat;

	return oldQuat;
}

glm::vec3 Camera::getPosition(float x, float y)
{
	float r = x * x + y * y;
	float t = 0.5f * 1 * 1;
	if (r < t) {
		glm::vec3 result(x, y, sqrt(2.0f * t - r));
		result = glm::normalize(result);
		return result;
	}
	else {
		glm::vec3 result(x, y, t / sqrt(r));
		result = glm::normalize(result);
		return result;
	}
}

glm::mat4 Camera::getViewMat() const
{
	glm::vec3 upDir;
	glm::vec3 viewDir;
	glm::vec3 rightDir;

	getCoordSystem(viewDir, upDir, rightDir);
	glm::vec3 targetPos = mEyePos + mFocusDist * viewDir;

	return glm::lookAt(mEyePos * mUnitScale, targetPos * mUnitScale, upDir);
}

void Camera::getCoordSystem(glm::vec3& view, glm::vec3& up, glm::vec3& right) const
{
	glm::quat q = getQuaternion(mYaw, mPitch);
	glm::quat qInv = glm::inverse(q);

	view = qInv * glm::vec3(0, 0, -1);
	up = qInv * glm::vec3(0, 1, 0);
	right = glm::cross(view, up);
}

glm::mat4 Camera::getProjMat() const
{
	float aspect = std::max(float(mViewportWidth), 1.0f) / std::max(float(mViewportHeight), 1.0f);

	glm::mat4 projection;

	if (mProjectionType == Perspective)
	{
		projection = glm::perspective(mFov, aspect, mNear * mUnitScale, mFar * mUnitScale);
	}
	else
	{
		float half_depth = glm::length(mEyePos - mTargetPos) * mUnitScale;
		projection = glm::ortho(-half_depth * aspect, half_depth * aspect, -half_depth, half_depth, -5.0f * half_depth, 5.0f * half_depth);
	}

	return projection;
}

void Camera::move(const glm::vec3& delta)
{
	mEyePos = mEyePos + delta;
}

void Camera::zoom(float delta)
{
	float newFocusDist = mFocusDist - delta * mZoomSpeed;
	newFocusDist = std::clamp(newFocusDist, mFocusDistMin, mFocusDistMax);

	glm::quat q = getQuaternion(mYaw, mPitch);
	glm::quat qInv = glm::inverse(q);
	glm::vec3 viewDir = qInv * glm::vec3(0, 0, -1);

	mEyePos = mEyePos + (newFocusDist - mFocusDist) * viewDir;
	mFocusDist = newFocusDist;
}
