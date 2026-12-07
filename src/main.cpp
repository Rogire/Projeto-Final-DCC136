#include "../include/tests.hpp"

#define INSTANCES_PATH "instances/"


int main() {
    //tests::run_tests(3);
    tests::run_tests_parallel(3);
    return 0;
}
