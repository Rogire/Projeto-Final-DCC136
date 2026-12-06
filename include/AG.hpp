#ifndef AG_HPP
#define AG_HPP

#include "common_types.h"
#include "metaheuristic.hpp"
#include "Instance.h"
#include "FOeval.hpp"
#include <random>

class FOeval;

class AG : public Metaheuristic {
public:
    AG(Population initialSubpop,
       int filterSize,
       int generations=10,
       double mutationProbability=0.7,
       double greedyAlpha=0.5)
        : initial_subpop(std::move(initialSubpop)),
          nfilter(filterSize),
          nits(generations),
          mutationRate(mutationProbability),
          greedyAlpha(greedyAlpha) {}

    Result solve(const Instance& inst, unsigned seed) override;
    Solution crossover(const Instance& inst, const Solution& p1, const Solution& p2);

    void mutate(Solution& s, const Instance& inst);

private:
    Population initial_subpop;

    int nfilter;
    int nits;
    double mutationRate;
    double greedyAlpha;

    std::mt19937 rng;
    Solution greedyOrder;

    void buildGreedyOrder(const Instance& inst, FOeval& fo);
    Population selectBest(const Instance& inst, const Population& pop, int n, FOeval& fo);
    Population buildSubpopulation(const Instance& inst, const Population& seeds);
    double bestCost() const override{
        return 0.0;
    }
    const Solution& bestSolution() const override{
        static Solution dummy;
        return dummy;
    }
};

#endif