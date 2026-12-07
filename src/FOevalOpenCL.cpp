#include "../include/FOevalOpenCL.hpp"

#include <CL/cl.h>

#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
    const char* kernelSource = R"CL(
    #pragma OPENCL EXTENSION cl_khr_fp64 : enable
    
    #define GPU_INF 1e100
    
    double directCost(
        int u,
        int v,
        __global const double* cost,
        __global const uchar* isHub,
        int n
    ) {
        if (u == v)
            return 0.0;
    
        if (isHub[u] || isHub[v])
            return cost[u * n + v];
    
        return GPU_INF;
    }
    
    __kernel void scenarioCostsKernel(
        __global const double* costs,
        __global const double* flows,
        __global const int* s,
        __global const uchar* isHub,
        __global double* dmat,
        __global double* scenarioCosts,
        const int n,
        const int p,
        const double alpha,
        const int numScenarios
    ) {
        int w = get_group_id(0);
    
        if (w >= numScenarios)
            return;
    
        int tid = get_local_id(0);
        int localSize = get_local_size(0);
    
        long matSize = (long)n * (long)n;
    
        __global const double* cost = costs + (long)w * matSize;
        __global const double* flow = flows + (long)w * matSize;
        __global double* d = dmat + (long)w * p * n;
    
        // ============================================================
        // Etapa 1: calcular d[k][l]
        //
        // d[k][l] é o menor custo do hub s[k] até o nó s[l],
        // usando um hub intermediário s[m], com desconto alpha
        // no trecho entre hubs.
        // ============================================================
        int dSize = p * n;
    
        for (int idx = tid; idx < dSize; idx += localSize) {
            int k = idx / n;
            int l = idx % n;
    
            int u = s[k];
            int v = s[l];
    
            double best = GPU_INF;
    
            for (int m = 0; m < p; ++m) {
                int hubM = s[m];
    
                double c1 = directCost(u, hubM, cost, isHub, n);
                double c2 = directCost(hubM, v, cost, isHub, n);
    
                double candidate = alpha * c1 + c2;
    
                if (candidate < best)
                    best = candidate;
            }
    
            d[idx] = best;
        }
    
        barrier(CLK_GLOBAL_MEM_FENCE);
    
        // ============================================================
        // Etapa 2: calcular o custo total do cenário.
        //
        // Para cada par de posições (i, j), calcula:
        //
        // CM[s[i]][s[j]] =
        //     min_k { custo direto s[i] -> s[k] + d[k][j] }
        //
        // e acumula:
        //
        // CM[s[i]][s[j]] * fluxo[s[i]][s[j]]
        // ============================================================
        double localSum = 0.0;
    
        int totalPairs = n * n;
    
        for (int idx = tid; idx < totalPairs; idx += localSize) {
            int i = idx / n;
            int j = idx % n;
    
            int u = s[i];
            int v = s[j];
    
            double best = GPU_INF;
    
            for (int k = 0; k < p; ++k) {
                int hubK = s[k];
    
                double c1 = directCost(u, hubK, cost, isHub, n);
                double dkj = d[k * n + j];
    
                double candidate = c1 + dkj;
    
                if (candidate < best)
                    best = candidate;
            }
    
            double f = flow[u * n + v];
    
            localSum += best * f;
        }
    
        // ============================================================
        // Redução no work-group para somar o custo total do cenário.
        // ============================================================
        __local double reduction[256];
    
        reduction[tid] = localSum;
        barrier(CLK_LOCAL_MEM_FENCE);
    
        for (int stride = localSize / 2; stride > 0; stride >>= 1) {
            if (tid < stride) {
                reduction[tid] += reduction[tid + stride];
            }
    
            barrier(CLK_LOCAL_MEM_FENCE);
        }
    
        if (tid == 0) {
            scenarioCosts[w] = reduction[0];
        }
    }
    )CL";
void checkCL(cl_int err, const std::string& msg) {
    if (err != CL_SUCCESS) {
        throw std::runtime_error(
            msg + " (erro OpenCL " + std::to_string(err) + ")"
        );
    }
}

struct OpenCLCache {
    bool initialized = false;

    cl_platform_id platform = nullptr;
    cl_device_id device = nullptr;
    cl_context context = nullptr;
    cl_command_queue queue = nullptr;
    cl_program program = nullptr;
    cl_kernel kernel = nullptr;

    cl_mem d_cost = nullptr;
    cl_mem d_flow = nullptr;
    cl_mem d_d = nullptr;
    cl_mem d_out = nullptr;
    cl_mem d_s = nullptr;
    cl_mem d_isHub = nullptr;

    int n = 0;
    int p = 0;
    int scenarios = 0;
    size_t localSize = 256;

    std::string instanceName;

    bool ready(const Instance& inst) const {
        return initialized &&
               instanceName == inst.name &&
               n == inst.n &&
               p == inst.p &&
               scenarios == static_cast<int>(inst.scenarios.size());
    }

    void clear() {
        if (kernel) {
            clReleaseKernel(kernel);
            kernel = nullptr;
        }

        if (program) {
            clReleaseProgram(program);
            program = nullptr;
        }

        if (d_cost) {
            clReleaseMemObject(d_cost);
            d_cost = nullptr;
        }

        if (d_flow) {
            clReleaseMemObject(d_flow);
            d_flow = nullptr;
        }

        if (d_d) {
            clReleaseMemObject(d_d);
            d_d = nullptr;
        }

        if (d_out) {
            clReleaseMemObject(d_out);
            d_out = nullptr;
        }

        if (d_s) {
            clReleaseMemObject(d_s);
            d_s = nullptr;
        }

        if (d_isHub) {
            clReleaseMemObject(d_isHub);
            d_isHub = nullptr;
        }

        if (queue) {
            clReleaseCommandQueue(queue);
            queue = nullptr;
        }

        if (context) {
            clReleaseContext(context);
            context = nullptr;
        }

        n = 0;
        p = 0;
        scenarios = 0;
        localSize = 256;
        instanceName.clear();
        initialized = false;
    }

    void prepare(const Instance& inst) {
        if (ready(inst))
            return;

        clear();

        if (inst.n <= 0 || inst.p <= 0 || inst.scenarios.empty()) {
            throw std::runtime_error("Instância inválida para OpenCL.");
        }

        cl_int err = CL_SUCCESS;

        cl_uint numPlatforms = 0;
        err = clGetPlatformIDs(0, nullptr, &numPlatforms);
        checkCL(err, "Falha ao consultar plataformas OpenCL");

        if (numPlatforms == 0) {
            throw std::runtime_error("Nenhuma plataforma OpenCL encontrada.");
        }

        err = clGetPlatformIDs(1, &platform, nullptr);
        checkCL(err, "Falha ao obter plataforma OpenCL");

        err = clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 1, &device, nullptr);

        if (err != CL_SUCCESS) {
            err = clGetDeviceIDs(
                platform,
                CL_DEVICE_TYPE_ALL,
                1,
                &device,
                nullptr
            );
        }

        checkCL(err, "Falha ao obter dispositivo OpenCL");

        context = clCreateContext(
            nullptr,
            1,
            &device,
            nullptr,
            nullptr,
            &err
        );

        checkCL(err, "Falha ao criar contexto OpenCL");

        queue = clCreateCommandQueue(context, device, 0, &err);
        checkCL(err, "Falha ao criar fila de comandos OpenCL");
        
        program = clCreateProgramWithSource(
            context,
            1,
            (&kernelSource),
            nullptr,
            &err
        );

        checkCL(err, "Falha ao criar programa OpenCL");

        err = clBuildProgram(program, 1, &device, "-cl-std=CL1.2", nullptr, nullptr);

        if (err != CL_SUCCESS) {
            size_t logSize = 0;

            clGetProgramBuildInfo(
                program,
                device,
                CL_PROGRAM_BUILD_LOG,
                0,
                nullptr,
                &logSize
            );

            std::vector<char> log(logSize);

            clGetProgramBuildInfo(
                program,
                device,
                CL_PROGRAM_BUILD_LOG,
                logSize,
                log.data(),
                nullptr
            );

            std::string msg(log.begin(), log.end());

            throw std::runtime_error(
                "Falha ao compilar kernel OpenCL: " + msg
            );
        }

        kernel = clCreateKernel(program, "scenarioCostsKernel", &err);
        checkCL(err, "Falha ao criar kernel OpenCL");

        size_t maxLocal = 0;

        err = clGetKernelWorkGroupInfo(
            kernel,
            device,
            CL_KERNEL_WORK_GROUP_SIZE,
            sizeof(maxLocal),
            &maxLocal,
            nullptr
        );

        if (err != CL_SUCCESS || maxLocal == 0) {
            maxLocal = 1;
        }

        localSize = 256;

        while (localSize > maxLocal) {
            localSize >>= 1;
        }

        if (localSize == 0) {
            localSize = 1;
        }

        n = inst.n;
        p = inst.p;
        scenarios = static_cast<int>(inst.scenarios.size());
        instanceName = inst.name;

        const size_t matSize =
            static_cast<size_t>(n) * static_cast<size_t>(n);

        const size_t costBytes =
            matSize * sizeof(double) * static_cast<size_t>(scenarios);

        const size_t flowBytes =
            matSize * sizeof(double) * static_cast<size_t>(scenarios);

        const size_t dBytes =
            static_cast<size_t>(scenarios) *
            static_cast<size_t>(p) *
            static_cast<size_t>(n) *
            sizeof(double);

        d_cost = clCreateBuffer(
            context,
            CL_MEM_READ_ONLY,
            costBytes,
            nullptr,
            &err
        );

        checkCL(err, "Falha ao alocar matriz de custos na GPU OpenCL");

        d_flow = clCreateBuffer(
            context,
            CL_MEM_READ_ONLY,
            flowBytes,
            nullptr,
            &err
        );

        checkCL(err, "Falha ao alocar matriz de fluxo na GPU OpenCL");

        d_d = clCreateBuffer(
            context,
            CL_MEM_READ_WRITE,
            dBytes,
            nullptr,
            &err
        );

        checkCL(err, "Falha ao alocar matriz auxiliar d na GPU OpenCL");

        d_out = clCreateBuffer(
            context,
            CL_MEM_READ_WRITE,
            sizeof(double) * static_cast<size_t>(scenarios),
            nullptr,
            &err
        );

        checkCL(err, "Falha ao alocar saída de custos na GPU OpenCL");

        d_s = clCreateBuffer(
            context,
            CL_MEM_READ_ONLY,
            sizeof(int) * static_cast<size_t>(n),
            nullptr,
            &err
        );

        checkCL(err, "Falha ao alocar solução na GPU OpenCL");

        d_isHub = clCreateBuffer(
            context,
            CL_MEM_READ_ONLY,
            sizeof(unsigned char) * static_cast<size_t>(n),
            nullptr,
            &err
        );

        checkCL(err, "Falha ao alocar isHub na GPU OpenCL");

        for (int w = 0; w < scenarios; ++w) {
            if (inst.scenarios[w].cost.data.size() != matSize) {
                clear();
                throw std::runtime_error(
                    "Matriz de custo com tamanho inválido."
                );
            }

            if (inst.scenarios[w].flow.data.size() != matSize) {
                clear();
                throw std::runtime_error(
                    "Matriz de fluxo com tamanho inválido."
                );
            }

            checkCL(
                clEnqueueWriteBuffer(
                    queue,
                    d_cost,
                    CL_TRUE,
                    static_cast<size_t>(w) * matSize * sizeof(double),
                    matSize * sizeof(double),
                    inst.scenarios[w].cost.data.data(),
                    0,
                    nullptr,
                    nullptr
                ),
                "Falha ao copiar custos para GPU OpenCL"
            );

            checkCL(
                clEnqueueWriteBuffer(
                    queue,
                    d_flow,
                    CL_TRUE,
                    static_cast<size_t>(w) * matSize * sizeof(double),
                    matSize * sizeof(double),
                    inst.scenarios[w].flow.data.data(),
                    0,
                    nullptr,
                    nullptr
                ),
                "Falha ao copiar fluxos para GPU OpenCL"
            );
        }

        initialized = true;
    }

    ~OpenCLCache() {
        clear();
    }
};

std::mutex openCLMutex;
OpenCLCache openCLCache;

} // namespace

std::vector<double> computeScenarioCostsOpenCL(
    const Instance& inst,
    const std::vector<int>& s
) {
    std::lock_guard<std::mutex> lock(openCLMutex);

    if (inst.scenarios.empty())
        return {};

    if (static_cast<int>(s.size()) != inst.n)
        throw std::runtime_error("Solução inválida para avaliação OpenCL.");

    openCLCache.prepare(inst);

    const int n = openCLCache.n;
    const int p = openCLCache.p;
    const int scenarios = openCLCache.scenarios;

    checkCL(
        clEnqueueWriteBuffer(
            openCLCache.queue,
            openCLCache.d_s,
            CL_TRUE,
            0,
            sizeof(int) * static_cast<size_t>(n),
            s.data(),
            0,
            nullptr,
            nullptr
        ),
        "Falha ao copiar solução para GPU OpenCL"
    );

    std::vector<unsigned char> isHub(n, 0);

    for (int i = 0; i < p; ++i) {
        const int node = s[i];

        if (node >= 0 && node < n)
            isHub[node] = 1;
    }

    checkCL(
        clEnqueueWriteBuffer(
            openCLCache.queue,
            openCLCache.d_isHub,
            CL_TRUE,
            0,
            sizeof(unsigned char) * static_cast<size_t>(n),
            isHub.data(),
            0,
            nullptr,
            nullptr
        ),
        "Falha ao copiar isHub para GPU OpenCL"
    );

    cl_int err = CL_SUCCESS;

    err = clSetKernelArg(
        openCLCache.kernel,
        0,
        sizeof(cl_mem),
        &openCLCache.d_cost
    );
    checkCL(err, "Falha ao definir argumento 0 do kernel OpenCL");

    err = clSetKernelArg(
        openCLCache.kernel,
        1,
        sizeof(cl_mem),
        &openCLCache.d_flow
    );
    checkCL(err, "Falha ao definir argumento 1 do kernel OpenCL");

    err = clSetKernelArg(
        openCLCache.kernel,
        2,
        sizeof(cl_mem),
        &openCLCache.d_s
    );
    checkCL(err, "Falha ao definir argumento 2 do kernel OpenCL");

    err = clSetKernelArg(
        openCLCache.kernel,
        3,
        sizeof(cl_mem),
        &openCLCache.d_isHub
    );
    checkCL(err, "Falha ao definir argumento 3 do kernel OpenCL");

    err = clSetKernelArg(
        openCLCache.kernel,
        4,
        sizeof(cl_mem),
        &openCLCache.d_d
    );
    checkCL(err, "Falha ao definir argumento 4 do kernel OpenCL");

    err = clSetKernelArg(
        openCLCache.kernel,
        5,
        sizeof(cl_mem),
        &openCLCache.d_out
    );
    checkCL(err, "Falha ao definir argumento 5 do kernel OpenCL");

    cl_int nArg = n;
    cl_int pArg = p;
    cl_double alphaArg = inst.alpha;
    cl_int scenariosArg = scenarios;

    err = clSetKernelArg(
        openCLCache.kernel,
        6,
        sizeof(cl_int),
        &nArg
    );
    checkCL(err, "Falha ao definir argumento 6 do kernel OpenCL");

    err = clSetKernelArg(
        openCLCache.kernel,
        7,
        sizeof(cl_int),
        &pArg
    );
    checkCL(err, "Falha ao definir argumento 7 do kernel OpenCL");

    err = clSetKernelArg(
        openCLCache.kernel,
        8,
        sizeof(cl_double),
        &alphaArg
    );
    checkCL(err, "Falha ao definir argumento 8 do kernel OpenCL");

    err = clSetKernelArg(
        openCLCache.kernel,
        9,
        sizeof(cl_int),
        &scenariosArg
    );
    checkCL(err, "Falha ao definir argumento 9 do kernel OpenCL");

    const size_t localSize = openCLCache.localSize;
    const size_t globalSize = static_cast<size_t>(scenarios) * localSize;

    err = clEnqueueNDRangeKernel(
        openCLCache.queue,
        openCLCache.kernel,
        1,
        nullptr,
        &globalSize,
        &localSize,
        0,
        nullptr,
        nullptr
    );

    checkCL(err, "Falha ao lançar kernel OpenCL");

    err = clFinish(openCLCache.queue);
    checkCL(err, "Falha na sincronização OpenCL");

    std::vector<double> scenarioCosts(scenarios);

    checkCL(
        clEnqueueReadBuffer(
            openCLCache.queue,
            openCLCache.d_out,
            CL_TRUE,
            0,
            sizeof(double) * static_cast<size_t>(scenarios),
            scenarioCosts.data(),
            0,
            nullptr,
            nullptr
        ),
        "Falha ao copiar custos de cenário da GPU OpenCL"
    );

    return scenarioCosts;
}