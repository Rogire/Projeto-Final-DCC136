#ifndef FOEVAL_H
#define FOEVAL_H
#include "include_headers.h"
#include "Instance.h"

class FOeval{
    public:
        FOeval() = default;
        double evaluate(const std::vector<int>& s, const Instance& inst);
        double greedyScore(int t, const Instance& inst);
        double gap(double value, double bks);
        long evaluations()const {return evaluationCount;};
        void reset();
        
    private:
        long evaluationCount=0;
        Matrix floydTwoHubs(const std::vector<int>& s, const Instance& inst, const Scenario& scenario) const;
        double cvar(std::vector<double> custos, std::vector<double> probs, double beta) const;
        double totalCostForScenario(const Matrix& CM, const Scenario& , const std::vector<int>& s) const;
};

#endif