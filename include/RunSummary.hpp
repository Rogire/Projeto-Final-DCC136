#ifndef RUN_SUMMARY_HPP
#define RUN_SUMMARY_HPP

#include "DE.hpp"
#include "AG.hpp"
#include "tests.hpp"
#include "common_types.h"

namespace RunParallel {

    inline RunSummary execute_de_ag(const Instance& inst, unsigned seed){
        RunSummary summary;
        summary.seed = seed;

        DE de;
        summary.de = de.solve(inst, seed);
        AG ag(de.elite(5), 10,200);
        summary.ag = ag.solve(inst, seed);
        return summary;
    }
        
    inline void print_run_summary(const RunSummary& summary, const Instance& inst) {
        std::cout << "--------------------------------------------------\n";
        std::cout << "Instância: " << inst.name
                  << " | seed = " << summary.seed << "\n";
    
        std::cout << "DE: avaliações = " << summary.de.evaluations
                  << ", tempo = " << summary.de.timeSeconds << "s"
                  << ", FO = " << summary.de.bestCost << "\n";
    
        std::cout << "AG: avaliações = " << summary.ag.evaluations
                  << ", tempo = " << summary.ag.timeSeconds << "s"
                  << ", FO = " << summary.ag.bestCost << "\n";
    
        if (!summary.de.bestSolution.empty() &&
            tests::validate(summary.de.bestSolution, inst)) {
            std::cout << "Hubs DE (base 1): ";
            for (int i = 0; i < inst.p; ++i) {
                std::cout << summary.de.bestSolution[i] + 1;
                if (i + 1 < inst.p) std::cout << ", ";
            }
            std::cout << "\n";
        }
    
        if (!summary.ag.bestSolution.empty() &&
            tests::validate(summary.ag.bestSolution, inst)) {
            std::cout << "Hubs AG (base 1): ";
            for (int i = 0; i < inst.p; ++i) {
                std::cout << summary.ag.bestSolution[i] + 1;
                if (i + 1 < inst.p) std::cout << ", ";
            }
            std::cout << "\n";
        }
    }
}

#endif // RUN_SUMMARY_HPP