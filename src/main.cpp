#include "../include/Instance.h"
#include "../include/tests.hpp"
#include "../include/FOeval.hpp"

#include <numeric>
#include <iostream>
#include <string>

#define INSTANCES_PATH "instances/"

void run(const Solution& sol, const Instance& inst){
    if(!tests::validate(sol, inst))
    {
        std::cerr<<"Solução inviável";
<<<<<<< HEAD
        exit(-1);
    }

    tests::visualize_solution(sol, inst);

    FOeval ev;
    double fo = ev.evaluate(sol, inst);
    std::cout << "Função Objetivo \n";
    std::cout << "FO = " << fo << "\n";
}

int main() {
    Instance inst("CAB-High10");

    inst.p     = 5;
    inst.alpha = 0.4;
    inst.beta  = 0.8;

    if(!inst.loadStochasticFile(inst, std::string(INSTANCES_PATH)+"CAB-High10.txt", /*nc=*/10, /*n=*/25)){
        std::cout << "Falha ao carregar arquivo.\n";
        exit(-1);
    }

    DE de;
    Result r = de.solve(inst, 42);
    std::cout << "DE: avaliações = " << r.evaluations << ", tempo = " << r.timeSeconds << "s\n";
    run(r.bestSolution, inst);

    return 0;
}
=======
        exit(-1);        
    }

    tests::visualize_solution(sol, inst);
    tests::visualize_scenarios(sol, inst);
    
    FOeval ev; 
    double fo = ev.evaluate(sol, inst);
    std::cout << "Função Objetivo \n";
    std::cout << "FO = " << fo << "\n";
}

int main(int argc, char** argv) {
    Instance inst("CAB-High10");

    inst.p     = 5;
    inst.alpha = 0.4;
    inst.beta  = 0.8;

    std::cout << "Iniciando teste da instância\n";

    if(!inst.loadStochasticFile(inst,std::string(INSTANCES_PATH)+"/CAB-High10.txt", /*n=*/25, /*nc=*/10)){
        std::cout << "Falha ao carregar arquivo.\n";
        exit(-1);
    }
    
    Solution sol(inst.n);
    std::iota(sol.begin(), sol.end(),0);
    
    std::cout<<"Solução de exemplo:\n";
    run(sol,inst);
    
    return 0;
}
>>>>>>> b62108fbd0aac69fd259e3c3e236655d5a4b561b
