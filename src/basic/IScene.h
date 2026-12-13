#pragma once
#include <vector>

class IRenderable;

class IScene
{
public:
	virtual ~IScene() = default;

	virtual bool init() = 0;

	virtual void update(float dt) = 0;

	virtual const std::vector<IRenderable*>& getRenderables() const = 0;

	virtual void toggleSimulation() {}

	virtual bool isSimulationActive() const { return false; }
};
