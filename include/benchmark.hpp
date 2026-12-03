#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "include_headers.hpp"
class benchmark{
    public:
        double mean(const std::vector<double>& vec){
            double sum{0};
            for(double i : vec)
                sum+=i;
            return sum/static_cast<int>(vec.size());
        }
        
        template<typename K>
        
        double measure_time(K func, int n=1){
            std::vector<double> measures;
            for(int i{0};i<n;i++)
            {
                auto start = std::chrono::steady_clock::now();
                func.solve();
                auto end = std::chrono::steady_clock::now();    
                double time = std::chrono::duration_cast<std::chrono::seconds>(end - start).count();
                measures.push_back(time);
            }
            
            return mean(measures);
        }
};

#endif