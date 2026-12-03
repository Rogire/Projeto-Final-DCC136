#ifndef HUB_H
#define HUB_H
#include "include_headers.hpp"

typedef struct{
    int value;
    std::vector<int> connections;
}Hub;
#endif