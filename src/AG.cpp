#include "../include/AG.hpp"
#include "FOeval.hpp"
#include "Instance.h"
#include "common_types.h"

#include <cstddef>
#include <random>
#include <algorithm>
#include <chrono>

Result AG::solve(const Instance& inst, unsigned seed){
    rng.seed(seed);
    Population subpop = selection(this->initial_subpop, this->nfilter);
    FOeval fo;
    size_t best_index = 0, worst_index = 0;
    Solution best_solution = subpop[best_index];
    
    std::vector<double> costs(subpop.size());
    for (size_t i = 0; i < subpop.size(); ++i) 
        costs[i] = fo.evaluate(subpop[i], inst);

    double best_cost = costs[best_index];

    auto start = std::chrono::steady_clock::now();
    for(int i{0};i<this->nits;++i){
        for(size_t j{0};j<subpop.size();++j){
            Solution selected = crossover(subpop[j], subpop[(j+1) % subpop.size()]);
            mutate(selected, this->mutationRate);
            double selectedCost = fo.evaluate(selected, inst);

            if(selectedCost < costs[j]){
                best_index = j;
                subpop[j] = selected;  
                costs[j] = selectedCost;
            }
            else if(selectedCost > costs[worst_index])  worst_index = j;
            
            if(selectedCost < best_cost)
            {
                best_cost = selectedCost;
                best_solution = selected;
            }
            if (selectedCost < costs[worst_index]) {
                subpop[worst_index] = selected;
                costs[worst_index] = selectedCost;
            }
        }
    }
    auto end = std::chrono::steady_clock::now();
    std::chrono::duration<double> time = std::chrono::duration_cast<std::chrono::seconds>(end - start);

    Result r;
    r.bestSolution = best_solution;
    r.bestCost = best_cost;
    r.evaluations = fo.evaluations();
    r.timeSeconds = time.count();
    return r;
}

//n = 8
//p = 3
//  *  *  *
// |1| 2  5  6 |9| 8  12  |11|
// |1| 3  4 7 |9| 10 |11| 13
// hubs: 1,2,5 ; hubs = 1,3,4
// Não hubs: 6,8,9,12,11 ; não hubs = 7,9,10,11,13
// iguais: 1, 9, 11
//diferentes: 2, 5, 3, 4, 6, 8, 12, 10, 13

//filho:
// * * *
// 1 9 11 [sorteio de n-tamanho(iguais) nos diferentes]

Solution AG::crossover(const Instance& instance, Solution p1, Solution p2){
    std::vector<int> dif;
    std::vector<int> eq, newsol(instance.n);
    
    for(size_t i{0}; i<instance.n;++i){
        if(p1[i] == p2[i])  eq.push_back(p1[i]);
        else    dif.push_back(p1[i]);
    }

    for(size_t i{0}; i<instance.n;++i){
        if(i<eq.size())
            newsol[i] = eq[i];
        else{
            auto it = dif.begin();
            std::advance(it, dist(rng) * dif.size());
            newsol[i] = *it;
            dif.erase(it);
        }
    }

    return newsol;
}

Population AG::selection(const Instance& instance, Population& pop, int n){
    FOeval fo;
    std::sort(pop.begin(), pop.end(), [&](const Solution& a, const Solution& b){
        return fo.evaluate(a, instance) < fo.evaluate(b, instance);
    });
    
    Population selected;
    for(size_t i{0};i<(size_t)n;++i)  selected.push_back(pop[i]);
    return selected;
}

template<typename K>
void swap(K& a, K& b)
{
    K temp =a;
    a=b;
    b=temp;
}

void AG::mutate(Solution& s, double mutationRate, int nswaps){
    int swaps=0;
    for(size_t i{0};i<s.size();++i){
        if((dist(rng)/(double)RAND_MAX) < mutationRate){
            size_t j = dist(rng) % s.size();
            swap(s[i], s[j]);
        }
        if(swaps >= nswaps) return;
    }
}