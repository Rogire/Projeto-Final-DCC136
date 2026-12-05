#ifndef METAHEURISTC_H
#define METAHEURISTC_H

#include "common_types.h"
#include "Instance.h"
struct Result{
  Solution bestSolution;
  double bestCost;
  long evaluations;
  double timeSeconds;
};

class Metaheuristic {
public:
    Metaheuristic() = default;
    virtual ~Metaheuristic() = default;
    virtual Result solve(const Instance& inst, unsigned seed) = 0;
    virtual double bestCost() const = 0;
    virtual const Solution& bestSolution() const = 0;
};
#endif
