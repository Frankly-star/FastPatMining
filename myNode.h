#pragma once

#include <vector>
#include <map>
#include <memory>
#include "DijkstraEngine.h"
using namespace std;

class Graph; // Forward declaration

class myNode {
public:
    myNode(int ID, const vector<int>& label);
    myNode(shared_ptr<myNode> node);
    
    void addLabel(int label);
    int getOutDegree(int label) const;
    int getID() const { return ID; }
    const vector<int>& getLabel() const { return label; }
    
    void addreachableNode(shared_ptr<myNode> node, const map<int, map<int, shared_ptr<myNode>>>& freqNodesByLabel);
    
    void printOutReachableNodes() const;
    void setReachableNodes(DijkstraEngine& dj,const map<int, map<int, shared_ptr<myNode>>>& freqNodesByLabel);
    void setReachableNodes_1hop(Graph* graph, const map<int, map<int, shared_ptr<myNode>>>& freqNodesByLabel,double distanceThreshold);


    bool hasReachableNodes() const;
    vector<int> getRechableWithNodeIDs(int label) const;
    const unordered_map<int, vector<int>>& getReachableWithNodes() const { return reachableNodes; }

    int ID;
    vector<int> label;
    unordered_map<int, vector<int>> reachableNodes; // Label -> list of node IDs
    unordered_map<int, unordered_map<string,int>> dfsReachableEdges; // Label -> EdgeLabel -> count


};