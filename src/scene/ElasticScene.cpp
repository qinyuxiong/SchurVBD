#include "ElasticScene.h"
#include "../basic/StaticObject.h"
#include "../basic/ElasticBody.h"
#include "../solver/SchurVBD.h"
#include <iostream>

ElasticScene::~ElasticScene()
{
	for (IRenderable* r : renderables)
		delete r;

	if (pSolver)
	{
		delete pSolver;
		pSolver = nullptr;
	}

	renderables.clear();
}

bool ElasticScene::init()
{
	const glm::vec3 cylinderCenterRight(0.9f, -0.5f, 0.0f);
	const glm::vec3 cylinderCenterLeft(-0.9f, -0.5f, 0.0f);
	const float cylinderRadius = 0.3f;
	const float cylinderHeight = 2.0f;

	StaticObject* cylinder1 = StaticObject::createCylinder(cylinderRadius, cylinderHeight, 16);
	cylinder1->setPosition(cylinderCenterRight);
	renderables.push_back(cylinder1);

	StaticObject* cylinder2 = StaticObject::createCylinder(cylinderRadius, cylinderHeight, 16);
	cylinder2->setPosition(cylinderCenterLeft);
	renderables.push_back(cylinder2);

	ElasticBody* bar = new ElasticBody();
	if (bar->initializeFromMsh(std::string("resource/thin_plate.msh")))
	{
		renderables.push_back(bar);

		std::vector<int> fixed;

		ISolver::Params simuParam;
		simuParam.dt = 0.005f;
		simuParam.youngsModulus = 1000000.0f;
		simuParam.poissonsRatio = 0.4f;
		simuParam.gravity = glm::vec3(0.0f, -1.0f, 0.0f);
		simuParam.density = 1000.0f;
		simuParam.frictionCoeff = 0.0f;
		simuParam.collisionCoeff = 5000.0f;
		simuParam.colliders.push_back({ cylinderCenterRight, cylinderRadius, cylinderHeight * 0.5f });
		simuParam.colliders.push_back({ cylinderCenterLeft, cylinderRadius, cylinderHeight * 0.5f });

		pSolver = new SchurVBD();
		pSolver->initialize(bar, simuParam, fixed);

		bar->registerInterop();
	}

	return true;
}

void ElasticScene::update(float dt)
{
	for (IRenderable* r : renderables)
	{
		if (r->getType() == RenderableType::Elastic)
		{
			pSolver->step();

			ElasticBody* body = static_cast<ElasticBody*>(r);
			body->mapResources();
			body->stepSimulation(pSolver->getPosPtr());
			body->unmapResources();
		}
	}
}

void ElasticScene::toggleSimulation()
{
	m_isStarted = !m_isStarted;
	if (pSolver)
		static_cast<SchurVBD*>(pSolver)->setStarted(m_isStarted);
	std::cout << "[ElasticScene] Simulation " << (m_isStarted ? "started" : "stopped") << std::endl;
}

bool ElasticScene::isSimulationActive() const
{
	return m_isStarted;
}

const std::vector<IRenderable*>& ElasticScene::getRenderables() const
{
	return renderables;
}
