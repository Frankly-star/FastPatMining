#pragma once
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <iostream>
#include <list>
#include <deque>
#include "Variable.h"
#include "HPListGraph.h"
#include "Graph.h"
#include "myNode.h"
#include "DFSCode.h"


using namespace std;

template <typename NodeType, typename EdgeType>
class SPpruner {
private:
    vector<shared_ptr<Variable>> variables;

public:
    SPpruner();
    ~SPpruner();

    vector<shared_ptr<Variable>> getVariables();
    void getPrunedLists(vector<map<int, shared_ptr<myNode>>>& candidatesByNodeID, shared_ptr<Query<NodeType, EdgeType>> qry);
    void getPrunedLists(map<int, map<int, shared_ptr<myNode>>>& nodesByLabel, shared_ptr<Query<NodeType, EdgeType>> qry);
    void getPrunedLists(shared_ptr<Graph> graph, shared_ptr<Query<NodeType, EdgeType>> qry, unordered_map<int, unordered_set<int>>& nonCandidates);
    void refine_Newest(shared_ptr<Variable> v1, shared_ptr<Variable> v2, int freqThreshold);
    

private:
    void AC_3_New(vector<shared_ptr<Variable>>& input, int freqThreshold);
};

//------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class SearchOrder {
private:
    vector<int> order;
    
    int addCounter=0;
    int getCounter=0;

public:
    SearchOrder(int size){
        order.resize(size);
        for(int i=0; i<size; i++){
            order[i] = -1;
        }
    }
    int getNext()
	{
		if(getCounter>=order.size())
		{return -1;}
		getCounter++;
		return order[getCounter-1];
	}
    int getSecondOrderValue(int index1, int index2)
	{
		int value1=-1,value2=-1;   //value represents the search order
		for (int i = 0; i < order.size(); i++) 
		{
			if(order[i]==index1)
				value1=i;
			else if(order[i]==index2)
				value2=i;
		}
		
		if(value1>value2)  
			return value1;
		else
			return value2;
	}
    int getVariableIndex(int searchOrderIndex)
	{
		return order[searchOrderIndex];
	}
    void stepBack()
	{
		if(getCounter==0)
			return;
		getCounter--;
	}
    void reset()
	{
		getCounter=1;
	}
    void addNext(int index)
	{
		if(addCounter>=order.size())
			{ cout << "ERROR IN ADDING order!!" << endl; return;}
		order[addCounter]=index;
		addCounter++;
	}
};

//------------------------------------------------------------------------------------------------------------------------------------------------------------------------
template <typename NodeType, typename EdgeType>
class Automorphism {
private:
    HPListGraph<NodeType, EdgeType> patternGraph;
    vector<shared_ptr<Variable>> result;
    unordered_map<int, shared_ptr<myNode>> nodes;
    map<int, map<int, shared_ptr<myNode>>> nodesByLabel;
    int resultCounter;

public:
    Automorphism(HPListGraph<NodeType, EdgeType> graph);
    vector<shared_ptr<Variable>> getResult();
    bool hasAutomorphisms();
};

//------------------------------------------------------------------------------------------------------------------------------------------------------------------------
class AssignmentInstance {
private:
    unique_ptr<int> minCOST;
    vector<shared_ptr<myNode>> assignments;
    vector<unique_ptr<int>> assignmentOrder;
    int order;

public:
    // Constructor
    explicit AssignmentInstance(int size);

    // Getters and setters
    int getMinCOST() const;
    void setMinCOST(int cost);
    int getAssignnedValuesSize() const;
    int getAssignmentSize() const;

    // Assignment operations
    void assign(int index, const shared_ptr<myNode> node);
    void deAssign(int index);
    void clear();
    shared_ptr<myNode> getAssignment(int index) const;

    // Utility functions
    void printInstance() const;
    static bool ensureIDValidty(const AssignmentInstance& ass);
    string toString() const;
};

template class Automorphism<int, double>;
template class SPpruner<int, double>;
