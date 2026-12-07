#ifndef FOEVAL_GPU_CUH
#define FOEVAL_GPU_CUH

#include <vector>
#include "Instance.h"

std::vector<double> computeScenarioCostsCUDA(
    const Instance& inst,
    const std::vector<int>& s
);

#endif