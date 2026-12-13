#pragma once
#include "ISolver.h"
#include <string>

class ElasticBody;
class SchurVbdPrecomputationHandler;

class SchurVBD : public ISolver
{
public:
    SchurVBD();
    ~SchurVBD() override;

    bool initialize(const IRenderable* elasticBody, const Params& params, const std::vector<int>& fixedVertexList) override;

    float* getPosPtr() const override { return d_pos; }
    int getVertexCount() const { return mVertexCount; }

    void step();

    void setStarted(bool started) { isStarted = started; }

private:
    void prepareData();
    void taskSchedule();
    void initDeviceBuffer();
    void initLocalSchurComplement();

    const ElasticBody* pElasticBody = nullptr;
    Params mParams;
    int mVertexCount = 0;

    std::vector<std::vector<int>> colors;
    std::vector<float> perTetVolume;
    std::vector<float> dmInverse;
    std::vector<float> perVertexMass;
    std::vector<int> tet2vert;
    std::vector<std::vector<int>> vert2tet;
    std::vector<std::vector<int>> tasks;

    std::vector<int> fixedList;

    int frame = 0;
    bool isStarted = false;

    int* d_task = nullptr;
    int* d_taskOffset = nullptr;

    int* d_colors = nullptr;
    int* d_colorsOffset = nullptr;

    int* d_tet2vert = nullptr;

    int* d_vert2tet = nullptr;
    int* d_vert2tetOffset = nullptr;

    float* d_dmInverse = nullptr;
    float* d_tetVolume = nullptr;
    bool* d_isFixed = nullptr;
    float* d_vertMass = nullptr;

    float* d_pos = nullptr;
    float* d_predictedPos = nullptr;

    float* d_lastpos = nullptr;
    float* d_lastVelocities = nullptr;
    float* d_vertexSchur = nullptr;

    float* d_collisionResult = nullptr;

    SchurVbdPrecomputationHandler* pPrecomputation = nullptr;
};
