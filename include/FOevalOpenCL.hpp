#ifndef FOEVAL_OPENCL_HPP
#define FOEVAL_OPENCL_HPP

#include <vector>
#include "Instance.h"

std::vector<double> computeScenarioCostsOpenCL(
    const Instance& inst,
    const std::vector<int>& s
);

#endif