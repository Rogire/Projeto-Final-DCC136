#include "../include/AG.hpp"
#include "include_headers.h"
#include <cstddef>

Result AG::run(int nfilter, int nits, double mutationRate){
    Population filtered = selection(this->initial_subpop, nfilter);
    for(int i{0};i<nits;++i){
        for(size_t j{0};j<filtered.size();++j){
            
        }
    }
}

Solution AG::crossover(Solution p1, Solution p2){
    // Implementation for crossover
}

Population AG::selection(Population& pop, int n){
    // Implementation for selection
}

void AG::mutate(Solution& s, double mutationRate){
    // Implementation for mutation
}

bool AG::better(const Solution& olds, const Solution& news){
    // Implementation for better
}
