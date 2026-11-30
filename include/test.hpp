#ifndef TEST_H
#define TEST_H

#include <chrono>
#include <vector>
#include "algorithms.hpp"

class test_algorithm{
    public:
        double static mean(std::vector<double>* vec){
            double sum{0};
            for(double i : *vec)
                sum+=i;
            return sum/static_cast<int>(vec->size());
        }
        
        template<typename K>
        double static test(algorithms<K> func, int n=1){
            std::vector<double>* measures;
            for(int i{0};i<n;i++)
            {
                auto start = std::chrono::high_resolution_clock::now();
                func.solve();
                auto end = std::chrono::high_resolution_clock::now();    
                double time = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
                measures->push_back(time);
            }
            
            return mean(measures);
        }
};

#endif