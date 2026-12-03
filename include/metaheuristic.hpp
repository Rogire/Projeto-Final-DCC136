#ifndef METAHEURISTC_H
#define METAHEURISTC_H
#include "Instance.h"
#include "include_headers.hpp"

struct Result{
  Solution bestSolution;
  double bestCost;
  long evaluations;
  double timeSeconds;
};

class Metaheuristic {
public:
    virtual ~Metaheuristic() = default;
    virtual Result solve(const Instance& inst, unsigned seed) = 0;
    virtual double bestCost() const = 0;
    virtual const Solution& bestSolution() const = 0;
};
#endif
