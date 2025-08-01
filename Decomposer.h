#pragma once
#include <vector>
#include <unordered_map>
#include <memory>
#include <iostream>
#include "DFSCode.h"
#include "HPListGraph.h"
using namespace std;

template <typename NodeType, typename EdgeType>
class Decomposer {
public:
    Decomposer(shared_ptr<DFSCode<NodeType, EdgeType>> code);
    Decomposer(shared_ptr<HPListGraph<NodeType, EdgeType>> listGraph);

    vector<unordered_map<shared_ptr<HPListGraph<NodeType, EdgeType>>, vector<int>>> getMappings() const;// graph ~ node mappings
    void printResults() const;
    void decompose();

private:
    shared_ptr<DFSCode<NodeType, EdgeType>> code;
    shared_ptr<HPListGraph<NodeType, EdgeType>> listGraph;
    vector<unordered_map<shared_ptr<HPListGraph<NodeType, EdgeType>>, vector<int>>> mappings;
};