#ifndef DE_H
#define DE_H

#include "Instance.h"
#include "include_headers.h"
#include "metaheuristic.hpp"
#include "FOeval.hpp"
#include <random>

class DE : public Metaheuristic{
    public:
        DE(int np=50, int gens=200, double f=0.5, double cr=0.9);
        Result solve(const Instance& inst, unsigned seed) override;
        double bestCost() const override {return best.bestCost;};
        const Solution& bestSolution() const override {return best.bestSolution;};
        Population elite(int m) const;

    private:
        int popSize, generations;
        double F, CR;
        int p=0;
        std::vector<std::vector<double>> pop;
        std::vector<double> cost;
        Result best;
        FOeval fo;
        std::mt19937 rng;

        void initialPopulation(const Instance& inst);
        std::vector<double> mutate(int i);
        std::vector<double> crossover(const std::vector<double>& x, const std::vector<double>& v);
        Solution decode(const std::vector<double>& x) const;
        void evaluate(int i, const std::vector<double>& x, const Instance& inst);
};

#endif
