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