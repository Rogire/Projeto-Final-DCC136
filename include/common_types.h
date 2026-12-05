#ifndef COMMON_TYPES
#define COMMON_TYPES

#include <vector>
using Solution = std::vector<int>;
using Population = std::vector<Solution>;

struct Result{
  Solution bestSolution;
  double bestCost;
  long evaluations;
  double timeSeconds;
};

#endif