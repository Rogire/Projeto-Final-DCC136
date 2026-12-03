#ifndef DE_H
#define DE_H

#include "Instance.h"
#include "include_headers.hpp"
#include "metaheuristic.hpp"

class DE : public Metaheuristic{
    public:
        void solve(const Instance& instances);
        //operators
        void mutate(const Population& Pop);
        //structures
        Population generation;
        Solution mutation;
};

#endif