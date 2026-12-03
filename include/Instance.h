#ifndef INSTANCE_H
#define INSTANCE_H

#include "include_headers.hpp"
#include <fstream>
#include <vector>

struct Matrix{
    int n;
    std::vector<double> data;
    Matrix() = default;
    Matrix(int size): n(size), data(size*size,0.0){};
    double& at(int i, int j){return data[ i*n +j];};
    const double& at(int i, int j) const{return data[ i*n +j];};

    void print(){
        for(int i{0};i<n;i++)
        {
            for(int j{0};j<n;j++)
                std::cout<<at(i,j)<<" ";
        }
        std::cout<<"\n";
    }
};

struct Scenario{
    double prob;
    Matrix cost;
    Matrix flow;

    void print(){
        std::cout<<"prob: "<<prob<<"\n";
        std::cout<<"Custo: \n";
        cost.print();
        std::cout<<"Flow: \n";
        flow.print();
    }
};

struct Instance {
    std::string name;
    int n=0;
    int p=0;
    double alpha=0.0;
    double beta=0.0;
    std::vector<Scenario> scenarios;

    
    Instance(const std::string& name): name(name){};
    Instance() = default;
    bool loadFile(const std::string& path){
        std::ifstream arq(path);
        if(!arq.is_open()) return false;
        arq >> this->n;
        Matrix cost(this->n), flow(this->n);

        for(int i=0; i < n; ++i)
            for(int j=0; j<n; ++j)
                arq >> cost.at(i,j);
        for(int i=0; i < n; ++i)
            for(int j=0; j<n; ++j)
                arq >> flow.at(i,j);
        
        Scenario s; s.prob = 1.0; s.cost=cost; s.flow=flow;
        scenarios.push_back(s);
        return true;
    }
    bool loadStochasticFile(Instance& inst, const std::string& path, int nc, int nNodes){
        std::ifstream arq(path);
        if(!arq.is_open()) return false;

        this->n=nNodes;
        std::cout << "Lendo instancia com n=" << n
                  << " e " << nc << " cenarios...\n";
        inst.scenarios.clear();
        inst.scenarios.reserve(nc);

        for(int m=0; m<nc; ++m){
            Scenario cen;
            cen.prob = 1.0/nc;
            cen.cost = Matrix(inst.n);
            cen.flow = Matrix(inst.n);
            
            for(int i=0; i<inst.n; ++i)
                for(int j=0; j<inst.n; ++j)
                    arq>>cen.cost.at(i,j);
            for(int i=0; i<inst.n; ++i)
                for(int j=0; j<inst.n; ++j)
                    arq>>cen.flow.at(i,j);
            
            inst.scenarios.push_back(cen);
        }
        return true;
    }
    void print(){
        std::cout<<"Instância: "<<this->name<<"\n";
        std::cout<<"n: "<<this->n<<"\n";
        std::cout<<"p: "<<this->p<<"\n";
        std::cout<<"alpha: "<<this->alpha<<"\n";
        std::cout<<"beta: "<<this->beta<<"\n";

        for(Scenario& sc : scenarios) sc.print();
        std::cout<<'\n';
    }
};
#endif