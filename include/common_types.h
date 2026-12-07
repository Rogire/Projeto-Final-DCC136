#ifndef COMMON_TYPES
#define COMMON_TYPES

#include "Instance.h"
#include <vector>
using Solution = std::vector<int>;
using Population = std::vector<Solution>;
using Test_Sequence = std::vector<Instance>;

struct Result{
  Solution bestSolution;
  double bestCost;
  long evaluations;
  double timeSeconds;
};

struct RunSummary{
    unsigned seed = 0;
    Result de;
    Result ag;
};

#endif