#include "../include/Instance.h"
#include "../include/tests.hpp"
#include "../include/FOeval.hpp"
#include "../include/DE.hpp"

#include <numeric>
#include <iostream>
#include <string>

#define INSTANCES_PATH "instances/"

void run(const Solution& sol, const Instance& inst){
    if(!tests::validate(sol, inst))
    {
        std::cerr<<"Solução inviável";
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
