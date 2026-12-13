#include "EvergreenWindow.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

static void glfw_error_callback(int error, const char* description)
{
	fprintf(stderr, "Glfw Error %d: %s\n", error, description);
}

EvergreenWindow::EvergreenWindow(int argc, char** argv)
{
}

EvergreenWindow::~EvergreenWindow()
{
	delete scene;
	scene = nullptr;

	delete render;
	render = nullptr;

	glfwDestroyWindow(pWindow);
	pWindow = nullptr;
	glfwTerminate();
}

void EvergreenWindow::initialize(int width, int height)
{
	strWindowTitle = std::string("Evergreen") + std::string("_V1.0");

	glfwSetErrorCallback(glfw_error_callback);
	if (!glfwInit())
	{
		std::cerr << "Failed to initialize GLFW" << std::endl;
		return;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 4);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	pWindow = glfwCreateWindow(width, height, strWindowTitle.c_str(), NULL, NULL);
	if (pWindow == NULL)
	{
		std::cerr << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return;
	}

	glfwMakeContextCurrent(pWindow);
	glfwSwapInterval(1);
	glfwSetWindowUserPointer(pWindow, this);

	std::cout << "GLFW initialized successfully!" << std::endl;
	std::cout << "OpenGL context created!" << std::endl;

	initCallbacks();

	if (!gladLoadGL()) {
		std::cout << "Failed to load GLAD!" << std::endl;
		exit(-1);
	}

	render = new GlRender();
	render->initialize();

	setWindowSize(width, height);

	Camera& camera = Camera::getInstance();
	camera.registerPoint(0, 0);
}

void EvergreenWindow::setScene(IScene* s)
{
	scene = s;
	if (scene)
		scene->init();
}

void EvergreenWindow::mainLoop()
{
	lastFrameTime = glfwGetTime();

	while (!glfwWindowShouldClose(pWindow))
	{
		double currentTime = glfwGetTime();
		float deltaTime = static_cast<float>(currentTime - lastFrameTime);
		lastFrameTime = currentTime;

		glfwPollEvents();
		updateCamera(deltaTime);

		if (scene)
			scene->update(deltaTime);

		if (scene)
			render->draw(Camera::getInstance(), scene->getRenderables());
		else
			render->draw(Camera::getInstance());

		glfwSwapBuffers(pWindow);
	}

	render->terminate();
}

void EvergreenWindow::setWindowSize(int width, int height)
{
	render->setWindowSize(width, height);
}

void EvergreenWindow::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	EvergreenWindow* app = static_cast<EvergreenWindow*>(glfwGetWindowUserPointer(window));
	if (!app) return;

	if (button == GLFW_MOUSE_BUTTON_LEFT)
	{
		if (action == GLFW_PRESS)
		{
			app->leftMousePressed = true;
			glfwGetCursorPos(window, &app->lastMouseX, &app->lastMouseY);
			app->currentMouseX = app->lastMouseX;
			app->currentMouseY = app->lastMouseY;
		}
		else if (action == GLFW_RELEASE)
		{
			app->leftMousePressed = false;
		}
	}
}

void EvergreenWindow::keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	EvergreenWindow* app = static_cast<EvergreenWindow*>(glfwGetWindowUserPointer(window));
	if (!app) return;

	if (key >= 0 && key < 1024)
	{
		if (action == GLFW_PRESS)
			app->keys[key] = true;
		else if (action == GLFW_RELEASE)
			app->keys[key] = false;
	}

	if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
	{
		if (app->scene)
			app->scene->toggleSimulation();
	}
}

void EvergreenWindow::reshapeCallback(GLFWwindow* window, int w, int h)
{
	EvergreenWindow* app = static_cast<EvergreenWindow*>(glfwGetWindowUserPointer(window));
	if (app)
		app->setWindowSize(w, h);
}

void EvergreenWindow::cursorPosCallback(GLFWwindow* window, double x, double y)
{
	EvergreenWindow* app = static_cast<EvergreenWindow*>(glfwGetWindowUserPointer(window));
	if (!app) return;
	app->currentMouseX = x;
	app->currentMouseY = y;
}

void EvergreenWindow::cursorEnterCallback(GLFWwindow* window, int entered)
{
}

void EvergreenWindow::scrollCallback(GLFWwindow* window, double offsetX, double OffsetY)
{
	EvergreenWindow* app = static_cast<EvergreenWindow*>(glfwGetWindowUserPointer(window));
	if (!app) return;
	Camera::getInstance().zoom(static_cast<float>(OffsetY));
}

void EvergreenWindow::initCallbacks()
{
	mouseButtonFunc = EvergreenWindow::mouseButtonCallback;
	keyboardFunc = EvergreenWindow::keyboardCallback;
	reshapeFunc = EvergreenWindow::reshapeCallback;
	cursorPosFunc = EvergreenWindow::cursorPosCallback;
	cursorEnterFunc = EvergreenWindow::cursorEnterCallback;
	scrollFunc = EvergreenWindow::scrollCallback;

	glfwSetMouseButtonCallback(pWindow, mouseButtonFunc);
	glfwSetKeyCallback(pWindow, keyboardFunc);
	glfwSetFramebufferSizeCallback(pWindow, reshapeFunc);
	glfwSetCursorPosCallback(pWindow, cursorPosFunc);
	glfwSetCursorEnterCallback(pWindow, cursorEnterFunc);
	glfwSetScrollCallback(pWindow, scrollFunc);
}

void EvergreenWindow::updateCamera(float deltaTime)
{
	Camera& camera = Camera::getInstance();

	float moveSpeed = 1.0f * deltaTime;

	glm::vec3 view, up, right;
	camera.getCoordSystem(view, up, right);

	glm::vec3 moveDelta(0.0f, 0.0f, 0.0f);

	if (keys[GLFW_KEY_W])
		moveDelta = moveDelta + view * moveSpeed;
	if (keys[GLFW_KEY_S])
		moveDelta = moveDelta - view * moveSpeed;
	if (keys[GLFW_KEY_A])
		moveDelta = moveDelta - right * moveSpeed;
	if (keys[GLFW_KEY_D])
		moveDelta = moveDelta + right * moveSpeed;

	if (glm::length(moveDelta) > 0.0f)
		camera.move(moveDelta);

	if (leftMousePressed)
	{
		double dx = currentMouseX - lastMouseX;
		double dy = currentMouseY - lastMouseY;

		float sensitivity = 0.002f;
		float yaw = static_cast<float>(-dx) * sensitivity;
		float pitch = static_cast<float>(-dy) * sensitivity;

		camera.rotate(yaw, pitch);

		lastMouseX = currentMouseX;
		lastMouseY = currentMouseY;
	}
}
