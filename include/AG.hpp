#ifndef AG_H
#define AG_H

#include "include_headers.hpp"
#include "metaheuristic.hpp"

using namespace std;
class AG: public Metaheuristic {
    public:
        void solve();
        //Operators
        Solution crossover(Solution p1, Solution p2);
        //Structures
        Population initial_subpop;
        Solution solution;
};

#endif
