#pragma once
#include <glm.hpp>
#include <ext/quaternion_float.hpp>

class Camera
{
public:
	static Camera& getInstance();

	Camera(const Camera&) = delete;
	Camera& operator=(const Camera&) = delete;

	enum ProjectionType
	{
		Perspective,
		Orthogonal
	};

	void setWidth(int width) { mViewportWidth = width; }
	void setHeight(int height) { mViewportHeight = height; }

	int viewportWidth() const { return mViewportWidth; }
	int viewportHeight() const { return mViewportHeight; }

	glm::mat4 getViewMat() const;
	glm::mat4 getProjMat() const;

	void registerPoint(float x, float y);
	void rotateToPoint(float x, float y);
	glm::quat getQuaternion(float x1, float y1, float x2, float y2);
	glm::vec3 getPosition(float x, float y);
	void rotate(float dx, float dy);
	glm::quat getQuaternion(float yaw, float pitch) const;

	void getCoordSystem(glm::vec3& view, glm::vec3& up, glm::vec3& right) const;

	float unitScale() { return mUnitScale; }

	glm::vec3 getEyePos() const { return mEyePos; }
	void setEyePos(const glm::vec3& pos) { mEyePos = pos; }
	void move(const glm::vec3& delta);
	void zoom(float delta);

private:
	Camera();

	float mRegX = 0.5f;
	float mRegY = 0.5f;

	float mRotAngle = 0.0f;
	glm::vec3 mRotAxis = glm::vec3(0.0f, 1.0f, 0.0f);

	float mYaw = 0.0f;
	float mPitch = 0.0f;

	float mFocusDist;

	glm::vec3 mEyePos;
	glm::vec3 mTargetPos;

	float mFocusDistMax = 20.0f;
	float mFocusDistMin = 0.1f;

	float mSpeed = 2.0;
	float mZoomSpeed = 0.5f;

	float mNear = 0.01f;
	float mFar = 10.0f;
	float mFov = 0.0f;

	int mViewportWidth;
	int mViewportHeight;

	ProjectionType mProjectionType = Perspective;

	float mUnitScale = 1.0f;
};
