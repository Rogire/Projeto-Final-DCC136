#include "../include/tests.hpp"

double tests::mean(const std::vector<double>& vec){
    double sum{0};
    for(double i : vec)
        sum+=i;
    return sum/static_cast<int>(vec.size());
}

template <typename K>
double tests::measure_time(K func, int n){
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

void tests::visualize_solution(const Solution& s,const Instance& inst,bool imprimirBase1) {
    if(static_cast<int>(s.size()) != inst.n) {
        throw std::invalid_argument(
            "A solução deve conter exatamente n posições."
        );
    }

    int offset = imprimirBase1 ? 1 : 0;

    std::cout << "=================================\n";
    std::cout << "Instância: " << inst.name << "\n";
    std::cout << "n = " << inst.n << "\n";
    std::cout << "p = " << inst.p << "\n";
    std::cout << "alpha = " << inst.alpha << "\n";
    std::cout << "beta = " << inst.beta << "\n";
    std::cout << "Cenários = " << inst.scenarios.size() << "\n";

    std::cout << "Hubs ativos: ";
    for (int i = 0; i < inst.p; ++i) {
        std::cout << s[i] + offset;
        if (i + 1 < inst.p) std::cout << ", ";
    }
    std::cout << "\n";

    std::cout << "Não hubs: ";
    for (int i = inst.p; i < inst.n; ++i) {
        std::cout << s[i] + offset;
        if (i + 1 < inst.n) std::cout << ", ";
    }
    std::cout << "\n";

    std::cout << "Vetor solução completo: ";
    for (int i = 0; i < inst.n; ++i) {
        std::cout << s[i] + offset;
        if (i + 1 < inst.n) std::cout << ", ";
    }
    std::cout << "\n";
    std::cout << "=================================\n";
}

void tests::visualize_scenarios(const Solution& s,const Instance& inst,bool imprimirBase1){
    if (!validate(s, inst))
            throw std::invalid_argument("Solução inválida.");
    
        int offset = imprimirBase1 ? 1 : 0;
    
        std::cout << "Instância: " << inst.name << "\n";
        std::cout << "n = " << inst.n
                  << ", p = " << inst.p
                  << ", cenários = " << inst.scenarios.size() << "\n";
    
        std::cout << "Hubs ativos: ";
        for (int i = 0; i < inst.p; ++i) {
            std::cout << s[i] + offset;
            if (i + 1 < inst.p) std::cout << ", ";
        }
        std::cout << "\n\n";
    
        for (std::size_t w = 0; w < inst.scenarios.size(); ++w) {
            std::cout << "Cenário " << w << "\n";
            std::cout << "  prob = " << inst.scenarios[w].prob << "\n";
            std::cout << "  hubs avaliados = ";
    
            for (int i = 0; i < inst.p; ++i) {
                std::cout << s[i] + offset;
                if (i + 1 < inst.p) std::cout << ", ";
            }
    
            std::cout << "\n";
        }
}

bool tests::validate(const Solution &s, const Instance &inst){
    if (static_cast<int>(s.size()) != inst.n) return false;
    std::vector<bool> visto(inst.n, false);
    for (int node : s) {
        if(node < 0 || node >= inst.n)  return false;
        if(visto[node]) return false;
        visto[node] = true;
    }
    
    return true;
}