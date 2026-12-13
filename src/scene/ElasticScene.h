#pragma once
#include "../basic/IScene.h"
#include "../basic/IRenderable.h"
#include "../solver/ISolver.h"
#include <vector>

class TetMeshData;

class ElasticScene : public IScene
{
public:
	~ElasticScene() override;

	bool init() override;
	void update(float dt) override;
	const std::vector<IRenderable*>& getRenderables() const override;
	void toggleSimulation() override;
	bool isSimulationActive() const override;

private:
	std::vector<IRenderable*> renderables;
	ISolver* pSolver = nullptr;
	bool m_isStarted = false;
};
