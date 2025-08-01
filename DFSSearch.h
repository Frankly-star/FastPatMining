#pragma once

#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <queue>
#include <string>
#include <iostream>
#include <memory>
#include <cmath>
#include <chrono>
#include <thread>
#include <atomic>
#include "Variable.h"
#include "HPListGraph.h"
#include "CSP.h"
#include "Graph.h"

using namespace std;


// Forward declarations
template <typename NodeType, typename EdgeType>
class DFSSearch {
public:
    DFSSearch(shared_ptr<Graph> graph, shared_ptr<Query<NodeType, EdgeType>> qry, int minFreqThreshold, unordered_map<int, unordered_set<int>> nonCands);
    DFSSearch(shared_ptr<SPpruner<NodeType, EdgeType>> sp, shared_ptr<Query<NodeType, EdgeType>> qry, int minFreqThreshold);

    unordered_map<int, unordered_set<int>>& getNonCandidates();
    int getResultCounter();
    void stopSearching();
    void searchExistances();
    int searchExistances(AssignmentInstance& instance);
    void resetVariableVisitingOrder();
    void searchAll();
    void searchOrder(shared_ptr<Variable> vb);
    int getFrequencyOfPattern();
    int getFrequencyOfPattern(vector<int>& nodeInstances, vector<bool>& nodeSignatures,int maxNodeLabel);
    vector<shared_ptr<Variable>> getResultVariables();
    void printListFrequencies();
    vector<pair<int, int>> getZerosIntersectionIndices(const vector<VariableCandidates>& sets);
    vector<int> getIntersection(const vector<vector<int>>& sets);
    vector<shared_ptr<Variable>> cloneDomian(const vector<shared_ptr<Variable>>& domain);
    int getMaxDegreeVariableIndex();
    void search(AssignmentInstance& instance);
    bool searchParticularExistance(AssignmentInstance& instance, int orderIndex);
private:
    int searchMappings(vector<int> mappings, int variableINdex);
    void AC_3_New(vector<shared_ptr<Variable>>& input, int freqThreshold);
    int hasBeenPrecomputed(vector<shared_ptr<Variable>>& autos, vector<int>& preComputed, int index);
    bool areAllLabelsDistinct(shared_ptr<HPListGraph<int, double>> lg);
    void setVariableVisitingOrder(int i);
    void refine_Newest(shared_ptr<Variable> v1, shared_ptr<Variable> v2, int freqThreshold);
    
    long long numberOfIterations;
    vector<shared_ptr<Variable>> variables;
    vector<shared_ptr<Variable>> result;
    int resultCounter=0;
    unordered_set<int> visitedVariables;
    shared_ptr<SearchOrder> sOrder;
    int minFreqThreshold;
    shared_ptr<Query<NodeType, EdgeType>> qry;
    unordered_map<int, unordered_set<int>> nonCandidates;
    bool isStopped;
};