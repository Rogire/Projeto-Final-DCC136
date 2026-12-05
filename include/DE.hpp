#ifndef DE_H
#define DE_H

#include "Instance.h"
#include "metaheuristic.hpp"

class DE : public Metaheuristic{
    public:
        Result solve(const Instance& inst, unsigned seed);
        //operators
        void mutate(const Population& Pop);
        //structures
        Population generation;
        Solution mutation;
};

#endif