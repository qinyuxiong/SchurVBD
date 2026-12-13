#include "SchurVBD.h"
#include "../basic/ElasticBody.h"
#include <iostream>
#include "../utils/utils.h"
#include "../math/math.h"
#include <cuda_runtime.h>
#include <device_launch_parameters.h>
#include "../utils/SchurVBD_Precomputation_Handler.h"
#include <fstream>

struct VertexCollisionForceHessian {
    float force[3];
    float hessian[9];

    __device__ void addForce(float fx, float fy, float fz) {
        atomicAdd(&force[0], fx);
        atomicAdd(&force[1], fy);
        atomicAdd(&force[2], fz);
    }

    __device__ void addHessian(
        float h00, float h01, float h02,
        float h10, float h11, float h12,
        float h20, float h21, float h22)
    {
        atomicAdd(&hessian[0], h00);
        atomicAdd(&hessian[1], h01);
        atomicAdd(&hessian[2], h02);
        atomicAdd(&hessian[3], h10);
        atomicAdd(&hessian[4], h11);
        atomicAdd(&hessian[5], h12);
        atomicAdd(&hessian[6], h20);
        atomicAdd(&hessian[7], h21);
        atomicAdd(&hessian[8], h22);
    }
};

static __global__ void CollisionWithCyclinder(
    int pointSize, float* pos_gpu, float* lastpos_gpu,
    glm::vec3 cylinderCenter, float cylinderLengthZ, float cylinderRadius,
    float dt, float collisionStiffness, float firctionCoeff, float* collisionResult)
{
    int pointIdx = threadIdx.x + (blockIdx.x * blockDim.x);
    if (pointIdx >= pointSize) return;

    glm::vec3 surfacePos(pos_gpu[pointIdx * 3 + 0], pos_gpu[pointIdx * 3 + 1], pos_gpu[pointIdx * 3 + 2]);

    glm::vec3 posA(cylinderCenter.x, cylinderCenter.y, cylinderCenter.z - cylinderLengthZ);
    glm::vec3 posB(cylinderCenter.x, cylinderCenter.y, cylinderCenter.z + cylinderLengthZ);
    glm::vec3 AB = posB - posA;
    float lengthAB = glm::length(AB);

    glm::vec3 axisDir = AB / lengthAB;

    glm::vec3 AP = surfacePos - posA;
    float lengthAP = glm::length(AP);
    float projectedLength = glm::dot(AP, axisDir);

    glm::vec3 collisionDir(0, 0, 0);
    float distance = 0.0f;
    float d = 1e5f;
    float d_hat = 0.005f;

    if (projectedLength > 0 && projectedLength < lengthAB)
    {
        glm::vec3 projectedPoint = posA + axisDir * projectedLength;
        glm::vec3 temp = surfacePos - projectedPoint;
        distance = glm::length(temp);

        d = distance - cylinderRadius;

        if (d < d_hat && distance > 1e-3f)
        {
            collisionDir = temp / distance;
        }
    }

    if (d < d_hat)
    {

        float f_mag = 0.0f;
        float h_mag = 0.0f;

        float d_safe = 0.0010f;

        if (d >= d_safe) {
            float d_minus_dhat = d - d_hat;
            float ln_d_ratio = logf(d / d_hat);
            float d_inv = 1.0f / d;
            float d_minus_dhat_over_d = d_minus_dhat * d_inv;

            float b_prime = -d_minus_dhat * (2.0f * ln_d_ratio + d_minus_dhat_over_d);
            float b_double_prime = -(
                2.0f * ln_d_ratio +
                4.0f * d_minus_dhat_over_d -
                (d_minus_dhat_over_d * d_minus_dhat_over_d)
                );

            f_mag = -collisionStiffness * b_prime;
            h_mag = collisionStiffness * b_double_prime;
        }
        else {
            float d_calc = d_safe;
            float d_minus_dhat = d_calc - d_hat;
            float ln_d_ratio = logf(d_calc / d_hat);
            float d_inv = 1.0f / d_calc;
            float d_minus_dhat_over_d = d_minus_dhat * d_inv;

            float b_prime = -d_minus_dhat * (2.0f * ln_d_ratio + d_minus_dhat_over_d);
            float b_double_prime = -(
                2.0f * ln_d_ratio +
                4.0f * d_minus_dhat_over_d -
                (d_minus_dhat_over_d * d_minus_dhat_over_d)
                );

            float f_safe = -collisionStiffness * b_prime;
            float h_safe = collisionStiffness * b_double_prime;

            f_mag = f_safe + h_safe * (d_safe - d);
            h_mag = h_safe;
        }

        glm::vec3 f_total = f_mag * collisionDir;
        math::EgMat3 H_total;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                H_total(i, j) = h_mag * collisionDir[i] * collisionDir[j];
            }
        }

        VertexCollisionForceHessian* result = reinterpret_cast<VertexCollisionForceHessian*>(collisionResult);

        result[pointIdx].addForce(f_total.x, f_total.y, f_total.z);
        result[pointIdx].addHessian(
            H_total(0, 0), H_total(0, 1), H_total(0, 2),
            H_total(1, 0), H_total(1, 1), H_total(1, 2),
            H_total(2, 0), H_total(2, 1), H_total(2, 2));
    }
}

static __global__ void InitialPosPrediction(bool* isFixed, int frame, int pointSize, float dt, float* pos, float* predictedPos,
    float* lastPos, glm::vec3 gravity, float* lastVelocities)
{
    int pointIdx = threadIdx.x + (blockIdx.x * blockDim.x);
    if (pointIdx >= pointSize)
        return;

    glm::vec3 x_t_minus1(
        lastPos[pointIdx * 3 + 0],
        lastPos[pointIdx * 3 + 1],
        lastPos[pointIdx * 3 + 2]
    );

    glm::vec3 x_t(
        pos[pointIdx * 3 + 0],
        pos[pointIdx * 3 + 1],
        pos[pointIdx * 3 + 2]
    );

    glm::vec3 v_t = (x_t - x_t_minus1) / dt;

    glm::vec3 v_tminus_1(
        lastVelocities[pointIdx * 3],
        lastVelocities[pointIdx * 3 + 1],
        lastVelocities[pointIdx * 3 + 2]
    );

    glm::vec3 acc_t = (v_t - v_tminus_1) / dt;

    glm::vec3 externalAccDir = math::safeNormalize(gravity);
    float acc_ext_t = glm::dot(acc_t, externalAccDir);

    float acc = 1.0f;
    if (acc_ext_t > glm::length(gravity))
    {
        acc = 1.0f;
    }
    else if (acc_ext_t < 0.00001f)
    {
        acc = 0.0f;
    }
    else
    {
        acc = acc_ext_t / glm::length(gravity);
    }
    glm::vec3 acc_hat = acc * gravity;

    lastPos[pointIdx * 3 + 0] = pos[pointIdx * 3 + 0];
    lastPos[pointIdx * 3 + 1] = pos[pointIdx * 3 + 1];
    lastPos[pointIdx * 3 + 2] = pos[pointIdx * 3 + 2];

    if (!isFixed[pointIdx])
    {
        predictedPos[pointIdx * 3 + 0] = pos[pointIdx * 3 + 0] + dt * v_t.x + dt * dt * gravity.x;
        predictedPos[pointIdx * 3 + 1] = pos[pointIdx * 3 + 1] + dt * v_t.y + dt * dt * gravity.y;
        predictedPos[pointIdx * 3 + 2] = pos[pointIdx * 3 + 2] + dt * v_t.z + dt * dt * gravity.z;

        pos[pointIdx * 3 + 0] = pos[pointIdx * 3 + 0] + dt * v_t.x + dt * dt * acc_hat.x;
        pos[pointIdx * 3 + 1] = pos[pointIdx * 3 + 1] + dt * v_t.y + dt * dt * acc_hat.y;
        pos[pointIdx * 3 + 2] = pos[pointIdx * 3 + 2] + dt * v_t.z + dt * dt * acc_hat.z;

        lastVelocities[pointIdx * 3] = v_t.x;
        lastVelocities[pointIdx * 3 + 1] = v_t.y;
        lastVelocities[pointIdx * 3 + 2] = v_t.z;
    }
    else
    {
        predictedPos[pointIdx * 3 + 0] = pos[pointIdx * 3 + 0];
        predictedPos[pointIdx * 3 + 1] = pos[pointIdx * 3 + 1];
        predictedPos[pointIdx * 3 + 2] = pos[pointIdx * 3 + 2];
    }
}

static __device__ void GetInvaraint_g3(math::EgMat3& deformationGradient, float* result)
{
    glm::vec3 f0 = deformationGradient.col(0);
    glm::vec3 f1 = deformationGradient.col(1);
    glm::vec3 f2 = deformationGradient.col(2);

    glm::vec3 temp1 = glm::cross(f1, f2);
    glm::vec3 temp2 = glm::cross(f2, f0);
    glm::vec3 temp3 = glm::cross(f0, f1);

    result[0] = temp1[0];
    result[1] = temp1[1];
    result[2] = temp1[2];

    result[3] = temp2[0];
    result[4] = temp2[1];
    result[5] = temp2[2];

    result[6] = temp3[0];
    result[7] = temp3[1];
    result[8] = temp3[2];
}

__device__ void ApplyHatOperator(glm::vec3& param, math::EgMat3& result)
{
    result[0][0] = 0;
    result[0][1] = -param[2];
    result[0][2] = param[1];

    result[1][0] = param[2];
    result[1][1] = 0;
    result[1][2] = -param[0];

    result[2][0] = -param[1];
    result[2][1] = param[0];
    result[2][2] = 0;
}

__device__ void GetInvaraint_H3(math::EgMat3& deformationGradient, float(&result)[9][9])
{
    math::EgMat3 f0Hat;
    glm::vec3 temp = deformationGradient.col(0);
    ApplyHatOperator(temp, f0Hat);

    math::EgMat3 f1Hat;
    temp = deformationGradient.col(1);
    ApplyHatOperator(temp, f1Hat);

    math::EgMat3 f2Hat;
    temp = deformationGradient.col(2);
    ApplyHatOperator(temp, f2Hat);

    result[0][3] = -1 * f2Hat[0][0];
    result[0][4] = -1 * f2Hat[0][1];
    result[0][5] = -1 * f2Hat[0][2];
    result[1][3] = -1 * f2Hat[1][0];
    result[1][4] = -1 * f2Hat[1][1];
    result[1][5] = -1 * f2Hat[1][2];
    result[2][3] = -1 * f2Hat[2][0];
    result[2][4] = -1 * f2Hat[2][1];
    result[2][5] = -1 * f2Hat[2][2];

    result[0][6] = f1Hat[0][0];
    result[0][7] = f1Hat[0][1];
    result[0][8] = f1Hat[0][2];
    result[1][6] = f1Hat[1][0];
    result[1][7] = f1Hat[1][1];
    result[1][8] = f1Hat[1][2];
    result[2][6] = f1Hat[2][0];
    result[2][7] = f1Hat[2][1];
    result[2][8] = f1Hat[2][2];

    result[3][0] = f2Hat[0][0];
    result[3][1] = f2Hat[0][1];
    result[3][2] = f2Hat[0][2];
    result[4][0] = f2Hat[1][0];
    result[4][1] = f2Hat[1][1];
    result[4][2] = f2Hat[1][2];
    result[5][0] = f2Hat[2][0];
    result[5][1] = f2Hat[2][1];
    result[5][2] = f2Hat[2][2];

    result[3][6] = -1 * f0Hat[0][0];
    result[3][7] = -1 * f0Hat[0][1];
    result[3][8] = -1 * f0Hat[0][2];
    result[4][6] = -1 * f0Hat[1][0];
    result[4][7] = -1 * f0Hat[1][1];
    result[4][8] = -1 * f0Hat[1][2];
    result[5][6] = -1 * f0Hat[2][0];
    result[5][7] = -1 * f0Hat[2][1];
    result[5][8] = -1 * f0Hat[2][2];

    result[6][0] = -1 * f1Hat[0][0];
    result[6][1] = -1 * f1Hat[0][1];
    result[6][2] = -1 * f1Hat[0][2];
    result[7][0] = -1 * f1Hat[1][0];
    result[7][1] = -1 * f1Hat[1][1];
    result[7][2] = -1 * f1Hat[1][2];
    result[8][0] = -1 * f1Hat[2][0];
    result[8][1] = -1 * f1Hat[2][1];
    result[8][2] = -1 * f1Hat[2][2];

    result[6][3] = f0Hat[0][0];
    result[6][4] = f0Hat[0][1];
    result[6][5] = f0Hat[0][2];
    result[7][3] = f0Hat[1][0];
    result[7][4] = f0Hat[1][1];
    result[7][5] = f0Hat[1][2];
    result[8][3] = f0Hat[2][0];
    result[8][4] = f0Hat[2][1];
    result[8][5] = f0Hat[2][2];
}

__device__ void GetSNHFlattenPPPF(math::EgMat3& deformationGradient, float mu, float lambda, float(&result)[9][9])
{
    for (int i = 0; i < 9; i++)
    {
        for (int j = 0; j < 9; j++)
        {
            result[i][j] = 0.5f * mu * 2 * (i == j ? 1 : 0);
        }
    }

    float g3[9];
    for (int i = 0; i < 9; i++)
    {
        g3[i] = 0;
    }
    GetInvaraint_g3(deformationGradient, g3);
    for (int i = 0; i < 9; i++)
    {
        for (int j = 0; j < 9; j++)
        {
            result[i][j] += lambda * g3[i] * g3[j];
        }
    }

    float H3[9][9];
    for (int i = 0; i < 9; i++)
    {
        for (int j = 0; j < 9; j++)
        {
            H3[i][j] = 0;
        }
    }
    GetInvaraint_H3(deformationGradient, H3);

    for (int i = 0; i < 9; i++)
    {
        for (int j = 0; j < 9; j++)
        {
            result[i][j] += (-mu + lambda * deformationGradient.determinant() - lambda) * H3[i][j];
        }
    }
}

static __device__ void GetSNHStress(math::EgMat3& deformationGradient, float mu, float lambda, math::EgMat3& result)
{
    result += mu * 0.5f * 2 * deformationGradient;

    glm::vec3 f0 = deformationGradient.col(0);
    glm::vec3 f1 = deformationGradient.col(1);
    glm::vec3 f2 = deformationGradient.col(2);

    glm::vec3 col1 = glm::cross(f1, f2);
    glm::vec3 col2 = glm::cross(f2, f0);
    glm::vec3 col3 = glm::cross(f0, f1);
    math::EgMat3 temp(col1[0], col2[0], col3[0], col1[1], col2[1], col3[1], col1[2], col2[2], col3[2]);

    result += (-mu + lambda * deformationGradient.determinant() - lambda) * temp;
}

static __global__ void LocalDescent(int pointsInSameColor, int iterCnt, int colorIdx, int frame,
    int* colors, int* colorsOffset,
    int* task, int* taskOffset,
    bool* isFixed, float mu, float lambda, float dt,
    float* pos, float* predictedPos, float* dmInverse,
    int* vert2tet, int* vert2tetOffset,
    int* tet2vert,
    float* tetVolume, float* vertMass,
    float* vertexSchur,
    float* collisionResult)
{
    int pointColorOffset = blockIdx.x;
    if (pointColorOffset >= pointsInSameColor)
        return;

    int colorIdxStart = colorsOffset[colorIdx * 2];
    int vertexId = colors[colorIdxStart + pointColorOffset];

    if (isFixed[vertexId])
        return;

    static const int ROWS[3][3] = {
            {0, 3, 6},
            {1, 4, 7},
            {2, 5, 8}
    };

    float mass = vertMass[vertexId];

    __shared__ float force[48];
    __shared__ float hessian[144];

    force[threadIdx.x * 3 + 0] = 0.0f;
    force[threadIdx.x * 3 + 1] = 0.0f;
    force[threadIdx.x * 3 + 2] = 0.0f;

    for (int j = 0; j < 9; j++)
        hessian[threadIdx.x * 9 + j] = 0.0f;

    int taskOffsetStart = taskOffset[vertexId * 2];

    glm::vec3 pepx(
        0, 0, 0
    );
    math::EgMat3 p2epx2(
        0, 0, 0,
        0, 0, 0,
        0, 0, 0
    );

    int tetCnt = task[taskOffsetStart + 1];
    int loopCnt = (tetCnt - 1) / 16 + 1;

    for (int i = 0; i < loopCnt; i++)
    {
        int tetId = task[taskOffsetStart + 2 + threadIdx.x * 2 + 0 + i * 32];
        int vertOffset = task[taskOffsetStart + 2 + threadIdx.x * 2 + 1 + i * 32];

        if (tetId != -1)
        {
            int vertexId0 = tet2vert[tetId * 4 + 0];
            int vertexId1 = tet2vert[tetId * 4 + 1];
            int vertexId2 = tet2vert[tetId * 4 + 2];
            int vertexId3 = tet2vert[tetId * 4 + 3];

            float vert0x = pos[vertexId0 * 3 + 0];
            float vert0y = pos[vertexId0 * 3 + 1];
            float vert0z = pos[vertexId0 * 3 + 2];

            float vert1x = pos[vertexId1 * 3 + 0];
            float vert1y = pos[vertexId1 * 3 + 1];
            float vert1z = pos[vertexId1 * 3 + 2];

            float vert2x = pos[vertexId2 * 3 + 0];
            float vert2y = pos[vertexId2 * 3 + 1];
            float vert2z = pos[vertexId2 * 3 + 2];

            float vert3x = pos[vertexId3 * 3 + 0];
            float vert3y = pos[vertexId3 * 3 + 1];
            float vert3z = pos[vertexId3 * 3 + 2];

            math::EgMat3 DmInverse(
                dmInverse[tetId * 9 + 0], dmInverse[tetId * 9 + 1], dmInverse[tetId * 9 + 2],
                dmInverse[tetId * 9 + 3], dmInverse[tetId * 9 + 4], dmInverse[tetId * 9 + 5],
                dmInverse[tetId * 9 + 6], dmInverse[tetId * 9 + 7], dmInverse[tetId * 9 + 8]
            );

            glm::vec3 v0(vert0x, vert0y, vert0z);
            glm::vec3 v1(vert1x, vert1y, vert1z);
            glm::vec3 v2(vert2x, vert2y, vert2z);
            glm::vec3 v3(vert3x, vert3y, vert3z);

            glm::vec3 v1_v0 = v1 - v0;
            glm::vec3 v2_v0 = v2 - v0;
            glm::vec3 v3_v0 = v3 - v0;

            math::EgMat3 Ds(
                v1_v0[0], v2_v0[0], v3_v0[0],
                v1_v0[1], v2_v0[1], v3_v0[1],
                v1_v0[2], v2_v0[2], v3_v0[2]);

            math::EgMat3 DeformationGradient = Ds * DmInverse;

            math::EgMat3 P(0, 0, 0, 0, 0, 0, 0, 0, 0);
            GetSNHStress(DeformationGradient, mu, lambda, P);

            float volume = tetVolume[tetId];

            math::EgMat3 forceMat = -1.0f * volume * P * DmInverse.transpose();
            glm::vec3 forceVec[4];
            forceVec[0] = -1.0f * (forceMat.col(0) + forceMat.col(1) + forceMat.col(2));
            forceVec[1] = forceMat.col(0);
            forceVec[2] = forceMat.col(1);
            forceVec[3] = forceMat.col(2);

            pepx += forceVec[vertOffset];

            float flattenedPPPF[9][9] = { 0 };
            GetSNHFlattenPPPF(DeformationGradient, mu, lambda, flattenedPPPF);

            float m = DmInverse[0][0];
            float n = DmInverse[0][1];
            float o = DmInverse[0][2];
            float p = DmInverse[1][0];
            float q = DmInverse[1][1];
            float r = DmInverse[1][2];
            float s = DmInverse[2][0];
            float t = DmInverse[2][1];
            float u_coef = DmInverse[2][2];

            float t1 = -m - p - s;
            float t2 = -n - q - t;
            float t3 = -o - r - u_coef;

            float all_vals[4][3] = {
                {t1, t2, t3},
                {m, n, o},
                {p, q, r},
                {s, t, u_coef}
            };

            float* vals = all_vals[vertOffset];

            for (int u = 0; u < 3; u++) {
                for (int v = 0; v < 3; v++) {
                    int r0_u = ROWS[u][0];
                    int r1_u = ROWS[u][1];
                    int r2_u = ROWS[u][2];

                    int r0_v = ROWS[v][0];
                    int r1_v = ROWS[v][1];
                    int r2_v = ROWS[v][2];

                    float C00 = flattenedPPPF[r0_u][r0_v];
                    float C01 = flattenedPPPF[r0_u][r1_v];
                    float C02 = flattenedPPPF[r0_u][r2_v];
                    float C10 = flattenedPPPF[r1_u][r0_v];
                    float C11 = flattenedPPPF[r1_u][r1_v];
                    float C12 = flattenedPPPF[r1_u][r2_v];
                    float C20 = flattenedPPPF[r2_u][r0_v];
                    float C21 = flattenedPPPF[r2_u][r1_v];
                    float C22 = flattenedPPPF[r2_u][r2_v];

                    float val =
                        vals[0] * (C00 * vals[0] + C01 * vals[1] + C02 * vals[2]) +
                        vals[1] * (C10 * vals[0] + C11 * vals[1] + C12 * vals[2]) +
                        vals[2] * (C20 * vals[0] + C21 * vals[1] + C22 * vals[2]);

                    p2epx2[u][v] += volume * val;
                }
            }
        }
    }

    force[threadIdx.x * 3 + 0] = pepx.x;
    force[threadIdx.x * 3 + 1] = pepx.y;
    force[threadIdx.x * 3 + 2] = pepx.z;

    hessian[threadIdx.x * 9 + 0] = p2epx2[0][0];
    hessian[threadIdx.x * 9 + 1] = p2epx2[0][1];
    hessian[threadIdx.x * 9 + 2] = p2epx2[0][2];

    hessian[threadIdx.x * 9 + 3] = p2epx2[1][0];
    hessian[threadIdx.x * 9 + 4] = p2epx2[1][1];
    hessian[threadIdx.x * 9 + 5] = p2epx2[1][2];

    hessian[threadIdx.x * 9 + 6] = p2epx2[2][0];
    hessian[threadIdx.x * 9 + 7] = p2epx2[2][1];
    hessian[threadIdx.x * 9 + 8] = p2epx2[2][2];

    if (threadIdx.x == 0)
    {
        glm::vec3 totalForce(0, 0, 0);
        math::EgMat3 totalHessian(0, 0, 0, 0, 0, 0, 0, 0, 0);
        for (int i = 0; i < 16; i++)
        {
            totalForce.x += force[i * 3 + 0];
            totalForce.y += force[i * 3 + 1];
            totalForce.z += force[i * 3 + 2];

            totalHessian[0][0] += hessian[i * 9 + 0];
            totalHessian[0][1] += hessian[i * 9 + 1];
            totalHessian[0][2] += hessian[i * 9 + 2];

            totalHessian[1][0] += hessian[i * 9 + 3];
            totalHessian[1][1] += hessian[i * 9 + 4];
            totalHessian[1][2] += hessian[i * 9 + 5];

            totalHessian[2][0] += hessian[i * 9 + 6];
            totalHessian[2][1] += hessian[i * 9 + 7];
            totalHessian[2][2] += hessian[i * 9 + 8];
        }

        float iniertialX = predictedPos[vertexId * 3 + 0];
        float iniertialY = predictedPos[vertexId * 3 + 1];
        float iniertialZ = predictedPos[vertexId * 3 + 2];

        float curX = pos[vertexId * 3 + 0];
        float curY = pos[vertexId * 3 + 1];
        float curZ = pos[vertexId * 3 + 2];

        totalForce.x += -1 * (mass / (dt * dt) * (curX - iniertialX));
        totalForce.y += -1 * (mass / (dt * dt) * (curY - iniertialY));
        totalForce.z += -1 * (mass / (dt * dt) * (curZ - iniertialZ));

        totalHessian[0][0] += mass / (dt * dt);
        totalHessian[1][1] += mass / (dt * dt);
        totalHessian[2][2] += mass / (dt * dt);

        bool hasCollided = false;
        VertexCollisionForceHessian* result = reinterpret_cast<VertexCollisionForceHessian*>(collisionResult);
        for (int i = 0; i < 3; i++)
        {
            totalForce[i] += result[vertexId].force[i];
            if (abs(result[vertexId].force[i]) > 0.0f)
            {
                hasCollided = true;
            }
        }
        for (int i = 0; i < 3; i++)
        {
            for (int j = 0; j < 3; j++)
            {
                totalHessian(i, j) += result[vertexId].hessian[i * 3 + j];
            }
        }

        math::EgMat3 schur_inverse(
            vertexSchur[vertexId * 9 + 0], vertexSchur[vertexId * 9 + 1], vertexSchur[vertexId * 9 + 2],
            vertexSchur[vertexId * 9 + 3], vertexSchur[vertexId * 9 + 4], vertexSchur[vertexId * 9 + 5],
            vertexSchur[vertexId * 9 + 6], vertexSchur[vertexId * 9 + 7], vertexSchur[vertexId * 9 + 8]
        );

        glm::vec3 dL = totalHessian.inverse() * totalForce;
        glm::vec3 dS = schur_inverse * totalForce;
        float dot_grad = glm::dot(dS, totalForce);
        float gamma_safe = dot_grad / (glm::dot(dS, (totalHessian * dS)) + 1e-9f);

        constexpr float kEpsilonD = static_cast<float>(SCHUR_EPSILON_D);

        glm::vec3 deltaPos = gamma_safe * gamma_safe / (gamma_safe * gamma_safe + kEpsilonD * kEpsilonD) * gamma_safe * dS + dL;

        if (hasCollided)
            deltaPos = dL;

        pos[vertexId * 3 + 0] = curX + deltaPos[0];
        pos[vertexId * 3 + 1] = curY + deltaPos[1];
        pos[vertexId * 3 + 2] = curZ + deltaPos[2];
    }
}

SchurVBD::SchurVBD()
{
}

SchurVBD::~SchurVBD()
{
    cudaFree(d_task);
    d_task = NULL;

    cudaFree(d_taskOffset);
    d_taskOffset = NULL;

    cudaFree(d_colors);
    d_colors = NULL;

    cudaFree(d_colorsOffset);
    d_colorsOffset = NULL;

    cudaFree(d_tet2vert);
    d_tet2vert = NULL;

    cudaFree(d_vert2tet);
    d_vert2tet = NULL;

    cudaFree(d_vert2tetOffset);
    d_vert2tetOffset = NULL;

    cudaFree(d_tetVolume);
    d_tetVolume = NULL;

    cudaFree(d_isFixed);
    d_isFixed = NULL;

    cudaFree(d_vertMass);
    d_vertMass = NULL;

    cudaFree(d_dmInverse);
    d_dmInverse = NULL;

    cudaFree(d_pos);
    d_pos = NULL;

    cudaFree(d_predictedPos);
    d_predictedPos = NULL;

    cudaFree(d_lastpos);
    d_lastpos = NULL;

    cudaFree(d_lastVelocities);
    d_lastVelocities = NULL;

    cudaFree(d_vertexSchur);
    d_vertexSchur = NULL;

    cudaFree(d_collisionResult);
    d_collisionResult = NULL;

    delete pPrecomputation;
    pPrecomputation = nullptr;
}

bool SchurVBD::initialize(const IRenderable* elasticBody, const Params& params, const std::vector<int>& fixedVertexList)
{
    pElasticBody = dynamic_cast<const ElasticBody*>(elasticBody);

    if (!pElasticBody)
    {
        std::cout << "SchurVBD: invalid ElasticBody!" << std::endl;
        return false;
    }

    mParams = params;
    fixedList = fixedVertexList;

    utils::buildColorGroups(pElasticBody->getMeshData(), colors);

    prepareData();

    taskSchedule();

    initDeviceBuffer();

    pPrecomputation = new SchurVbdPrecomputationHandler();
    initLocalSchurComplement();

    std::cout << "SchurVBD solver initialized" << std::endl;
    return true;
}

void SchurVBD::step()
{
    if (!isStarted)
        return;

    frame += 1;

    const TetMeshData& meshData = pElasticBody->getMeshData();

    int pointSize = meshData.vertices.size();

    if (pointSize <= 0)
    {
        return;
    }

    float mu = utils::getMaterialParameterMu(mParams.youngsModulus, mParams.poissonsRatio);
    float lambda = utils::getMaterialParameterLambda(mParams.youngsModulus, mParams.poissonsRatio);

    int blockDim = utils::gridSize(pointSize, 32);
    InitialPosPrediction << <blockDim, 32 >> > (d_isFixed, frame, pointSize, mParams.dt, d_pos, d_predictedPos, d_lastpos, mParams.gravity, d_lastVelocities);

    int maxIterCnt = 50;

    for (int iterCnt = 0; iterCnt < maxIterCnt; iterCnt++)
    {
        cudaMemset(d_collisionResult, 0, pointSize * sizeof(VertexCollisionForceHessian));
        blockDim = utils::gridSize(pointSize, 64);
        for (const CylinderCollider& collider : mParams.colliders)
        {
            CollisionWithCyclinder << <blockDim, 64 >> > (pointSize, d_pos, d_lastpos,
                collider.center, collider.halfLength, collider.radius,
                mParams.dt, mParams.collisionCoeff, mParams.frictionCoeff, d_collisionResult);
        }

        for (int i = 0; i < colors.size(); i++)
        {
            int pointsInSameColor = colors[i].size();
            LocalDescent << <pointsInSameColor, 16 >> > (pointsInSameColor, iterCnt, i, frame,
                d_colors, d_colorsOffset,
                d_task, d_taskOffset,
                d_isFixed, mu, lambda, mParams.dt,
                d_pos, d_predictedPos, d_dmInverse,
                d_vert2tet, d_vert2tetOffset,
                d_tet2vert,
                d_tetVolume, d_vertMass,
                d_vertexSchur,
                d_collisionResult);
        }
    }
}

void SchurVBD::prepareData()
{
    if (!pElasticBody)
    {
        std::cout << "invalid ElasticBody !" << std::endl;
        return;
    }

    const TetMeshData& meshData = pElasticBody->getMeshData();

    int tetSize = meshData.tetrahedra.size();
    int pointSize = meshData.vertices.size();

    perTetVolume.resize(tetSize);
    perVertexMass.resize(pointSize);
    vert2tet.resize(pointSize);

    for (int i = 0; i < tetSize; i++)
    {
        auto& tet = meshData.tetrahedra[i];

        glm::vec3 v0 = meshData.vertices[tet.v[0]].position;
        glm::vec3 v1 = meshData.vertices[tet.v[1]].position;
        glm::vec3 v2 = meshData.vertices[tet.v[2]].position;
        glm::vec3 v3 = meshData.vertices[tet.v[3]].position;

        glm::vec3 v1_v0 = v1 - v0;
        glm::vec3 v2_v0 = v2 - v0;
        glm::vec3 v3_v0 = v3 - v0;

        math::EgMat3 Dm(
            v1_v0[0], v2_v0[0], v3_v0[0],
            v1_v0[1], v2_v0[1], v3_v0[1],
            v1_v0[2], v2_v0[2], v3_v0[2]);

        perTetVolume[i] = Dm.determinant() / 6.0f;

        math::EgMat3 inversedMat = Dm.inverse();

        dmInverse.push_back(inversedMat[0][0]);
        dmInverse.push_back(inversedMat[0][1]);
        dmInverse.push_back(inversedMat[0][2]);

        dmInverse.push_back(inversedMat[1][0]);
        dmInverse.push_back(inversedMat[1][1]);
        dmInverse.push_back(inversedMat[1][2]);

        dmInverse.push_back(inversedMat[2][0]);
        dmInverse.push_back(inversedMat[2][1]);
        dmInverse.push_back(inversedMat[2][2]);

        float vertexMass = perTetVolume[i] * mParams.density / 4.0;

        perVertexMass[tet.v[0]] += vertexMass;
        perVertexMass[tet.v[1]] += vertexMass;
        perVertexMass[tet.v[2]] += vertexMass;
        perVertexMass[tet.v[3]] += vertexMass;

        tet2vert.push_back(tet.v[0]);
        tet2vert.push_back(tet.v[1]);
        tet2vert.push_back(tet.v[2]);
        tet2vert.push_back(tet.v[3]);

        vert2tet[tet.v[0]].push_back(i);
        vert2tet[tet.v[1]].push_back(i);
        vert2tet[tet.v[2]].push_back(i);
        vert2tet[tet.v[3]].push_back(i);
    }
}

void SchurVBD::taskSchedule()
{
    if (!pElasticBody)
    {
        std::cout << "invalid ElasticBody !" << std::endl;
        return;
    }

    const TetMeshData& meshData = pElasticBody->getMeshData();

    int pointSize = meshData.vertices.size();

    std::vector<int> intData;
    std::vector<int> dataOffset;

    tasks.resize(pointSize);
    for (int i = 0; i < pointSize; i++)
    {
        tasks[i].push_back(i);

        int tetCnt = vert2tet[i].size();
        tasks[i].push_back(tetCnt);

        for (int j = 0; j < vert2tet[i].size(); j++)
        {
            int tetId = vert2tet[i][j];
            tasks[i].push_back(tetId);

            for (int k = 0; k < 4; k++)
            {
                if (i == tet2vert[tetId * 4 + k])
                {
                    tasks[i].push_back(k);
                    break;
                }
            }
        }

        int padding = (16 - (tetCnt % 16)) % 16;
        for (int j = 0; j < padding; j++)
        {
            tasks[i].push_back(-1);
            tasks[i].push_back(-1);
        }

        assert(tasks[i][0] == i);
        assert(tasks[i][1] == tetCnt);
        assert((tasks[i].size() - 2) % 32 == 0);
        for (int j = 2 + tetCnt * 2; j < tasks[i].size(); j++)
            assert(tasks[i][j] == -1);
    }
}

void SchurVBD::initDeviceBuffer()
{
    const TetMeshData& meshData = pElasticBody->getMeshData();
    int pointSize = meshData.vertices.size();
    mVertexCount = pointSize;

    std::vector<int> intData;
    std::vector<int> dataOffset;

    int offset = 0;
    for (int i = 0; i < colors.size(); i++)
    {
        for (int j = 0; j < colors[i].size(); j++)
        {
            intData.push_back(colors[i][j]);
        }
        dataOffset.push_back(offset);
        dataOffset.push_back(offset + colors[i].size() - 1);
        offset += colors[i].size();
    }
    cudaMalloc((void**)&d_colors, intData.size() * sizeof(int));
    cudaMemcpy(d_colors, &intData[0], intData.size() * sizeof(int), cudaMemcpyHostToDevice);
    cudaMalloc((void**)&d_colorsOffset, dataOffset.size() * sizeof(int));
    cudaMemcpy(d_colorsOffset, &dataOffset[0], dataOffset.size() * sizeof(int), cudaMemcpyHostToDevice);

    intData.clear();
    intData.resize(0);
    dataOffset.clear();
    dataOffset.resize(0);

    offset = 0;
    for (int i = 0; i < tasks.size(); i++)
    {
        for (int j = 0; j < tasks[i].size(); j++)
        {
            intData.push_back(tasks[i][j]);
        }
        dataOffset.push_back(offset);
        dataOffset.push_back(offset + tasks[i].size() - 1);
        offset += tasks[i].size();
    }
    cudaMalloc((void**)&d_task, intData.size() * sizeof(int));
    cudaMemcpy(d_task, &intData[0], intData.size() * sizeof(int), cudaMemcpyHostToDevice);
    cudaMalloc((void**)&d_taskOffset, dataOffset.size() * sizeof(int));
    cudaMemcpy(d_taskOffset, &dataOffset[0], dataOffset.size() * sizeof(int), cudaMemcpyHostToDevice);

    intData.clear();
    intData.resize(0);
    dataOffset.clear();
    dataOffset.resize(0);

    offset = 0;
    for (int i = 0; i < tet2vert.size() / 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            intData.push_back(tet2vert[i * 4 + j]);
        }
    }
    cudaMalloc((void**)&d_tet2vert, intData.size() * sizeof(int));
    cudaMemcpy(d_tet2vert, &intData[0], intData.size() * sizeof(int), cudaMemcpyHostToDevice);

    cudaMalloc((void**)&d_collisionResult, pointSize * sizeof(VertexCollisionForceHessian));
    cudaMemset(d_collisionResult, 0, pointSize * sizeof(VertexCollisionForceHessian));

    intData.clear();
    intData.resize(0);
    dataOffset.clear();
    dataOffset.resize(0);

    offset = 0;
    for (int i = 0; i < vert2tet.size(); i++)
    {
        for (int j = 0; j < vert2tet[i].size(); j++)
        {
            intData.push_back(vert2tet[i][j]);
        }
        dataOffset.push_back(offset);
        dataOffset.push_back(offset + vert2tet[i].size() - 1);
        offset += vert2tet[i].size();
    }
    cudaMalloc((void**)&d_vert2tet, intData.size() * sizeof(int));
    cudaMemcpy(d_vert2tet, &intData[0], intData.size() * sizeof(int), cudaMemcpyHostToDevice);
    cudaMalloc((void**)&d_vert2tetOffset, dataOffset.size() * sizeof(int));
    cudaMemcpy(d_vert2tetOffset, &dataOffset[0], dataOffset.size() * sizeof(int), cudaMemcpyHostToDevice);

    bool* fixed = new bool[pointSize];
    for (int i = 0; i < pointSize; i++)
    {
        auto it = std::find(fixedList.begin(), fixedList.end(), i);
        if (it != fixedList.end())
        {
            fixed[i] = true;
        }
        else
        {
            fixed[i] = false;
        }
    }
    cudaMalloc((void**)&d_isFixed, pointSize * sizeof(bool));
    cudaMemcpy(d_isFixed, fixed, pointSize * sizeof(bool), cudaMemcpyHostToDevice);
    delete[] fixed;

    cudaMalloc((void**)&d_dmInverse, dmInverse.size() * sizeof(float));
    cudaMemcpy(d_dmInverse, &dmInverse[0], dmInverse.size() * sizeof(float), cudaMemcpyHostToDevice);

    cudaMalloc((void**)&d_tetVolume, perTetVolume.size() * sizeof(float));
    cudaMemcpy(d_tetVolume, &perTetVolume[0], perTetVolume.size() * sizeof(float), cudaMemcpyHostToDevice);

    cudaMalloc((void**)&d_vertMass, perVertexMass.size() * sizeof(float));
    cudaMemcpy(d_vertMass, &perVertexMass[0], perVertexMass.size() * sizeof(float), cudaMemcpyHostToDevice);

    std::vector<float> tempPos;
    for (int i = 0; i < meshData.vertices.size(); i++)
    {
        tempPos.push_back(meshData.vertices[i].position.x);
        tempPos.push_back(meshData.vertices[i].position.y);
        tempPos.push_back(meshData.vertices[i].position.z);
    }
    cudaMalloc((void**)&d_pos, tempPos.size() * sizeof(float));
    cudaMemcpy(d_pos, &tempPos[0], tempPos.size() * sizeof(float), cudaMemcpyHostToDevice);

    cudaMalloc((void**)&d_predictedPos, tempPos.size() * sizeof(float));
    cudaMemcpy(d_predictedPos, &tempPos[0], tempPos.size() * sizeof(float), cudaMemcpyHostToDevice);

    cudaMalloc((void**)&d_lastpos, tempPos.size() * sizeof(float));
    cudaMemcpy(d_lastpos, &tempPos[0], tempPos.size() * sizeof(float), cudaMemcpyHostToDevice);

    cudaMalloc((void**)&d_lastVelocities, pointSize * 3 * sizeof(float));
    cudaMemset(d_lastVelocities, 0, pointSize * 3 * sizeof(float));

    cudaMalloc((void**)&d_vertexSchur, pointSize * 9 * sizeof(float));
    cudaMemset(d_vertexSchur, 0, pointSize * 9 * sizeof(float));
}

void SchurVBD::initLocalSchurComplement()
{
    const TetMeshData& meshData = pElasticBody->getMeshData();

    float mu = utils::getMaterialParameterMu(mParams.youngsModulus, mParams.poissonsRatio);

    pPrecomputation->precomputation(
        meshData.vertices.size(), meshData.tetrahedra.size(),
        mParams.dt, mu,
        d_tet2vert, d_dmInverse, d_tetVolume,
        d_vertMass, d_vertexSchur);
}
