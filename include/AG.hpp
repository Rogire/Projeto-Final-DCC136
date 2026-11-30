#ifndef AG_H
#define AG_H

#include <iostream>
#include "algorithms.hpp"
#include "hub.h"

using namespace std;

class AG: algorithms<vector<vector<hub*>>> {
    public:
        explicit AG(vector<vector<hub*>> SubS): algorithms<vector<vector<hub*>>>(SubS){};
        void solve();
        vector<vector<hub*>> generate_pop();
        
    private:
        vector<hub*> sol;
        vector<vector<hub*>> SubS;
};

#endif
