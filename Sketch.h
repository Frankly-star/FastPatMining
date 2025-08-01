#include<iostream>
#include<vector>
#include"HPListGraph.h"
#include"Graph.h"
#include"DFSCode.h"
#include<queue>
using namespace std;

struct Compare{
    bool operator()(const pair<int,shared_ptr<HPListGraph<int, double>>>& a, const pair<int,shared_ptr<HPListGraph<int, double>>>& b)const{
        return a.first>b.first;
    }
};

struct tableCompare{
    bool operator()(const pair<string,pair<int,set<string>>>& a, const pair<string,pair<int,set<string>>>& b)const{
        return a.second.first>b.second.first;
    }
};

struct cmp{
    bool operator()(const pair<int,pair<set<string>,vector<int>>>& a, const pair<int,pair<set<string>,vector<int>>>& b)const{
        if(a.first==b.first){
            int stra=0,strb=0;
            for(auto c:a.second.second){
                stra+=c;
            }
            for(auto c:b.second.second){
                strb+=c;
            }
            return stra<strb;
        }
        return a.first>b.first;
    }
};

class Sketch{
public:
    Sketch(int distance, int freqThreshold,int knums,int extendedge,int ith);
    shared_ptr<HPListGraph<int, double>> getCompleteSketch(int i);
    void loadFromFile(const string& fileName, Graph& graph);
    void createMetaPaths();
    void createMetaPaths2();
    void addSketch(Graph graph);
    int addNode(int nodeLabel);
    int addEdge(int nodeA, int nodeB, double edgeLabel);
    string findMetaPath(int node, string metaPath, vector<int> &edgeScore, unordered_set<int> &visitedNodes,int lastEdge,shared_ptr<HPListGraph<int, double>> completeSketch);
    string findMetaIDPath(int node, string metaIDPath, vector<int> &edgeScore, unordered_set<int> &visitedNodes,int lastEdge,shared_ptr<HPListGraph<int, double>> completeSketch);
    string findMetaPath(int node, string metaPath, vector<int> &edgeScore, unordered_set<int> &visitedNodes,int lastEdge,shared_ptr<HPListGraph<int, double>> completeSketch,int count);
    string findMetaIDPath(int node, string metaIDPath, vector<int> &edgeScore, unordered_set<int> &visitedNodes,int lastEdge,shared_ptr<HPListGraph<int, double>> completeSketch,int count);
    void createNodeSignatures(Graph graph);
    void setPseudoEdges(Graph graph);
    void setPaths(Graph graph);
    void makePattern();
    void MergePartialPattern(multiset<pair<int,pair<set<string>,vector<int>>>,cmp>& partialPatterns,pair<int,pair<set<string>,vector<int>>> mergedPattern,int i,vector<pair<int,vector<pair<string,pair<int,set<string>>>>>>& sortedPathTables);
    bool isCompleted(pair<int,pair<set<string>,vector<int>>> mergedPattern,int i,vector<pair<int,vector<pair<string,pair<int,set<string>>>>>>& sortedPathTables);
    void printResult();
    void createMetaPaths3();
    void dfs(int sketchIdx, int curNode, vector<int>& curPath, vector<int>&curIdPath, unordered_set<int>& visited, shared_ptr<HPListGraph<int, double>> sketch);
    void setPathsBatch(Graph graph);

    int distance;
    int freqThreshold;
    int knums;
    int lowerBound;
    int extendedge;
    int ith;
    int maxrow;
    int deeptable;
    vector<shared_ptr<HPListGraph<int, double>>> completeSketches;
    HPListGraph<int, double> sketch;
    vector<vector<string>> metaPaths;
    vector<vector<int>> metaIDPaths;
    map<pair<int,int>,unordered_map<string,int>> pseudoEdges;
    priority_queue<pair<int,shared_ptr<HPListGraph<int, double>>>, vector<pair<int,shared_ptr<HPListGraph<int, double>>>>, Compare> result;
    queue<pair<shared_ptr<HPListGraph<int, double>>,vector<int>>> candidates;
    vector<Graph> deletedGraphs; //deletedGraphs[i] is the i-th graph that corresponds to the i-th completeSketch
    vector<int> nodeInstances;
    vector<bool> nodeSignatures; //nodeSignatures[i] is the i-th node signature
    vector<map<int,vector<string>>> nodeSignaturesWithPath; //save path
    vector<map<int,map<string,pair<int,set<string>>>>> pathTable; //pathTable[i] is the i-th complete sketch
    //map<metapathID:map<path:freq metapath>>
    multiset<pair<int,pair<set<string>,vector<int>>>,cmp> partialPatterns;
    set<string> partialIso;
    unordered_map<string,int> patternIso;
};