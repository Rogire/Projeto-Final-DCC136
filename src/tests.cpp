#include "../include/tests.hpp"
#include "RunSummary.hpp"
#include <cstddef>
#include <filesystem>

#include <future>
#include <thread>
#include <algorithm>

using namespace std;
void tests::visualize_solution(const Solution& s,const Instance& inst,bool imprimirBase1) {
    if(s.size() != inst.n) {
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

vector<pair<string, int>> tests::getInstanceFiles(const string& dirPath) {
    vector<pair<string, int>> instances;
    
    const std::regex pattern(R"(^(CAB|TR)-(High|Low)(\d+)\.txt$)");
    
    for (const auto& entry : filesystem::directory_iterator(dirPath)) {
        if (!entry.is_regular_file()) continue;
        
        std::string filename = entry.path().filename().string();
        std::smatch match;
        
        if (std::regex_match(filename, match, pattern)) {
            int numCenarios = std::stoi(match[3].str());
            instances.emplace_back(filename, numCenarios);
        } else {
            std::cerr << "[AVISO] Arquivo ignorado (padrão inválido): " << filename << "\n";
        }
    }
    
    return instances;
}

Test_Sequence tests::load_test_sequence(const std::string& path){
    Test_Sequence test_sequence;
    auto instance_files = getInstanceFiles(path);
    
    for (const auto& [filename, numCenarios] : instance_files) {
        if (numCenarios == 10) continue;
        bool tr = filename.rfind("TR", 0) == 0;
        size_t n = tr ? 81 : 25;
        // parâmetros do artigo de referência, para ter BKS e calcular o gap
        Instance inst(filename, tr ? 6 : 5, tr ? 0.9 : 0.4, 0.8, n);
        if (!inst.loadStochasticFile(inst, path + "/" + filename, (const size_t)numCenarios, n)) {
            std::cerr << "[ERRO] Falha ao carregar arquivo: " << filename << "\n";
            continue;
        }
        for (const char* b : {"0.8", "0.9"}) {
            inst.beta = std::stod(b);
            inst.name = filename + "_beta" + b;
            test_sequence.push_back(inst);
        }
    }
    
    return test_sequence;    
}

void tests::run_tests_parallel(int n) {
    std::string samples_dir = "instances/samples";
    std::string dirPath = std::filesystem::absolute(samples_dir).string();

    if (!std::filesystem::exists(samples_dir) ||
        !std::filesystem::is_directory(samples_dir)) {
        std::cerr << "[ERRO] Diretório de amostras não encontrado: "
                  << samples_dir << "\n";
        return;
    }

    Test_Sequence test_sequence = tests::load_test_sequence(samples_dir);

    const std::size_t totalRuns =
        static_cast<std::size_t>(std::max(0, n));

    if (totalRuns == 0)
        return;

    #if defined(USE_CUDA_FOEVAL) || defined(USE_OPENCL_FOEVAL)
        const std::size_t maxConcurrent = 1;
    #else
        const std::size_t maxConcurrent =
            std::max<std::size_t>(1, std::thread::hardware_concurrency());
    #endif
    
    for (const auto& inst : test_sequence) {
        std::cout << "=== Iniciando testes paralelos da instância: "
                  << inst.name << " ===\n";

        // Executa em lotes para não criar threads demais.
        for (std::size_t first = 0;
             first < totalRuns;
             first += maxConcurrent) {

            const std::size_t last =
                std::min(totalRuns, first + maxConcurrent);

            std::vector<std::future<RunSummary>> futures;
            futures.reserve(last - first);

            // Lança as tarefas DE + AG independentes.
            for (std::size_t i = first; i < last; ++i) {
                futures.push_back(
                    std::async(
                        std::launch::async,
                        [&inst, i]() {
                            return RunParallel::execute_de_ag(
                                inst,
                                static_cast<unsigned>(i)
                            );
                        }
                    )
                );
            }

            for (auto& future : futures) {
                RunSummary summary = future.get();

                RunParallel::print_run_summary(summary, inst);

                tests::write_results("DE", summary.de, inst);
                tests::write_results("AG", summary.ag, inst);
            }
        }
    }
};

void tests::run_tests(int n) {
    std::string samples_dir = "instances/samples";
    std::string dirPath = std::filesystem::absolute(samples_dir).string();
    if (!std::filesystem::exists(samples_dir) || !std::filesystem::is_directory(samples_dir)) {
        std::cerr << "[ERRO] Diretório de amostras não encontrado: " << samples_dir << "\n";
        return;
    }
    
    Test_Sequence test_sequence = tests::load_test_sequence(samples_dir);
    for (const auto& inst : test_sequence) {
        for(int i{0}; i < n; ++i) {
            std::cout << "Executando metaheurísticas para a instância: " << inst.name << ", execução " << (i + 1) << "/" << n << "\n";
            tests::run(inst, (unsigned)i, true);
        }
    }
}
void tests::test(const Solution& sol, const Instance& inst){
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

void tests::run(const Instance& inst, unsigned seed, bool write){
    DE de;
    Result r = de.solve(inst, seed);
    AG ag(de.elite(5), 10, 200);
    Result r2 = ag.solve(inst, seed);

    std::cout << "DE: avaliações = " << r.evaluations << ", tempo = " << r.timeSeconds << "s\n";
    std::cout << "AG: avaliações = " << r2.evaluations << ", tempo = " << r2.timeSeconds << "s\n";

    std::cout<<"Solução DE:\n";
    test(r.bestSolution, inst);
    std::cout<<"Solução AG:\n";
    test(r2.bestSolution, inst);

    if(write)
    {
        write_results("DE",r, inst);
        write_results("AG",r2, inst);
    }
}

void tests::write_results(const string& alg,const Result& r, const Instance& inst) {
    std::string OUTPUT_DIR = "tests/outputs";
    
    if (!std::filesystem::exists(OUTPUT_DIR)) {
        std::filesystem::create_directories(OUTPUT_DIR);
    }

    std::string csv_path = OUTPUT_DIR + "/" + inst.name + "_results.csv";
    
    bool file_exists = std::filesystem::exists(csv_path);
    std::ofstream out(csv_path, std::ios::app);
    
    if (!out.is_open()) {
        std::cerr << "[ERRO] Não foi possível abrir arquivo: " << csv_path << "\n";
        return;
    }

    if (!file_exists) {
        out << "instancia,alg,n,p,alpha,beta,cenarios,avaliacoes,tempo_s,melhor_custo\n";
    }

    out << inst.name << ","
        << alg << ","
        << inst.n << ","
        << inst.p << ","
        << std::fixed << std::setprecision(4) << inst.alpha << ","
        << std::fixed << std::setprecision(4) << inst.beta << ","
        << inst.scenarios.size() << ","
        << r.evaluations << ","
        << std::fixed << std::setprecision(6) << r.timeSeconds << ","
        << std::fixed << std::setprecision(4) << r.bestCost << "\n";

    out.close();

    std::ifstream in(csv_path);
    if (!in.is_open()) return;

    std::string line;
    std::getline(in, line);

    double sum_cost = 0.0;
    double sum_time = 0.0;
    long sum_evals = 0;
    int count = 0;

    while (std::getline(in, line)) {
        if (line.empty()) continue;
        
        size_t p1 = line.rfind(',');
        size_t p2 = line.rfind(',', p1 - 1);
        size_t p3 = line.rfind(',', p2 - 1);

        try {
            double cost = std::stod(line.substr(p1 + 1));
            double time = std::stod(line.substr(p2 + 1, p1 - p2 - 1));
            long evals  = std::stol(line.substr(p3 + 1, p2 - p3 - 1));

            sum_cost += cost;
            sum_time += time;
            sum_evals += evals;
            ++count;
        } catch (...) {

        }
    }
    in.close();

    if (count > 0) {
        std::cout << "  [CSV] Média acumulada (" << count << " execuções): "
                  << "FO=" << std::fixed << std::setprecision(4) << (sum_cost / count)
                  << " | Tempo=" << std::setprecision(6) << (sum_time / count) << "s"
                  << " | Avaliações=" << (sum_evals / count) << "\n";
    }
}