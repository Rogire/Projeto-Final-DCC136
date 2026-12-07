#ifndef TESTS_H
#define TESTS_H

#include "DE.hpp"
#include "AG.hpp"
#include <filesystem>
#include <vector>
#include <string>
#include <utility>
#include <regex>
#include <stdexcept>
#include <iostream>

#include "common_types.h"
#include "Instance.h"

class tests{
    public:
        static bool validate(const Solution& s, const Instance& inst);
        static void run_tests(int n);
        static void run_tests_parallel(int n);
    
        static void visualize_solution(const Solution& s,const Instance& inst,bool imprimirBase1 = true);
        static void visualize_scenarios(const Solution& s,const Instance& inst,bool imprimirBase1 = true);
    private:
        static Test_Sequence load_test_sequence(const std::string& path);
        static std::vector<std::pair<std::string, int>> getInstanceFiles(const std::string& dirPath = "samples");
        static void run(const Instance& inst, unsigned seed, bool write=false);
        static void test(const Solution& sol, const Instance& inst);
        static void write_results(const std::string& alg, const Result& r, const Instance& inst);
};

#endif