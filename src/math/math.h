#pragma once
#include <cuda_runtime.h>
#include <glm.hpp>

namespace math
{
#define EPSILON 1e-8f

    inline __host__ __device__ glm::vec3 safeNormalize(const glm::vec3& data)
    {

        glm::vec3 result = data;
        float length = glm::length(result);
        if (length > EPSILON)
        {
            result.x /= length;
            result.y /= length;
            result.z /= length;
        }
        else
        {
            result.x = 0.0f;
            result.y = 0.0f;
            result.z = 0.0f;
        }
        return result;
    };

    class EgMat3
    {
    public:
        __host__ __device__ EgMat3()
            : m_data(1.0f)
        {
        }

        __host__ __device__ explicit EgMat3(float diagonal)
            : m_data(diagonal)
        {
        }

        __host__ __device__ explicit EgMat3(const glm::mat3& mat)
            : m_data(mat)
        {
        }

        __host__ __device__ EgMat3(
            float a00, float a01, float a02,
            float a10, float a11, float a12,
            float a20, float a21, float a22)
        {
            m_data[0][0] = a00; m_data[1][0] = a01; m_data[2][0] = a02;
            m_data[0][1] = a10; m_data[1][1] = a11; m_data[2][1] = a12;
            m_data[0][2] = a20; m_data[1][2] = a21; m_data[2][2] = a22;
        }

        __host__ __device__       float& operator()(int row, int col)       { return m_data[col][row]; }
        __host__ __device__ const float& operator()(int row, int col) const { return m_data[col][row]; }

        class RowProxy
        {
        public:
            __host__ __device__ RowProxy(EgMat3& mat, int row) : m_mat(mat), m_row(row) {}
            __host__ __device__       float& operator[](int col)       { return m_mat.m_data[col][m_row]; }
            __host__ __device__ const float& operator[](int col) const { return m_mat.m_data[col][m_row]; }
        private:
            EgMat3& m_mat;
            int m_row;
        };

        class ConstRowProxy
        {
        public:
            __host__ __device__ ConstRowProxy(const EgMat3& mat, int row) : m_mat(mat), m_row(row) {}
            __host__ __device__ const float& operator[](int col) const { return m_mat.m_data[col][m_row]; }
        private:
            const EgMat3& m_mat;
            int m_row;
        };

        __host__ __device__ RowProxy operator[](int row)       { return RowProxy(*this, row); }
        __host__ __device__ ConstRowProxy operator[](int row) const { return ConstRowProxy(*this, row); }

        __host__ __device__ glm::vec3 row(int i) const
        {
            return glm::vec3(m_data[0][i], m_data[1][i], m_data[2][i]);
        }

        __host__ __device__ glm::vec3 col(int i) const
        {
            return glm::vec3(m_data[i][0], m_data[i][1], m_data[i][2]);
        }

        __host__ __device__ float trace() const
        {
            return m_data[0][0] + m_data[1][1] + m_data[2][2];
        }

        __host__ __device__ float norm() const
        {
            float sum = 0.0f;
            for (int c = 0; c < 3; ++c)
                for (int r = 0; r < 3; ++r)
                    sum += m_data[c][r] * m_data[c][r];
            return sqrtf(sum);
        }

        __host__ __device__ static glm::vec3 crossProduct(const glm::vec3& a, const glm::vec3& b) { return glm::cross(a, b); }
        __host__ __device__ static float dotProduct(const glm::vec3& a, const glm::vec3& b) { return glm::dot(a, b); }

        __host__ __device__ float determinant() {
            return m_data[0][0] * (m_data[1][1] * m_data[2][2] - m_data[2][1] * m_data[1][2])
                - m_data[1][0] * (m_data[0][1] * m_data[2][2] - m_data[2][1] * m_data[0][2])
                + m_data[2][0] * (m_data[0][1] * m_data[1][2] - m_data[1][1] * m_data[0][2]);

        }

        __host__ __device__ EgMat3 inverse() const
        {
            EgMat3 result;
            float det = m_data[0][0] * (m_data[1][1] * m_data[2][2] - m_data[2][1] * m_data[1][2])
                      - m_data[1][0] * (m_data[0][1] * m_data[2][2] - m_data[2][1] * m_data[0][2])
                      + m_data[2][0] * (m_data[0][1] * m_data[1][2] - m_data[1][1] * m_data[0][2]);

            float invDet = 1.0f / det;

            result.m_data[0][0] = +(m_data[1][1] * m_data[2][2] - m_data[2][1] * m_data[1][2]) * invDet;
            result.m_data[1][0] = -(m_data[1][0] * m_data[2][2] - m_data[2][0] * m_data[1][2]) * invDet;
            result.m_data[2][0] = +(m_data[1][0] * m_data[2][1] - m_data[2][0] * m_data[1][1]) * invDet;
            result.m_data[0][1] = -(m_data[0][1] * m_data[2][2] - m_data[2][1] * m_data[0][2]) * invDet;
            result.m_data[1][1] = +(m_data[0][0] * m_data[2][2] - m_data[2][0] * m_data[0][2]) * invDet;
            result.m_data[2][1] = -(m_data[0][0] * m_data[2][1] - m_data[2][0] * m_data[0][1]) * invDet;
            result.m_data[0][2] = +(m_data[0][1] * m_data[1][2] - m_data[1][1] * m_data[0][2]) * invDet;
            result.m_data[1][2] = -(m_data[0][0] * m_data[1][2] - m_data[1][0] * m_data[0][2]) * invDet;
            result.m_data[2][2] = +(m_data[0][0] * m_data[1][1] - m_data[1][0] * m_data[0][1]) * invDet;

            return result;
        }

        __host__ __device__ EgMat3 transpose() const
        {
            EgMat3 result;
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 3; ++c)
                    result.m_data[c][r] = m_data[r][c];
            return result;
        }

        __host__ __device__ EgMat3 operator*(const EgMat3& rhs) const
        {
            EgMat3 result;
            result.m_data = m_data * rhs.m_data;
            return result;
        }

        __host__ __device__ glm::vec3 operator*(const glm::vec3& rhs) const
        {
            return m_data * rhs;
        }

        __host__ __device__ EgMat3 operator*(float scalar) const
        {
            EgMat3 result;
            result.m_data = m_data * scalar;
            return result;
        }

        __host__ __device__ EgMat3& operator+=(const EgMat3& rhs)
        {
            m_data += rhs.m_data;
            return *this;
        }

        __host__ __device__ const glm::mat3& toGlm() const { return m_data; }

        __host__ __device__ EgMat3& operator=(const glm::mat3& rhs)
        {
            m_data = rhs;
            return *this;
        }

    private:
        glm::mat3 m_data;
    };

    inline __host__ __device__ EgMat3 operator*(float scalar, const EgMat3& mat)
    {
        return mat * scalar;
    }
}
