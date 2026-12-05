#ifndef AG_H
#define AG_H

#include "Instance.h"
#include "common_types.h"
#include "metaheuristic.hpp"
#include "FOeval.hpp"

class AG: public Metaheuristic {
    public:
        AG(Population initial_subpop, Instance inst): initial_subpop(initial_subpop), instance(inst){};
        // algorithm
        Result run(int nfilter, int nits, double mutationRate);

        //Operators
        Solution crossover(Solution p1, Solution p2);
        Population selection(Population& pop, int n);
        void mutate(Solution& s, double mutationRate);
        bool better(const Solution& olds, const Solution& news);
        
        //Structures
        Population initial_subpop;
        Instance instance;
        Solution solution;
};

#endif
