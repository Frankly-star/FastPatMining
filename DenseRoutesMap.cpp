#include<iostream>
#include<algorithm>
#include<fstream>
#include "DenseRoutesMap.h"
#include "HPListGraph.h"
using namespace std;

DenseRoutesMap::DenseRoutesMap(shared_ptr<HPListGraph<int, double>> listGraph)
    : listGraph(listGraph) {}

void DenseRoutesMap::addDirectRoute(int start, int end, int distance) {
    // Implementation for adding a direct route
}

double DenseRoutesMap::getDistance(int start, int end){
    int index = listGraph->getEdge(start, end);
    return listGraph->getEdgeLabel(index);
}

vector<int> DenseRoutesMap::getDestinations(int node){
    vector<int> list;
    auto it = listGraph->getEdgeIndices(node);
    for (auto edge=it.begin()+FIRSTEDGE; edge <it.begin()+FIRSTEDGE+it[DEGREE]; edge++) {
        list.emplace_back(listGraph->getOtherNode(*edge, node));
    }
    return list;
}