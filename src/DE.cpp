#include "../include/DE.hpp"
<<<<<<< HEAD
#include <limits>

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
        for(int i=0; i<popSize; ++i)
            evaluate(i, crossover(pop[i], mutate(i)), inst);

    best.evaluations = fo.evaluations();
    best.timeSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    return best;
}

// seleção gulosa substitui o indivíduo i por x se i for melhor
void DE::evaluate(int i, const std::vector<double>& x, const Instance& inst){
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
    int n = inst.n;
    std::uniform_real_distribution<double> U(0.0, 1.0);
    std::uniform_real_distribution<double> noise(-0.1, 0.1);

    // mesmo critério do construtivo do artigo. menor g(t) primeiro, então recebe o maior valor
    std::vector<double> g(n);
    for(int t=0; t<n; ++t)
        g[t] = fo.greedyScore(t, inst);
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b){return g[a] < g[b];});
    std::vector<double> greedy(n);
    for(int r=0; r<n; ++r)
        greedy[order[r]] = 1.0 - static_cast<double>(r)/n;

    int nGreedy = popSize/4;
    pop.assign(popSize, std::vector<double>(n));
    cost.assign(popSize, std::numeric_limits<double>::infinity());
    for(int i=0; i<popSize; ++i){
        std::vector<double> x(n);
        // O ruído evita cópias idênticas do guloso, que zerariam as diferenças na mutação
        for(int j=0; j<n; ++j)
            x[j] = i < nGreedy ? greedy[j] + noise(rng) : U(rng);
        evaluate(i, x, inst);
    }
}

// DE/rand/1: v = x_r1 + F*(x_r2 - x_r3)
std::vector<double> DE::mutate(int i){
    std::uniform_int_distribution<int> pick(0, popSize-1);
    int r1, r2, r3;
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
    int n = static_cast<int>(x.size());
    std::uniform_real_distribution<double> U(0.0, 1.0);
    int jrand = std::uniform_int_distribution<int>(0, n-1)(rng);

    std::vector<double> u(x);
    for(int j=0; j<n; ++j)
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
    std::vector<int> idx(popSize);
    std::iota(idx.begin(), idx.end(), 0);
    m = std::min(m, popSize);
    std::partial_sort(idx.begin(), idx.begin()+m, idx.end(), [&](int a, int b){return cost[a] < cost[b];});

    Population out;
    for(int k=0; k<m; ++k)
        out.push_back(decode(pop[idx[k]]));
    return out;
}
=======

void DE::solve(const Instance& inst){
    std::cout<<"Todo";
}
>>>>>>> b62108fbd0aac69fd259e3c3e236655d5a4b561b
