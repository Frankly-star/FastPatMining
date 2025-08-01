#pragma once

#include "HPListGraph.h"
#include <memory>
using namespace std;

class DenseRoutesMap{
public:
    DenseRoutesMap(shared_ptr<HPListGraph<int, double>> listGraph);

    void addDirectRoute(int start, int end, int distance);
    double getDistance(int start, int end) ;
    vector<int> getDestinations(int node) ;

private:
    shared_ptr<HPListGraph<int, double>> listGraph;
};