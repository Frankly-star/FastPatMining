#pragma once
#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include "GSpanEdge.h" 
#include "Graph.h"
#include "Variable.h"
#include "MinExtension.h"
using namespace std;


template <typename NodeType, typename EdgeType>
class DFSCode {
    static unordered_map<string, unordered_map<int, unordered_set<int>>> cache;
public:
    DFSCode();
    DFSCode(const vector<int>& sortedFreqLabels, shared_ptr<Graph> singleGraph, unordered_map<int, unordered_set<int>> nonCands, shared_ptr<HPListGraph<NodeType, EdgeType>> lg, shared_ptr<GSpanEdge<NodeType, EdgeType>> first, shared_ptr<GSpanEdge<NodeType, EdgeType>> last, vector<shared_ptr<GSpanEdge<NodeType, EdgeType>>> parents);
    DFSCode(const vector<int>& sortedFreqLabels, shared_ptr<Graph> singleGraph, unordered_map<int, unordered_set<int>> nonCands, shared_ptr<HPListGraph<NodeType, EdgeType>> lg);
    void set(const vector<int>& sortedFreqLabels, shared_ptr<Graph> singleGraph, unordered_map<int, unordered_set<int>> nonCands, shared_ptr<HPListGraph<NodeType, EdgeType>> lg, shared_ptr<GSpanEdge<NodeType, EdgeType>> first, shared_ptr<GSpanEdge<NodeType, EdgeType>> last, vector<shared_ptr<GSpanEdge<NodeType, EdgeType>>> parents);
    shared_ptr<Graph> getSingleGraph() const;
    shared_ptr<HPListGraph<NodeType, EdgeType>> getHPlistGraph() const;
    vector<DFSCode<NodeType, EdgeType>> extend();
    shared_ptr<DFSCode<NodeType, EdgeType>> extend(GSpanEdge<NodeType, EdgeType> &gEdge, DFSCode<NodeType, EdgeType> &code,int type);
    int compareTo(const DFSCode<NodeType, EdgeType>& other) const;
    bool equals(const DFSCode<NodeType, EdgeType>& other) const;
    void finalizeIt();
    int frequency();
    int frequency(vector<int>& nodeInstances,vector<bool>& nodeSignatures,int maxNodeLabel);
    bool isCanonical();
    bool isCan(shared_ptr<GSpanEdge<NodeType, EdgeType>> ackEdge, MinExtension<NodeType, EdgeType>& entry, int lastNode, vector<int> &usedNodes, vector<int> &usedEdges, vector<int> &ackNodes, shared_ptr<HPListGraph<NodeType, EdgeType>> graph);
    void release();
    string toString() const;
    MinExtension<NodeType, EdgeType>* getExtensions(int nodeA, shared_ptr<HPListGraph<NodeType, EdgeType>> lg, int gNodeA, vector<int>& usedEdges, vector<int>& usedNodes);
    bool store=true;
    string str;

private:
    unordered_map<int, string> GspanExtension;
    vector<int> sortedFreqLabels;
    shared_ptr<Graph> singleGraph;
    unordered_map<int, unordered_set<int>> nonCandidates;
    vector<shared_ptr<GSpanEdge<NodeType, EdgeType>>> parents;
    shared_ptr<GSpanEdge<NodeType, EdgeType>> first, last;
    int psize;
    int threadIdx;
    shared_ptr<HPListGraph<NodeType, EdgeType>> lg;
    int finalFrequency;
    vector<shared_ptr<Variable>> currentVariables, previousStepVariables;

    
    int getMaxDegree();
    int getNumOfMaxDistinctLabel();
    bool areAllLabelsDistinct();
    bool areAllLabelsTheSame();
    vector<int> getIntArray(int length, int def);
};
