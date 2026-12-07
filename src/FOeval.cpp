#include "../include/FOeval.hpp"

#define INF 10e10

#include <numeric>
#include <algorithm>

#ifdef USE_CUDA_FOEVAL
#include "FOevalGPU.cuh"
#endif

#ifdef USE_OPENCL_FOEVAL
#include "FOevalOpenCL.hpp"
#endif

double FOeval::evaluate(const std::vector<int>& s, const Instance& inst) {
    std::vector<double> probs;
    probs.reserve(inst.scenarios.size());

    for (const Scenario& scenario : inst.scenarios) {
        probs.push_back(scenario.prob);
    }

    std::vector<double> scenarioCosts;
    bool usedGpu = false;

#if defined(USE_CUDA_FOEVAL)
    try {
        scenarioCosts = computeScenarioCostsCUDA(inst, s);
        usedGpu = true;
    } catch (const std::exception& e) {
        std::cerr << "[CUDA] Falha ao avaliar com GPU, usando CPU: "
                  << e.what() << "\n";
        usedGpu = false;
    }
#elif defined(USE_OPENCL_FOEVAL)
    try {
        scenarioCosts = computeScenarioCostsOpenCL(inst, s);
        usedGpu = true;
    } catch (const std::exception& e) {
        std::cerr << "[OpenCL] Falha ao avaliar com GPU, usando CPU: "
                  << e.what() << "\n";
        usedGpu = false;
    }
#endif

    if (!usedGpu) {
        scenarioCosts.clear();
        scenarioCosts.reserve(inst.scenarios.size());

        for (const Scenario& scenario : inst.scenarios) {
            Matrix CM = floydTwoHubs(s, inst, scenario);
            double cost = totalCostForScenario(CM, scenario, s);

            scenarioCosts.push_back(cost);
        }
    }

    ++this->evaluationCount;

    return cvar(scenarioCosts, probs, inst.beta);
}

double FOeval::greedyScore(int t, const Instance& inst){
    double score = 0.0;
    for(const Scenario& scenario : inst.scenarios){
        for(int j=0; j<inst.n; ++j)
            score += scenario.cost.at(t,j)*scenario.flow.at(t,j);
    }
    
    return score;
}

double FOeval::gap(double value, double bks){
    if(bks==0) return 0.0;
    return ((value-bks)/bks)*100;
}

double FOeval::cvar(std::vector<double> c, std::vector<double> probs,double beta) const{
    int size = (int)c.size();
    if(size == 0) return 0.0;

    std::vector<int> idx(size);
    std::iota(idx.begin(), idx.end(),0);
    std::sort(idx.begin(), idx.end(),[&](int a, int b){return c[a] < c[b]; });
    std::vector<double> cSorted(size), pSorted(size);
    for(int i=0; i<size; ++i){
        cSorted[i] = c[idx[i]];
        pSorted[i]=probs[idx[i]];
    }
    double soma = 0.0;
    int kb=0;
    while(kb < size && soma  + 1e-12 < beta){
        soma += pSorted[kb];
        ++kb;
    }
    if(kb == 0) kb=1;
    --kb;

    double var = cSorted[kb];
    double cvarVal = (soma-beta)*var;
    for(int j=kb+1; j<size; ++j)
        cvarVal += pSorted[j] *cSorted[j];
    cvarVal /= (1.0 - beta);

    return cvarVal;
};

Matrix FOeval::floydTwoHubs(
    const std::vector<int>& s, 
    const Instance& inst, 
    const Scenario& scenario
    ) const{
    int n = inst.n;
    int p = inst.p;
    double alpha = inst.alpha;
    
    Matrix c(n);

    for(int i=0; i<n; ++i)
        for(int j=0; j<n; ++j)
            c.at(s[i],s[j]) = (i < p || j < p) ? scenario.cost.at(s[i],s[j]) : (i == j ? 0.0 : INF);
            
   	for(int i=0 ; i < p ; ++i){
		for (int j=0; j<n; ++j){
			c.at(s[i],s[j])=scenario.cost.at(s[i],s[j]);
		}
	}
    
    Matrix d(n);
    for(int i=0; i<n; ++i)
        for(int j=0; j<n; ++j)
            d.at(s[i],s[j]) = INF;
            
   	for(int k=0 ; k < p ; ++k){
		for (int l=0; l<n; ++l)
		    for(int m=0; m<p;++m)
		    {
				double cand = alpha * c.at(s[k],s[m]) + c.at(s[m],s[l]);
				if(cand < d.at(s[k],s[l]))
				    d.at(s[k],s[l]) = cand;
			}
	}
    Matrix CM(n);
    for(int i = 0; i < n; ++i)
        for(int j = 0; j < n; ++j) {
            CM.at(s[i], s[j]) = INF;
            for(int k = 0; k < p; ++k) {
                double cand = c.at(s[i], s[k]) + d.at(s[k], s[j]);
                if (cand < CM.at(s[i], s[j]))
                    CM.at(s[i], s[j]) = cand;
            }
        }
    return CM;
};
double FOeval::totalCostForScenario(const Matrix& CM, const Scenario& scenario, const std::vector<int>& s) const{
    double soma = 0.0;
    int n = CM.n;
    for(int i=0; i<n; i++)
        for(int j=0; j<n; ++j)
            soma += CM.at(s[i],s[j])*scenario.flow.at(s[i], s[j]);

    return soma;
};

std::pair<Solution,double> FOeval::get_best_solution(const Population& pop, const Instance& inst){
    Solution best = pop[0];
    double best_cost = evaluate(best, inst);
    for(size_t i{1};i<pop.size();++i){
        double cost = evaluate(pop[i], inst);
        if(cost < best_cost){
            best_cost = cost;
            best = pop[i];
        }
    }
    return {best, best_cost};
}
