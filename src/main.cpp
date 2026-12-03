#include "../include/Instance.h"
#include "../include/FOeval.hpp"

#include "../include/AG.hpp"
#include "../include/DE.hpp"

#include "../include/include_headers.hpp"

#define INSTANCES_PATH "instances/"

int main(int argc, char** argv) {
    Instance inst("CAB-High10");

    inst.p     = 5;
    inst.alpha = 0.4;
    inst.beta  = 0.8;

    std::cout << "Iniciando teste da instância\n";

    if(!inst.loadStochasticFile(inst,string(INSTANCES_PATH)+"/CAB-High10.txt", /*n=*/25, /*nc=*/10)){
        std::cout << "Falha ao carregar arquivo.\n";
        exit(-1);
    }
    std::vector<int> sol(inst.n);
    std::iota(sol.begin(), sol.end(), 0);

    FOeval ev; 
    double fo = ev.evaluate(sol, inst);
    std::cout << "FO = " << fo << "\n";

    return 0;
}