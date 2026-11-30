#include "../include/AG.hpp"
#include "../include/DE.hpp"
#include "../include/test.hpp"
#include "../include/hub.h"
#include <vector>


int main(int argc, char** argv){
    std::vector<hub*> hubs = {
        new hub(false, 1, std::vector<int>{1,0}),
        new hub(false, 1, std::vector<int>{2,4}),
        new hub(true, 2, std::vector<int>{1,3}),
        new hub(false, 3, std::vector<int>{4,2}),
        new hub(false, 4, std::vector<int>{0,3}),
    };
    
    DE de(hubs);    
    AG ag({hubs});

    test_algorithm t;
    double de_mean = t.test<DE>(de,10);
    double ag_mean = t.test<AG>(ag,10);
    
    return 0;
}
