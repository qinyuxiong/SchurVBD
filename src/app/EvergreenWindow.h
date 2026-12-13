#pragma once
#include <string>
#include "rendering/GlRender.h"
#include "../basic/IScene.h"

struct GLFWwindow;

class EvergreenWindow
{
public:
	EvergreenWindow(int argc = 0, char** argv = NULL);
	~EvergreenWindow();

	void initialize(int width, int height);
	void mainLoop();
	void setWindowSize(int width, int height);

	void setScene(IScene* scene);

private:
	static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
	static void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
	static void reshapeCallback(GLFWwindow* window, int w, int h);
	static void cursorPosCallback(GLFWwindow* window, double x, double y);
	static void cursorEnterCallback(GLFWwindow* window, int entered);
	static void scrollCallback(GLFWwindow* window, double offsetX, double OffsetY);

	void(*mouseButtonFunc)(GLFWwindow* window, int button, int action, int mods);
	void(*keyboardFunc)(GLFWwindow* window, int key, int scancode, int action, int mods);
	void(*reshapeFunc)(GLFWwindow* window, int w, int h);
	void(*cursorPosFunc)(GLFWwindow* window, double x, double y);
	void(*cursorEnterFunc)(GLFWwindow* window, int entered);
	void(*scrollFunc)(GLFWwindow* window, double offsetX, double OffsetY);

	void initCallbacks();
	void updateCamera(float deltaTime);

	std::string strWindowTitle;
	GLFWwindow* pWindow = nullptr;
	GlRender* render = nullptr;
	IScene* scene = nullptr;

	bool keys[1024] = { false };
	bool leftMousePressed = false;
	double lastMouseX = 0.0;
	double lastMouseY = 0.0;
	double currentMouseX = 0.0;
	double currentMouseY = 0.0;
	double lastFrameTime = 0.0;
};
