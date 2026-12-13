#include <thrust/scan.h>
#include <thrust/execution_policy.h>
#include <cuda_runtime.h>
#include <glm.hpp>
#include "../math/math.h"
#include "SchurVBD_Precomputation_Handler.h"

static constexpr int kSchurMaxDim = 210;

__global__ void SchurVBD_Precomputation_Handler_CountDegreeKernel(const int* tet2vert, int tetCnt, int* rawDegree) {
	int t = blockIdx.x * blockDim.x + threadIdx.x;
	if (t >= tetCnt) return;

	int v[4] = { tet2vert[t * 4], tet2vert[t * 4 + 1], tet2vert[t * 4 + 2], tet2vert[t * 4 + 3] };
	for (int i = 0; i < 4; ++i) {
		atomicAdd(&rawDegree[v[i]], 3);
	}
}

__global__ void SchurVBD_Precomputation_Handler_FillRawIndicesKernel(const int* tet2vert, int tetCnt, const int* rawOffset,
	int* currentCounter, int* rawIndices) {
	int t = blockIdx.x * blockDim.x + threadIdx.x;
	if (t >= tetCnt) return;

	int v[4] = { tet2vert[t * 4], tet2vert[t * 4 + 1], tet2vert[t * 4 + 2], tet2vert[t * 4 + 3] };
	for (int i = 0; i < 4; ++i) {
		int src = v[i];
		int start = rawOffset[src];

		int basePos = atomicAdd(&currentCounter[src], 3);

		int localOffset = 0;
		for (int j = 0; j < 4; ++j) {
			if (i == j) continue;
			rawIndices[start + basePos + localOffset] = v[j];
			localOffset++;
		}
	}
}

__global__ void SchurVBD_Precomputation_Handler_LocalSortAndUniqueKernel(int pointSize, const int* rawOffset,
	int* rawIndices, int* realDegree) {
	int i = blockIdx.x * blockDim.x + threadIdx.x;
	if (i >= pointSize) return;

	int start = rawOffset[i];
	int end = rawOffset[i + 1];
	int count = end - start;
	if (count <= 0) {
		realDegree[i] = 0;
		return;
	}

	for (int j = 1; j < count; ++j) {
		int key = rawIndices[start + j];
		int k = j - 1;
		while (k >= 0 && rawIndices[start + k] > key) {
			rawIndices[start + k + 1] = rawIndices[start + k];
			k--;
		}
		rawIndices[start + k + 1] = key;
	}

	int uniqueCount = 1;
	for (int j = 1; j < count; ++j) {
		if (rawIndices[start + j] != rawIndices[start + uniqueCount - 1]) {
			rawIndices[start + uniqueCount] = rawIndices[start + j];
			uniqueCount++;
		}
	}

	realDegree[i] = uniqueCount;
}

__global__ void SchurVBD_Precomputation_Handler_CompactIndicesKernel(int pointSize, const int* rawOffset, const int* rawIndices,
	const int* finalOffset, int* finalIndices) {
	int i = blockIdx.x * blockDim.x + threadIdx.x;
	if (i >= pointSize) return;

	int srcStart = rawOffset[i];
	int dstStart = finalOffset[i];
	int count = finalOffset[i + 1] - finalOffset[i];

	for (int j = 0; j < count; ++j) {
		finalIndices[dstStart + j] = rawIndices[srcStart + j];
	}
}

__device__ void SchurVBD_Precomputation_Handler_solve_ldlt_3x3_inverse(float* A, int dim, int max_dim, float* S_inv) {
	for (int j = 0; j < dim; ++j) {
		for (int k = 0; k < j; ++k) {
			float sum = 0;
			for (int p = 0; p < k; ++p) sum += A[j * max_dim + p] * A[k * max_dim + p] * A[p * max_dim + p];
			A[j * max_dim + k] = (A[j * max_dim + k] - sum) / A[k * max_dim + k];
		}
		float sum_d = 0;
		for (int p = 0; p < j; ++p) sum_d += A[j * max_dim + p] * A[j * max_dim + p] * A[p * max_dim + p];
		A[j * max_dim + j] -= sum_d;
	}

	for (int k = 0; k < 3; ++k) {
		float b[kSchurMaxDim] = { 0 };
		b[k] = 1.0f;
		for (int i = 0; i < dim; ++i) {
			float sum = 0;
			for (int j = 0; j < i; ++j) sum += A[i * max_dim + j] * b[j];
			b[i] -= sum;
		}
		for (int i = 0; i < dim; ++i) b[i] /= A[i * max_dim + i];
		for (int i = dim - 1; i >= 0; --i) {
			float sum = 0;
			for (int j = i + 1; j < dim; ++j) sum += A[j * max_dim + i] * b[j];
			b[i] -= sum;
		}
		S_inv[k * 3 + 0] = b[0];
		S_inv[k * 3 + 1] = b[1];
		S_inv[k * 3 + 2] = b[2];
	}
}

__device__ int SchurVBD_Precomputation_Handler_find_neighbor_pos(int target_v, int start, int count, const int* indices) {
	int low = 0, high = count - 1;
	while (low <= high) {
		int mid = (low + high) / 2;
		int val = indices[start + mid];
		if (val == target_v) return mid;
		else if (val < target_v) low = mid + 1;
		else high = mid - 1;
	}
	return -1;
}

__global__ void SchurVBD_Precomputation_Handler_Tet_Kernel(
	int tetCnt, float mu,
	const int* tet2vert, const float* dmInverse, const float* volume_gpu,
	const int* v2vOffset, const int* v2vIndices,
	float* diagHessian, float* edgeHessian
) {
	int tetId = blockIdx.x * blockDim.x + threadIdx.x;
	if (tetId >= tetCnt) return;

	math::EgMat3 B(
		dmInverse[tetId * 9 + 0], dmInverse[tetId * 9 + 1], dmInverse[tetId * 9 + 2],
		dmInverse[tetId * 9 + 3], dmInverse[tetId * 9 + 4], dmInverse[tetId * 9 + 5],
		dmInverse[tetId * 9 + 6], dmInverse[tetId * 9 + 7], dmInverse[tetId * 9 + 8]
	);

	glm::vec3 gN[4];
	gN[1] = glm::vec3(B[0][0], B[0][1], B[0][2]);
	gN[2] = glm::vec3(B[1][0], B[1][1], B[1][2]);
	gN[3] = glm::vec3(B[2][0], B[2][1], B[2][2]);
	gN[0] = (gN[1] + gN[2] + gN[3]) * -1.0f;

	float weight = volume_gpu[tetId] * mu;

	int v[4];
	for (int i = 0; i < 4; ++i) v[i] = tet2vert[tetId * 4 + i];

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			float coeff = weight * (gN[i].x * gN[j].x + gN[i].y * gN[j].y + gN[i].z * gN[j].z);
			if (coeff == 0.0f) continue;

			if (i == j) {
				atomicAdd(&diagHessian[v[i] * 9 + 0], coeff);
				atomicAdd(&diagHessian[v[i] * 9 + 4], coeff);
				atomicAdd(&diagHessian[v[i] * 9 + 8], coeff);
			}
			else {
				int start = v2vOffset[v[i]];
				int count = v2vOffset[v[i] + 1] - start;
				int pos = SchurVBD_Precomputation_Handler_find_neighbor_pos(v[j], start, count, v2vIndices);

				if (pos != -1) {
					int edgeBase = (start + pos) * 9;
					atomicAdd(&edgeHessian[edgeBase + 0], coeff);
					atomicAdd(&edgeHessian[edgeBase + 4], coeff);
					atomicAdd(&edgeHessian[edgeBase + 8], coeff);
				}
			}
		}
	}
}

__global__ void SchurVBD_Precomputation_Handler_Vert_Kernel(
	int pointSize, float dt, const float* mass_gpu, float* diagHessian
) {
	int v_i = blockIdx.x * blockDim.x + threadIdx.x;
	if (v_i >= pointSize) return;

	float m_dt2 = mass_gpu[v_i] / (dt * dt);

	diagHessian[v_i * 9 + 0] += m_dt2;
	diagHessian[v_i * 9 + 4] += m_dt2;
	diagHessian[v_i * 9 + 8] += m_dt2;
}

__global__ void SchurVBD_Precomputation_Handler_Assemble_Final_Kernel(
	int pointSize,
	const int* v2vOffset, const int* v2vIndices,
	const float* diagHessian,
	const float* edgeHessian,
	float* vertexSchur_gpu
) {
	int v_i = blockIdx.x * blockDim.x + threadIdx.x;
	if (v_i >= pointSize) return;

	int n_start = v2vOffset[v_i];
	int n_count = v2vOffset[v_i + 1] - n_start;
	int dim = 3 * (n_count + 1);

	if (dim > kSchurMaxDim) {
		printf("CRITICAL ERROR: Thread %d has too many neighbors! n_count=%d, dim=%d (limit=%d). Memory access blocked to prevent crash.\n",
			v_i, n_count, dim, kSchurMaxDim);
		return;
	}

	float A[kSchurMaxDim * kSchurMaxDim] = { 0 };

	for (int r = 0; r < 3; ++r) {
		for (int c = 0; c < 3; ++c) {
			A[r * kSchurMaxDim + c] = diagHessian[v_i * 9 + r * 3 + c];
		}
	}

	for (int j = 0; j < n_count; ++j) {
		int edge_idx = n_start + j;
		long long base = (long long)edge_idx * 9;

		for (int r = 0; r < 3; ++r) {
			for (int c = 0; c < 3; ++c) {
				float val = edgeHessian[base + r * 3 + c];
				A[r * kSchurMaxDim + (3 + j * 3 + c)] = val;
				A[(3 + j * 3 + r) * kSchurMaxDim + c] = val;
			}
		}
	}

	for (int j1 = 0; j1 < n_count; ++j1) {
		int v_j1 = v2vIndices[n_start + j1];

		for (int r = 0; r < 3; ++r) {
			for (int c = 0; c < 3; ++c) {
				A[(3 + j1 * 3 + r) * kSchurMaxDim + (3 + j1 * 3 + c)] = diagHessian[v_j1 * 9 + r * 3 + c];
			}
		}

		for (int j2 = j1 + 1; j2 < n_count; ++j2) {
			int v_j2 = v2vIndices[n_start + j2];

			int start_j1 = v2vOffset[v_j1];
			int cnt_j1 = v2vOffset[v_j1 + 1] - start_j1;
			int pos = SchurVBD_Precomputation_Handler_find_neighbor_pos(v_j2, start_j1, cnt_j1, v2vIndices);

			if (pos != -1) {
				long long edge_idx = (long long)start_j1 + pos;
				for (int r = 0; r < 3; ++r) {
					for (int c = 0; c < 3; ++c) {
						float val = edgeHessian[edge_idx * 9 + r * 3 + c];
						A[(3 + j1 * 3 + r) * kSchurMaxDim + (3 + j2 * 3 + c)] = val;
						A[(3 + j2 * 3 + r) * kSchurMaxDim + (3 + j1 * 3 + c)] = val;
					}
				}
			}
		}
	}

	float S_inv[9] = { 0 };
	SchurVBD_Precomputation_Handler_solve_ldlt_3x3_inverse(A, dim, kSchurMaxDim, S_inv);

	for (int r = 0; r < 3; ++r) {
		for (int c = 0; c < 3; ++c) {
			float val = (S_inv[r * 3 + c] + S_inv[c * 3 + r]) * 0.5f;
			vertexSchur_gpu[v_i * 9 + r * 3 + c] = val;
		}
	}
}

SchurVbdPrecomputationHandler::SchurVbdPrecomputationHandler()
{
}

SchurVbdPrecomputationHandler::~SchurVbdPrecomputationHandler()
{
	clearBuffers();
}

void SchurVbdPrecomputationHandler::clearBuffers()
{
	if (v2vOffset_gpu != nullptr)
	{
		cudaFree(v2vOffset_gpu);
		v2vOffset_gpu = nullptr;
	}
	if (v2vIndices_gpu != nullptr)
	{
		cudaFree(v2vIndices_gpu);
		v2vIndices_gpu = nullptr;
	}
	if (diagHessian_gpu != nullptr)
	{
		cudaFree(diagHessian_gpu);
		diagHessian_gpu = nullptr;
	}
	if (edgeHessian_gpu != nullptr)
	{
		cudaFree(edgeHessian_gpu);
		edgeHessian_gpu = nullptr;
	}

}

int SchurVbdPrecomputationHandler::buildV2vCsrGpu(int pointSize, int tetCnt, const int* tet2vert_gpu)
{
	int tetGrid = (tetCnt + 255) / 256;
	int ptGrid = (pointSize + 255) / 256;

	int* d_rawDegree;
	cudaMalloc(&d_rawDegree, (pointSize + 1) * sizeof(int));
	cudaMemset(d_rawDegree, 0, (pointSize + 1) * sizeof(int));

	SchurVBD_Precomputation_Handler_CountDegreeKernel << <tetGrid, 256 >> > (tet2vert_gpu, tetCnt, d_rawDegree);

	int* d_rawOffset;
	cudaMalloc(&d_rawOffset, (pointSize + 1) * sizeof(int));
	thrust::exclusive_scan(thrust::device, d_rawDegree, d_rawDegree + pointSize + 1, d_rawOffset);

	int total_raw_edges;
	cudaMemcpy(&total_raw_edges, d_rawOffset + pointSize, sizeof(int), cudaMemcpyDeviceToHost);

	int* d_rawIndices;
	cudaMalloc(&d_rawIndices, total_raw_edges * sizeof(int));

	int* d_currentCounter;
	cudaMalloc(&d_currentCounter, pointSize * sizeof(int));
	cudaMemset(d_currentCounter, 0, pointSize * sizeof(int));

	SchurVBD_Precomputation_Handler_FillRawIndicesKernel << <tetGrid, 256 >> > (tet2vert_gpu, tetCnt, d_rawOffset, d_currentCounter, d_rawIndices);

	int* d_realDegree;
	cudaMalloc(&d_realDegree, (pointSize + 1) * sizeof(int));
	SchurVBD_Precomputation_Handler_LocalSortAndUniqueKernel << <ptGrid, 256 >> > (pointSize, d_rawOffset, d_rawIndices, d_realDegree);

	cudaMalloc(&v2vOffset_gpu, (pointSize + 1) * sizeof(int));
	thrust::exclusive_scan(thrust::device, d_realDegree, d_realDegree + pointSize + 1, v2vOffset_gpu);

	int total_unique_edges;
	cudaMemcpy(&total_unique_edges, v2vOffset_gpu + pointSize, sizeof(int), cudaMemcpyDeviceToHost);
	cudaMalloc(&v2vIndices_gpu, total_unique_edges * sizeof(int));

	SchurVBD_Precomputation_Handler_CompactIndicesKernel << <ptGrid, 256 >> > (pointSize, d_rawOffset, d_rawIndices, v2vOffset_gpu, v2vIndices_gpu);

	cudaFree(d_rawDegree);
	cudaFree(d_rawOffset);
	cudaFree(d_rawIndices);
	cudaFree(d_currentCounter);
	cudaFree(d_realDegree);

	return total_unique_edges;
}

void SchurVbdPrecomputationHandler::precomputation(
	int pointSize, int tetCnt, float dt,
	float mu,
	const int* tet2vert_gpu, const float* dmInverse_gpu, const float* volume_gpu,
	const float* mass_gpu,
	float* vertexSchur_gpu
)
{
	clearBuffers();

	int edgeCount = buildV2vCsrGpu(pointSize, tetCnt, tet2vert_gpu);

	cudaMalloc((void**)&edgeHessian_gpu, edgeCount * 9 * sizeof(float));
	cudaMemset(edgeHessian_gpu, 0, edgeCount * 9 * sizeof(float));

	cudaMalloc((void**)&diagHessian_gpu, pointSize * 9 * sizeof(float));
	cudaMemset(diagHessian_gpu, 0, pointSize * 9 * sizeof(float));

	int blockSize = 256;
	SchurVBD_Precomputation_Handler_Tet_Kernel << <(tetCnt + blockSize - 1) / blockSize, blockSize >> > (
		tetCnt, mu, tet2vert_gpu, dmInverse_gpu, volume_gpu,
		v2vOffset_gpu, v2vIndices_gpu, diagHessian_gpu, edgeHessian_gpu
		);

	int gridSize = (pointSize + blockSize - 1) / blockSize;
	SchurVBD_Precomputation_Handler_Vert_Kernel << <gridSize, blockSize >> > (
		pointSize, dt, mass_gpu, diagHessian_gpu
		);

	size_t targetStackSize = kSchurMaxDim * kSchurMaxDim * sizeof(float) + 8192;
	cudaError_t err = cudaDeviceSetLimit(cudaLimitStackSize, targetStackSize);
	if (err != cudaSuccess) {
		printf("Failed to set stack limit: %s\n", cudaGetErrorString(err));
	}

	SchurVBD_Precomputation_Handler_Assemble_Final_Kernel << <(pointSize + 31) / 32, 32 >> > (
		pointSize, v2vOffset_gpu, v2vIndices_gpu, diagHessian_gpu, edgeHessian_gpu, vertexSchur_gpu
		);
}
