#ifndef TESTS_H
#define TESTS_H

#include<vector>
#include "common_types.h"
#include "Instance.h"

class tests{
    public:
        template<typename K> 
        static double get_mean_time(K meta, const Instance& inst, unsigned seed, int n=1);
        template<typename K> 
        static double measure_time(K meta, const Instance& inst, unsigned seed);
        static double mean(const std::vector<double>& vec);
        static bool validate(const Solution& s, const Instance& inst);

        static void visualize_solution(const Solution& s,const Instance& inst,bool imprimirBase1 = true);
        static void visualize_scenarios(const Solution& s,const Instance& inst,bool imprimirBase1 = true);
};

#endif