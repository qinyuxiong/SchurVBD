#pragma once

class SchurVbdPrecomputationHandler
{
public:
    SchurVbdPrecomputationHandler();
    ~SchurVbdPrecomputationHandler();

    void precomputation(int pointSize, int tetCnt, float dt,
        float mu,
        const int* tet2vert_gpu, const float* dmInverse_gpu, const float* volume_gpu,
        const float* mass_gpu,
        float* vertexSchur_gpu);

private:
    int buildV2vCsrGpu(int pointSize, int tetCnt, const int* tet2vert_gpu);
    void clearBuffers();

    int* v2vOffset_gpu = nullptr;
    int* v2vIndices_gpu = nullptr;
    float* diagHessian_gpu = nullptr;
    float* edgeHessian_gpu = nullptr;
};
