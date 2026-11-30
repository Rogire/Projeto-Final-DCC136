#ifndef DE_H
#define DE_H

#include "algorithms.hpp"
#include "hub.h"

class DE : public algorithms<std::vector<hub*>>{
    public:
        //explicit força a definição do construtor da classe para herdar de algorithms
        // sem conversões implícitas
        explicit DE(std::vector<hub*> Si): algorithms<std::vector<hub*>>(Si), s(Si){};

        void solve(){
            
        }
        
    private:
        std::vector<hub*> s;
};

#endif