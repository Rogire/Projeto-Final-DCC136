#include "../include/DE.hpp"

#include <cstddef>
#include <limits>
#include <chrono>
#include <algorithm>

DE::DE(int np, int gens, double f, double cr)
    : popSize(np), generations(gens), F(f), CR(cr){
    if(popSize < 4)
        throw std::invalid_argument("DE precisa de pelo menos 4 indivíduos (r1, r2, r3 e o alvo).");
}

Result DE::solve(const Instance& inst, unsigned seed){
    auto start = std::chrono::steady_clock::now();
    rng.seed(seed);
    fo = FOeval();
    p = inst.p;
    best = Result{};
    best.bestCost = std::numeric_limits<double>::infinity();

    initialPopulation(inst);
    for(int g=0; g<generations; ++g)
        for(size_t i=0; i<(size_t)(popSize); ++i)
            evaluate(i, crossover(pop[i], mutate(i)), inst);
    auto end = std::chrono::steady_clock::now();
    best.evaluations = fo.evaluations();
    best.timeSeconds = (double)std::chrono::duration_cast<std::chrono::seconds>(end - start).count();

    update_population();
    return best;
}

// seleção gulosa substitui o indivíduo i por x se i for melhor
void DE::evaluate(size_t i, const std::vector<double>& x, const Instance& inst){
    Solution s = decode(x);
    double c = fo.evaluate(s, inst);
    if(c <= cost[i]){
        pop[i] = x;
        cost[i] = c;
    }
    if(c < best.bestCost){
        best.bestCost = c;
        best.bestSolution = s;
    }
}

void DE::initialPopulation(const Instance& inst){
    size_t n = inst.n;
    std::uniform_real_distribution<double> U(0.0, 1.0);
    std::uniform_real_distribution<double> noise(-0.1, 0.1);

    // mesmo critério do construtivo do artigo. menor g(t) primeiro, então recebe o maior valor
    std::vector<double> g(n);
    for(size_t t=0; t<n; ++t)
        g[t] = fo.greedyScore((int)t, inst);
    std::vector<size_t> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b){return g[a] < g[b];});
    std::vector<double> greedy(n);
    for(size_t r=0; r<n; ++r)
        greedy[order[r]] = 1.0 - (double)(r)/(double)n;

    int nGreedy = popSize/4;
    pop.assign((size_t)popSize, std::vector<double>(n));
    cost.assign((size_t)popSize, std::numeric_limits<double>::infinity());

    for(size_t i=0; i<(size_t)popSize; ++i){
        std::vector<double> x(n);
        // O ruído evita cópias idênticas do guloso, que zerariam as diferenças na mutação
        for(size_t j=0; j<n; ++j)
            x[j] = i < (size_t)nGreedy ? greedy[j] + noise(rng) : U(rng);
        evaluate(i, x, inst);
    }
}

// DE/rand/1: v = x_r1 + F*(x_r2 - x_r3)
std::vector<double> DE::mutate(size_t i){
    std::uniform_int_distribution<size_t> pick(0, (size_t)(popSize)-1);
    size_t r1, r2, r3;
    do r1 = pick(rng); while(r1 == i);
    do r2 = pick(rng); while(r2 == i || r2 == r1);
    do r3 = pick(rng); while(r3 == i || r3 == r1 || r3 == r2);

    std::vector<double> v(pop[i].size());
    for(size_t j=0; j<v.size(); ++j)
        v[j] = pop[r1][j] + F*(pop[r2][j] - pop[r3][j]);
    return v;
}

// cruzamento binomial. jrand garante que pelo menos uma posição venha do mutante
std::vector<double> DE::crossover(const std::vector<double>& x, const std::vector<double>& v){
    size_t n = x.size();
    std::uniform_real_distribution<double> U(0.0, 1.0);
    size_t jrand = std::uniform_int_distribution<size_t>(0, n-1)(rng);

    std::vector<double> u(x);
    for(size_t j=0; j<n; ++j)
        if(j == jrand || U(rng) < CR)
            u[j] = v[j];
    return u;
}

// os p maiores valores viram hubs e ficam nas p primeiras posições da solução
Solution DE::decode(const std::vector<double>& x) const{
    Solution s(x.size());
    std::iota(s.begin(), s.end(), 0);
    std::partial_sort(s.begin(), s.begin()+p, s.end(), [&](int a, int b){return x[a] > x[b];});
    return s;
}

// indivíduos diferentes podem gerar o mesmo conjunto de hubs. filtrar repetidos se o AG precisar de diversidade
Population DE::elite(int m) const{
    std::vector<size_t> idx((size_t)(popSize));
    std::iota(idx.begin(), idx.end(), 0);
    m = std::min((int)m, popSize);
    std::partial_sort(idx.begin(), idx.begin()+m, idx.end(), [&](size_t a, size_t b){return cost[a] < cost[b];});

    Population out;
    for(size_t k=0; k<(size_t)(m); ++k)
        out.push_back(decode(pop[idx[k]]));
    return out;
}
void DE::update_population(){
    population.clear();
    population.reserve(pop.size());
    for(const std::vector<double>& x : pop)
        population.push_back(decode(x));
}