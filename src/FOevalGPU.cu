#include "FOevalGPU.cuh"

#include <cuda_runtime.h>

#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

#define GPU_INF 1e100

void checkCuda(cudaError_t err, const std::string& msg) {
    if (err != cudaSuccess) {
        throw std::runtime_error(
            msg + ": " + cudaGetErrorString(err)
        );
    }
}

struct GpuCache {
    std::string instanceName;

    int n = 0;
    int p = 0;
    int scenarios = 0;

    double* d_cost = nullptr;
    double* d_flow = nullptr;

    double* d_d = nullptr;
    double* d_out = nullptr;

    int* d_s = nullptr;
    unsigned char* d_isHub = nullptr;

    bool ready(const Instance& inst) const {
        return instanceName == inst.name &&
               n == inst.n &&
               p == inst.p &&
               scenarios == static_cast<int>(inst.scenarios.size());
    }

    void clear() {
        if (d_cost) cudaFree(d_cost);
        if (d_flow) cudaFree(d_flow);
        if (d_d) cudaFree(d_d);
        if (d_out) cudaFree(d_out);
        if (d_s) cudaFree(d_s);
        if (d_isHub) cudaFree(d_isHub);

        d_cost = nullptr;
        d_flow = nullptr;
        d_d = nullptr;
        d_out = nullptr;
        d_s = nullptr;
        d_isHub = nullptr;

        n = 0;
        p = 0;
        scenarios = 0;
        instanceName.clear();
    }

    void prepare(const Instance& inst) {
        if (ready(inst))
            return;

        clear();

        if (inst.n <= 0 || inst.p <= 0 || inst.scenarios.empty()) {
            throw std::runtime_error("Instância inválida para GPU.");
        }

        n = inst.n;
        p = inst.p;
        scenarios = static_cast<int>(inst.scenarios.size());
        instanceName = inst.name;

        const std::size_t matSize =
            static_cast<std::size_t>(n) * static_cast<std::size_t>(n);

        const std::size_t costBytes =
            matSize * sizeof(double) * static_cast<std::size_t>(scenarios);

        const std::size_t flowBytes =
            matSize * sizeof(double) * static_cast<std::size_t>(scenarios);

        const std::size_t dBytes =
            static_cast<std::size_t>(scenarios) *
            static_cast<std::size_t>(p) *
            static_cast<std::size_t>(n) *
            sizeof(double);

        checkCuda(
            cudaMalloc(&d_cost, costBytes),
            "Falha ao alocar matriz de custos na GPU"
        );

        checkCuda(
            cudaMalloc(&d_flow, flowBytes),
            "Falha ao alocar matriz de fluxo na GPU"
        );

        checkCuda(
            cudaMalloc(&d_d, dBytes),
            "Falha ao alocar matriz auxiliar d na GPU"
        );

        checkCuda(
            cudaMalloc(&d_out, sizeof(double) * scenarios),
            "Falha ao alocar saída de custos na GPU"
        );

        checkCuda(
            cudaMalloc(&d_s, sizeof(int) * n),
            "Falha ao alocar solução na GPU"
        );

        checkCuda(
            cudaMalloc(&d_isHub, sizeof(unsigned char) * n),
            "Falha ao alocar isHub na GPU"
        );

        for (int w = 0; w < scenarios; ++w) {
            if (inst.scenarios[w].cost.data.size() != matSize) {
                clear();
                throw std::runtime_error("Matriz de custo com tamanho inválido.");
            }

            if (inst.scenarios[w].flow.data.size() != matSize) {
                clear();
                throw std::runtime_error("Matriz de fluxo com tamanho inválido.");
            }

            checkCuda(
                cudaMemcpy(
                    d_cost + static_cast<std::size_t>(w) * matSize,
                    inst.scenarios[w].cost.data.data(),
                    matSize * sizeof(double),
                    cudaMemcpyHostToDevice
                ),
                "Falha ao copiar custos para GPU"
            );

            checkCuda(
                cudaMemcpy(
                    d_flow + static_cast<std::size_t>(w) * matSize,
                    inst.scenarios[w].flow.data.data(),
                    matSize * sizeof(double),
                    cudaMemcpyHostToDevice
                ),
                "Falha ao copiar fluxos para GPU"
            );
        }
    }

    ~GpuCache() {
        clear();
    }
};

std::mutex gpuMutex;
GpuCache gpuCache;

__device__ inline double directCost(
    int u,
    int v,
    const double* cost,
    const unsigned char* isHub,
    int n
) {
    if (u == v)
        return 0.0;

    if (isHub[u] || isHub[v])
        return cost[u * n + v];

    return GPU_INF;
}

__global__ void scenarioCostsKernel(
    const double* __restrict__ costs,
    const double* __restrict__ flows,
    const int* __restrict__ s,
    const unsigned char* __restrict__ isHub,
    double* __restrict__ dMatrix,
    double* __restrict__ scenarioCosts,
    int n,
    int p,
    double alpha,
    int numScenarios
) {
    const int w = blockIdx.x;

    if (w >= numScenarios)
        return;

    const std::size_t matSize =
        static_cast<std::size_t>(n) * static_cast<std::size_t>(n);

    const double* cost = costs + static_cast<std::size_t>(w) * matSize;
    const double* flow = flows + static_cast<std::size_t>(w) * matSize;

    double* d = dMatrix + static_cast<std::size_t>(w) * p * n;

    const int tid = threadIdx.x;

    const int dSize = p * n;

    for (int idx = tid; idx < dSize; idx += blockDim.x) {
        const int k = idx / n;
        const int l = idx % n;

        const int u = s[k];
        const int v = s[l];

        double best = GPU_INF;

        for (int m = 0; m < p; ++m) {
            const int hubM = s[m];

            const double c1 = directCost(u, hubM, cost, isHub, n);
            const double c2 = directCost(hubM, v, cost, isHub, n);

            const double candidate = alpha * c1 + c2;

            if (candidate < best)
                best = candidate;
        }

        d[idx] = best;
    }

    __syncthreads();

    double localSum = 0.0;

    const int totalPairs = n * n;

    for (int idx = tid; idx < totalPairs; idx += blockDim.x) {
        const int i = idx / n;
        const int j = idx % n;

        const int u = s[i];
        const int v = s[j];

        double best = GPU_INF;

        for (int k = 0; k < p; ++k) {
            const int hubK = s[k];

            const double c1 = directCost(u, hubK, cost, isHub, n);
            const double dKJ = d[k * n + j];

            const double candidate = c1 + dKJ;

            if (candidate < best)
                best = candidate;
        }

        const double f = flow[u * n + v];

        localSum += best * f;
    }

    // ============================================================
    // Redução no bloco para somar o custo total do cenário.
    // ============================================================
    __shared__ double reduction[256];

    reduction[tid] = localSum;
    __syncthreads();

    for (int stride = blockDim.x / 2; stride > 0; stride >>= 1) {
        if (tid < stride) {
            reduction[tid] += reduction[tid + stride];
        }
        __syncthreads();
    }

    if (tid == 0) {
        scenarioCosts[w] = reduction[0];
    }
}

} // namespace

std::vector<double> computeScenarioCostsCUDA(
    const Instance& inst,
    const std::vector<int>& s
) {
    std::lock_guard<std::mutex> lock(gpuMutex);

    if (inst.scenarios.empty())
        return {};

    if (static_cast<int>(s.size()) != inst.n)
        throw std::runtime_error("Solução inválida para avaliação GPU.");

    gpuCache.prepare(inst);

    const int n = inst.n;
    const int p = inst.p;
    const int scenarios = static_cast<int>(inst.scenarios.size());

    checkCuda(
        cudaMemcpy(
            gpuCache.d_s,
            s.data(),
            sizeof(int) * n,
            cudaMemcpyHostToDevice
        ),
        "Falha ao copiar solução para GPU"
    );

    std::vector<unsigned char> isHub(n, 0);

    for (int i = 0; i < p; ++i) {
        const int node = s[i];

        if (node >= 0 && node < n)
            isHub[node] = 1;
    }

    checkCuda(
        cudaMemcpy(
            gpuCache.d_isHub,
            isHub.data(),
            sizeof(unsigned char) * n,
            cudaMemcpyHostToDevice
        ),
        "Falha ao copiar isHub para GPU"
    );

    dim3 grid(scenarios);
    dim3 block(256);

    scenarioCostsKernel<<<grid, block>>>(
        gpuCache.d_cost,
        gpuCache.d_flow,
        gpuCache.d_s,
        gpuCache.d_isHub,
        gpuCache.d_d,
        gpuCache.d_out,
        n,
        p,
        inst.alpha,
        scenarios
    );

    checkCuda(
        cudaGetLastError(),
        "Falha ao lançar kernel GPU"
    );

    checkCuda(
        cudaDeviceSynchronize(),
        "Falha na sincronização GPU"
    );

    std::vector<double> scenarioCosts(scenarios);

    checkCuda(
        cudaMemcpy(
            scenarioCosts.data(),
            gpuCache.d_out,
            sizeof(double) * scenarios,
            cudaMemcpyDeviceToHost
        ),
        "Falha ao copiar custos de cenário da GPU"
    );

    return scenarioCosts;
}