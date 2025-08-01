#pragma once

#include <vector>
#include <unordered_map>
#include <memory>
#include <string>
#include "HPListGraph.h"
#include "myNode.h"
#include "DijkstraEngine.h"

using namespace std;

class Graph {
public:
    static const int NO_EDGE = 0;

    Graph(int ID, int freqThresh,int distanceThreshold);

    int getFreqThreshold() const { return freqThreshold; }
    vector<int>& getSortedFreqLabels() { return sortedFreqLabels; }
    map<int, map<int, shared_ptr<myNode>>>& getFreqNodesByLabel() { return freqNodesByLabel; }

    void loadFromFile(const string& fileName);
    void printFreqNodes() const;
    void setShortestPaths(DijkstraEngine& dj, int shortestDistance);
    void setShortestPaths_1hop();
    void setReachablePaths();


    shared_ptr<myNode> getNode(int ID);
    int addNode(int nodeLabel);
    int addEdge(int nodeA, int nodeB, double edgeLabel);
    int getDegree(int node) const;
    int getNumberOfNodes() const { return nodeCount; }
    int getID() const { return m_id; }
    shared_ptr<HPListGraph<int, double>> getListGraph() { return m_matrix; }
    void getSubgraph(int nodecount);
    vector<shared_ptr<myNode>> getNodes() { return nodes; }
    void dfs(int start, int nodeID, vector<bool>& visited, int current_distance, const string& path);
    bool deleteNode(int nodeID,int label);
    int getnodeLabelCount(int nodelabel){
        for(auto p:sortedFreqLabelsWithFreq){
            if(nodelabel==p.first) return p.second;
        }
        return -1;
    }


private:
    shared_ptr<HPListGraph<int, double>> m_matrix;
    int nodeCount;
    vector<shared_ptr<myNode>> nodes;
    map<int, map<int, shared_ptr<myNode>>> freqNodesByLabel;//label,nodeID,node
    map<int, map<int, shared_ptr<myNode>>> nodesByLabel;//label,nodeID,node
    vector<int> sortedFreqLabels;
    vector<pair<int, int>> sortedFreqLabelsWithFreq;
    int freqThreshold;
    int m_id;
    int distanceThreshold;

};