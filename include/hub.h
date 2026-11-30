/*
 * The structure used for representing the problem 
 * index: the index, hub name
 * conection: list of hubs that's connected to
 * active: show if it's active or not
 */

#ifndef HUB
#define HUB
#include <vector>

typedef struct hub{
    bool active;
    int index;
    std::vector<int> conection;
    hub(bool active, int index, std::vector<int> conection);
} hub;

#endif