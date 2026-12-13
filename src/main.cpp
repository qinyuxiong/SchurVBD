#include "app/EvergreenWindow.h"
#include "scene/ElasticScene.h"

int main()
{
	EvergreenWindow window;
	window.initialize(1024, 1024);
	window.setScene(new ElasticScene());
	window.mainLoop();
	return 0;
}
