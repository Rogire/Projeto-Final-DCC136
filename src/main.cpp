#include "../include/Instance.h"
#include "../include/tests.hpp"
#include "../include/FOeval.hpp"
#include "../include/DE.hpp"
#include "../include/AG.hpp"
#include "common_types.h"

#include <iostream>
#include <string>

#define INSTANCES_PATH "instances/"

void test(const Solution& sol, const Instance& inst){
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

void run(const Instance& inst, unsigned seed){
    DE de;
    Result r = de.solve(inst, seed);
    Population pop = de.getPopulation();

    AG ag(pop,(int)inst.n*0.5,200);
    Result r2 = ag.solve(inst, seed);

    std::cout << "DE: avaliações = " << r.evaluations << ", tempo = " << r.timeSeconds << "s\n";
    std::cout << "AG: avaliações = " << r2.evaluations << ", tempo = " << r2.timeSeconds << "s\n";

    std::cout<<"Solução DE:\n";
    test(r.bestSolution, inst);
    std::cout<<"Solução AG:\n";
    test(r2.bestSolution, inst);
    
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

    std::cout<<"Executando metaheurísticas:\n";
    run(inst,42);
    return 0;
}
