#include "../include/AG.hpp"
#include "FOeval.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <unordered_set>

void AG::buildGreedyOrder(const Instance& inst, FOeval& fo) {
    greedyOrder.resize(inst.n);
    std::iota(greedyOrder.begin(), greedyOrder.end(), 0);

    std::vector<double> scores(inst.n, 0.0);

    for (size_t i = 0; i < inst.n; ++i) 
        scores[i] = fo.greedyScore((int)i, inst);
    

    std::sort(greedyOrder.begin(),
              greedyOrder.end(),
              [&](size_t a, size_t b) {
                  return scores[a] < scores[b];
              });
}

Population AG::selectBest(const Instance& inst,
                          const Population& pop,
                          int n,
                          FOeval& fo) {
    if (pop.empty() || n <= 0)
        return {};

    std::vector<size_t> idx(pop.size());
    std::iota(idx.begin(), idx.end(), 0);

    std::vector<double> costs(pop.size(), 0.0);

    for (size_t i = 0; i < pop.size(); ++i) {
        costs[i] = fo.evaluate(pop[i], inst);
    }

    std::sort(idx.begin(),
              idx.end(),
              [&](size_t a, size_t b) {
                  return costs[a] < costs[b];
              });

    size_t limit = std::min(static_cast<size_t>(n), pop.size());

    Population selected;
    selected.reserve(limit);

    for (size_t i = 0; i < limit; ++i) {
        selected.push_back(pop[idx[i]]);
    }

    return selected;
}

Population AG::buildSubpopulation(const Instance& inst,
                                  const Population& seeds) {
    Population pop;

    if (seeds.empty() || inst.n <= 0)
        return pop;

    size_t target = static_cast<size_t>(std::max(1, nfilter));

    for (size_t i = 0; i < seeds.size() && pop.size() < target; ++i) {
        pop.push_back(seeds[i]);
    }

    if (inst.p > 0 && (size_t)inst.p < inst.n) {
        std::uniform_int_distribution<size_t> hubPos(0, (size_t)inst.p - 1);
        std::uniform_int_distribution<size_t> nonHubPos((size_t)inst.p, inst.n - 1);

        size_t k = 0;

        while (pop.size() < target) {
            Solution s = seeds[k % seeds.size()];

            std::swap(s[hubPos(rng)], s[nonHubPos(rng)]);

            pop.push_back(std::move(s));
            ++k;
        }
    } else {
        while (pop.size() < target) {
            pop.push_back(seeds[0]);
        }
    }

    return pop;
}

Solution AG::crossover(const Instance& inst,
                       const Solution& p1,
                       const Solution& p2) {
    Solution child(inst.n, -1);

    if (inst.n <= 0)
        return child;

    if (inst.p <= 0) {
        std::vector<size_t> remaining;
        std::vector<char> used(inst.n, 0);

        auto add = [&](size_t x) {
            if (x >= 0 && x < inst.n && !used[x]) {
                used[x] = 1;
                remaining.push_back(x);
            }
        };

        for (int x : p1) add(x);
        for (int x : p2) add(x);
        for (int x = 0; x < inst.n; ++x) add(x);

        std::shuffle(remaining.begin(), remaining.end(), rng);

        for (int i = 0; i < inst.n; ++i)
            child[i] = remaining[i];

        return child;
    }

    std::vector<char> chosen(inst.n, 0);
    std::vector<int> hubs;
    hubs.reserve(inst.p);

    auto addHub = [&](int node) {
        if (static_cast<int>(hubs.size()) >= inst.p)
            return;

        if (node < 0 || node >= inst.n || chosen[node])
            return;

        chosen[node] = 1;
        hubs.push_back(node);
    };

    std::unordered_set<int> hubsP2;

    for (int i = 0; i < inst.p && i < static_cast<int>(p2.size()); ++i) {
        hubsP2.insert(p2[i]);
    }

    for (int i = 0; i < inst.p && i < static_cast<int>(p1.size()); ++i) {
        if (hubsP2.count(p1[i])) {
            addHub(p1[i]);
        }
    }

    std::vector<int> parentCandidates;

    for (int i = 0; i < inst.p; ++i) {
        if (i < static_cast<int>(p1.size()))
            parentCandidates.push_back(p1[i]);

        if (i < static_cast<int>(p2.size()))
            parentCandidates.push_back(p2[i]);
    }

    std::shuffle(parentCandidates.begin(), parentCandidates.end(), rng);

    int missing = inst.p - static_cast<int>(hubs.size());

    double alpha = std::clamp(greedyAlpha, 0.0, 1.0);
    int fromGreedy = static_cast<int>(std::lround(alpha * missing));
    fromGreedy = std::clamp(fromGreedy, 0, missing);

    auto takeFromGreedy = [&]() -> bool {
        for (int node : greedyOrder) {
            if (!chosen[node]) {
                addHub(node);
                return true;
            }
        }
        return false;
    };

    auto takeFromParents = [&]() -> bool {
        for (int node : parentCandidates) {
            if (!chosen[node]) {
                addHub(node);
                return true;
            }
        }
        return takeFromGreedy();
    };

    for (int i = 0; i < fromGreedy && static_cast<int>(hubs.size()) < inst.p; ++i) {
        if (!takeFromGreedy())
            break;
    }

    while (static_cast<int>(hubs.size()) < inst.p) {
        if (!takeFromParents())
            break;
    }

    for (int node = 0; node < inst.n && static_cast<int>(hubs.size()) < inst.p; ++node) {
        addHub(node);
    }

    for (int i = 0; i < inst.p; ++i) {
        child[i] = hubs[i];
    }

    std::vector<int> nonHubs;
    nonHubs.reserve(inst.n - inst.p);

    auto addNonHub = [&](int node) {
        if (node < 0 || node >= inst.n || chosen[node])
            return;

        chosen[node] = 1;
        nonHubs.push_back(node);
    };

    for (int x : p1)
        addNonHub(x);

    for (int x : p2)
        addNonHub(x);

    for (int x = 0; x < inst.n; ++x)
        addNonHub(x);

    std::shuffle(nonHubs.begin(), nonHubs.end(), rng);

    for (int i = inst.p; i < inst.n; ++i) {
        child[i] = nonHubs[i - inst.p];
    }

    return child;
}

void AG::mutate(Solution& s, const Instance& inst) {
    if (static_cast<int>(s.size()) != inst.n)
        return;

    if (inst.p <= 0 || inst.p >= inst.n)
        return;

    double rate = std::clamp(mutationRate, 0.0, 1.0);

    std::bernoulli_distribution shouldMutate(rate);

    if (!shouldMutate(rng))
        return;

    std::uniform_int_distribution<int> hubPos(0, inst.p - 1);
    std::uniform_int_distribution<int> nonHubPos(inst.p, inst.n - 1);

    int i = hubPos(rng);
    int j = nonHubPos(rng);

    std::swap(s[i], s[j]);
}

Result AG::solve(const Instance& inst, unsigned seed) {
    rng.seed(seed);
    Result r{};


    if (initial_subpop.empty() ||
        inst.n <= 0 ||
        inst.p <= 0 ||
        inst.p > inst.n) {
        r.bestCost = std::numeric_limits<double>::infinity();
        return r;
    }
    
    int filterSize = nfilter;
    if (filterSize <= 0)
        filterSize = static_cast<int>(initial_subpop.size());

    filterSize = std::min(filterSize, static_cast<int>(initial_subpop.size()));
    
    FOeval fo;
    
    auto start = std::chrono::steady_clock::now();
    
    buildGreedyOrder(inst, fo);
    Population seeds = selectBest(inst, initial_subpop, filterSize, fo);
    Population subpop = buildSubpopulation(inst, seeds);

    if (subpop.empty()) {
        r.bestCost = std::numeric_limits<double>::infinity();
        return r;
    }

    std::vector<double> costs(subpop.size(), 0.0);
    for (size_t i = 0; i < subpop.size(); ++i) {
        costs[i] = fo.evaluate(subpop[i], inst);
    }

    size_t bestIdx =
        static_cast<size_t>(std::min_element(costs.begin(), costs.end()) - costs.begin());

    Solution bestSolution = subpop[bestIdx];
    double bestCost = costs[bestIdx];

    for (int gen = 0; gen < nits; ++gen) {
        for (size_t i = 0; i < subpop.size(); ++i) {
            size_t j = (subpop.size() > 1) ? (i + 1) % subpop.size() : 0;

            Solution child = crossover(inst, subpop[i], subpop[j]);

            mutate(child, inst);

            double childCost = fo.evaluate(child, inst);

            if (childCost < bestCost) {
                bestCost = childCost;
                bestSolution = child;
            }

            if (childCost < costs[i]) {
                subpop[i] = child;
                costs[i] = childCost;
            } else {
                size_t worst =
                    static_cast<size_t>(std::max_element(costs.begin(), costs.end()) - costs.begin());

                if (childCost < costs[worst]) {
                    subpop[worst] = child;
                    costs[worst] = childCost;
                }
            }
        }
    }

    auto end = std::chrono::steady_clock::now();

    r.bestSolution = bestSolution;
    r.bestCost = bestCost;
    r.evaluations = fo.evaluations();
    r.timeSeconds = std::chrono::duration<double>(end - start).count();

    return r;
}