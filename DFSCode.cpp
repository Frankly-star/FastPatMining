#include "DFSCode.h"
#include <iostream>
#include <cassert>
#include <algorithm>
#include "Graph.h"
#include "Decomposer.h"
#include "DFSSearch.h"
#include "MinExtension.h"
#include "GSpanEdge.h"
using namespace std;

template <typename NodeType, typename EdgeType>
unordered_map<string, unordered_map<int, unordered_set<int>>> DFSCode<NodeType, EdgeType>::cache;

template <typename NodeType, typename EdgeType>
DFSCode<NodeType, EdgeType>::DFSCode(){}
template <typename NodeType, typename EdgeType>
DFSCode<NodeType, EdgeType>::DFSCode(const vector<int>& sortedFreqLabels, shared_ptr<Graph> singleGraph, unordered_map<int, unordered_set<int>> nonCands, shared_ptr<HPListGraph<NodeType, EdgeType>> lg, shared_ptr<GSpanEdge<NodeType, EdgeType>> first, shared_ptr<GSpanEdge<NodeType, EdgeType>> last, vector<shared_ptr<GSpanEdge<NodeType, EdgeType>>> parents)
    : sortedFreqLabels(sortedFreqLabels), singleGraph(singleGraph), nonCandidates(nonCands), first(first), last(last), threadIdx(0), lg(lg), finalFrequency(0), parents(parents) {psize=parents.size(); str=lg->toString();}

template <typename NodeType, typename EdgeType>
DFSCode<NodeType, EdgeType>::DFSCode(const vector<int>& sortedFreqLabels, shared_ptr<Graph> singleGraph, unordered_map<int, unordered_set<int>> nonCands, shared_ptr<HPListGraph<NodeType, EdgeType>> lg)
    : sortedFreqLabels(sortedFreqLabels), singleGraph(singleGraph), nonCandidates(nonCands), lg(lg), finalFrequency(0) {str=lg->toString();first=nullptr;last=nullptr;parents.clear();}

template <typename NodeType, typename EdgeType>
void DFSCode<NodeType, EdgeType>::set(const vector<int>& sortedFreqLabels, shared_ptr<Graph> singleGraph, unordered_map<int, unordered_set<int>> nonCands, shared_ptr<HPListGraph<NodeType, EdgeType>> lg, shared_ptr<GSpanEdge<NodeType, EdgeType>> first, shared_ptr<GSpanEdge<NodeType, EdgeType>> last, vector<shared_ptr<GSpanEdge<NodeType, EdgeType>>> parents){
    this->sortedFreqLabels=sortedFreqLabels;
    this->singleGraph=singleGraph;
    this->nonCandidates=nonCands;
    this->lg=lg;
    this->first=first;
    this->last=last;
    this->parents=parents;
    this->finalFrequency=0;
    this->str=lg->toString();
    this->psize=parents.size();
}

template <typename NodeType, typename EdgeType>
shared_ptr<Graph> DFSCode<NodeType, EdgeType>::getSingleGraph() const {
    return singleGraph;
}

template <typename NodeType, typename EdgeType>
shared_ptr<HPListGraph<NodeType, EdgeType>> DFSCode<NodeType, EdgeType>::getHPlistGraph() const {
    return lg;
}

extern int calMNI;
template <typename NodeType, typename EdgeType>
int DFSCode<NodeType, EdgeType>::frequency(){
    calMNI++;
    if(finalFrequency!=0) return finalFrequency;
    else{ 
        cout << "-------------------------Looking into frequency of: " << endl << lg->toString() << endl;
        shared_ptr<Query<NodeType, EdgeType>> qry = make_shared<Query<NodeType, EdgeType>>(*lg);
        Decomposer<NodeType, EdgeType> decomposer(lg);
        decomposer.decompose();
        vector<unordered_map<shared_ptr<HPListGraph<NodeType, EdgeType>>, vector<int>>> maps = decomposer.getMappings();
        for (const auto& edgeRemoved : maps) {// iterate over edges removed
            for (const auto& removedEdgeEntry : edgeRemoved) {
                shared_ptr<HPListGraph<NodeType, EdgeType>> listGraph = removedEdgeEntry.first;
                string key = listGraph->toString();
                    if (cache.find(key) != cache.end()) {
                        vector<int> graphMappings = removedEdgeEntry.second;
                        unordered_map<int, unordered_set<int>> nodeNonCandidates = cache[key];//node-NonCandidates
                        for (size_t j = 0; j < listGraph->getNodeCount(); ++j) {
                            if(nonCandidates.find(graphMappings[j])!=nonCandidates.end()){
                                auto& nonCans = nonCandidates[graphMappings[j]];
                                if(nodeNonCandidates.find(j)!=nodeNonCandidates.end()){
                                    auto& nonCansToBeAdded = nodeNonCandidates[j];
                                    if (!nonCans.empty() && !nonCansToBeAdded.empty()) {
                                        cout << "size of nonCans before: " << nonCans.size() << endl;
                                        nonCans.insert(nonCansToBeAdded.begin(), nonCansToBeAdded.end());
                                        cout << "size of nonCans After: " << nonCans.size() << endl;
                                    }
                                }
                            }
                        }
                    }
            }
        }
            
        DFSSearch<NodeType, EdgeType> df(singleGraph, qry, singleGraph->getFreqThreshold(), nonCandidates);


        df.searchExistances();
        currentVariables=df.getResultVariables();
        int freq=df.getFrequencyOfPattern();

        if(freq>=singleGraph->getFreqThreshold())   nonCandidates= df.getNonCandidates();

        string code=lg->toString();
        if(code=="") cout<<"code is empty"<<endl;
        unordered_map<int,  unordered_set<int>> nonCands=nonCandidates;
        if(nonCands.empty()) cout<<"nonCands is empty"<<endl;

        cache[code]=nonCands;
        finalFrequency=freq;
    }
    return finalFrequency;
}


template <typename NodeType, typename EdgeType>
int DFSCode<NodeType, EdgeType>::frequency(vector<int>& nodeInstances,vector<bool>& nodeSignatures,int maxNodeLabel){
    calMNI++;
    if(finalFrequency!=0) return finalFrequency;
    else{ 
        cout << "-------------------------Looking into frequency of: " << endl << lg->toString() << endl;
        shared_ptr<Query<NodeType, EdgeType>> qry = make_shared<Query<NodeType, EdgeType>>(*lg);
        Decomposer<NodeType, EdgeType> decomposer(lg);
        decomposer.decompose();
        vector<unordered_map<shared_ptr<HPListGraph<NodeType, EdgeType>>, vector<int>>> maps = decomposer.getMappings();
        for (const auto& edgeRemoved : maps) {// iterate over edges removed
            for (const auto& removedEdgeEntry : edgeRemoved) {
                shared_ptr<HPListGraph<NodeType, EdgeType>> listGraph = removedEdgeEntry.first;
                string key = listGraph->toString();
                    if (cache.find(key) != cache.end()) {
                        vector<int> graphMappings = removedEdgeEntry.second;
                        unordered_map<int, unordered_set<int>> nodeNonCandidates = cache[key];//node-NonCandidates
                        for (size_t j = 0; j < listGraph->getNodeCount(); ++j) {
                            if(nonCandidates.find(graphMappings[j])!=nonCandidates.end()){
                                auto& nonCans = nonCandidates[graphMappings[j]];
                                if(nodeNonCandidates.find(j)!=nodeNonCandidates.end()){
                                    auto& nonCansToBeAdded = nodeNonCandidates[j];
                                    if (!nonCans.empty() && !nonCansToBeAdded.empty()) {
                                        cout << "size of nonCans before: " << nonCans.size() << endl;
                                        nonCans.insert(nonCansToBeAdded.begin(), nonCansToBeAdded.end());
                                        cout << "size of nonCans After: " << nonCans.size() << endl;
                                    }
                                }
                            }
                        }
                    }
            }
        }
            
        DFSSearch<NodeType, EdgeType> df(singleGraph, qry, singleGraph->getFreqThreshold(), nonCandidates);


        df.searchExistances();
        currentVariables=df.getResultVariables();
        vector<bool> copyNodeSignatures(nodeSignatures);
        int freq=df.getFrequencyOfPattern(nodeInstances,copyNodeSignatures,maxNodeLabel);

        if(freq>=singleGraph->getFreqThreshold())   
        {
            nonCandidates= df.getNonCandidates();
            nodeSignatures=copyNodeSignatures;
        }

        string code=lg->toString();
        if(code=="") cout<<"code is empty"<<endl;
        unordered_map<int,  unordered_set<int>> nonCands=nonCandidates;
        if(nonCands.empty()) cout<<"nonCands is empty"<<endl;

        cache[code]=nonCands;
        finalFrequency=freq;
    }
    return finalFrequency;
}

template <typename NodeType, typename EdgeType>
int DFSCode<NodeType, EdgeType>::compareTo(const DFSCode<NodeType, EdgeType>& other) const {
    auto ack1 = this->first;
    auto ack2 = other.first;
    while (ack1 && ack2 && ack1->compareTo(*ack2, *ack1) ){
        ack1 = shared_ptr<GSpanEdge<NodeType, EdgeType>>(ack1->next);
        ack2 = shared_ptr<GSpanEdge<NodeType, EdgeType>>(ack2->next);
    }
    if (!ack1) {
        return ack2 ? -1 : 0;
    } else if (!ack2) {
        return 1;
    } else {
        return ack1->compareTo(*ack2, *ack1);
    }
}

template <typename NodeType, typename EdgeType>
bool DFSCode<NodeType, EdgeType>::equals(const DFSCode<NodeType, EdgeType>& other) const {
    return compareTo(other) == 0;
}


// Assuming necessary includes and using declarations are present
template <typename NodeType, typename EdgeType>
vector<DFSCode<NodeType, EdgeType>> DFSCode<NodeType, EdgeType>::extend() {
    vector<DFSCode<NodeType, EdgeType>> children;
    cout << "Extending code: " <<endl<< this->lg->toString() << endl;

    int lastNode = this->lg->getNodeCount() - 1;

    Graph singleGraph = *this->singleGraph;
    vector<int> sortedFreqLabels = singleGraph.getSortedFreqLabels();

    vector<shared_ptr<Variable>> vrs = this->currentVariables;
    if (vrs.empty()) {
        cout << "aloooooooo" << endl;
    }

    // Find extensions of the last node
    Variable lastVariable = *vrs[lastNode];
    unordered_set<int> labelDC = lastVariable.getLabelsDistanceConstrainedWith();

    vector<pair<int, int>> pairs;
    for (int theLabelB : labelDC) {
        int index = find(sortedFreqLabels.begin(), sortedFreqLabels.end(), theLabelB) - sortedFreqLabels.begin();
        pairs.emplace_back(theLabelB, index);
    }
    sort(pairs.begin(), pairs.end(), [](const pair<int, int>& a, const pair<int, int>& b) {
        return a.second > b.second;
    });

    // Forward Edges
    int theLabelA = lastVariable.getLabel();
    for (const auto& currentPoint : pairs) {
        int label = currentPoint.first;
        int index = currentPoint.second;
        GSpanEdge<NodeType, EdgeType> gEdge(lastNode, lastNode + 1, find(sortedFreqLabels.begin(), sortedFreqLabels.end(), theLabelA) - sortedFreqLabels.begin(), 0, index, 0, theLabelA, label);
        if (this->last->compareTo(gEdge,*(this->last)) < 0) {
            auto curr=extend(gEdge, *this, 0);
            if(curr!=nullptr){
                children.push_back(*curr);
            }
        }
    }

    // Backward Edges
    vector<int> connected = lastVariable.getDistanceConstrainedWith();
    labelDC = lastVariable.getLabelsDistanceConstrainedWith();
    for (const auto& candidateVB : vrs) {
        if (candidateVB->getID() == lastVariable.getID()) continue;

        if (labelDC.find(candidateVB->getLabel()) != labelDC.end()) {
            bool isConstrainedWith = false;
            for (int connectedID : connected) {
                if (vrs[connectedID]->getID() == candidateVB->getID()) {
                    isConstrainedWith = true;
                    break;
                }
            }

            if (isConstrainedWith) continue;

            // Create Gedge
            int theLabelB = candidateVB->getLabel();
            GSpanEdge<NodeType, EdgeType> gEdge(lastNode, candidateVB->getID(), find(sortedFreqLabels.begin(), sortedFreqLabels.end(), theLabelA) - sortedFreqLabels.begin(), 0, find(sortedFreqLabels.begin(), sortedFreqLabels.end(), theLabelB) - sortedFreqLabels.begin(), 0, theLabelA, theLabelB);
            if (this->last->compareTo(gEdge,*(this->last)) < 0) {
                auto curr=extend(gEdge, *this, 1);
                if(curr!=nullptr){
                    children.push_back(*curr);
                }
            }
        }
    }
    // Find extensions of the rightmost Path
    int ackNode = lastNode;
    do {
        const GSpanEdge<NodeType, EdgeType> ack = *this->parents[ackNode];
        ackNode = ack.getNodeA();

        Variable currentVariable = *vrs[ackNode];
        unordered_set<int> labelDC = currentVariable.getLabelsDistanceConstrainedWith();
        vector<pair<int, int>> pairs;
        for (int theLabelB : labelDC) {
            int index = find(sortedFreqLabels.begin(), sortedFreqLabels.end(), theLabelB) - sortedFreqLabels.begin();
            pairs.emplace_back(theLabelB, index);
        }
        sort(pairs.begin(), pairs.end());

        // Create forward edges
        int theLabelA = currentVariable.getLabel();
        for (const auto& currentPoint : pairs) {
            int label = currentPoint.first;
            int index = currentPoint.second;
            GSpanEdge<NodeType, EdgeType> gEdge(ackNode, lastNode + 1, find(sortedFreqLabels.begin(), sortedFreqLabels.end(), theLabelA) - sortedFreqLabels.begin(), 0, index, 0, theLabelA, label);
            auto curr=extend(gEdge, *this, 0);
            if(curr!=nullptr){
                children.push_back(*curr);
            }
        }
    } while (ackNode > 0);
    return children;
}


template <typename NodeType, typename EdgeType>
shared_ptr<DFSCode<NodeType, EdgeType>> DFSCode<NodeType, EdgeType>::extend(GSpanEdge<NodeType, EdgeType> &gEdge, DFSCode<NodeType, EdgeType> &code,int type) {
    if(GspanExtension.find(gEdge.hashCode())!=GspanExtension.end()){return nullptr;}


    auto newGraph=code.getHPlistGraph()->DeepCopy();
    gEdge.addTo(*newGraph);
    unordered_map<int, unordered_set<int>> copyNonCandidates(code.nonCandidates);
    DFSCode<NodeType,EdgeType> newCode(code.sortedFreqLabels, code.getSingleGraph(), copyNonCandidates, newGraph, code.first, code.last, code.parents);
    GspanExtension[gEdge.hashCode()]=newCode.str;

    // Clone current DFS-List
    auto nextFirst = first->clone();
    auto nextLast = nextFirst;
    auto listGraph = newCode.getHPlistGraph();
    vector<shared_ptr<GSpanEdge<NodeType, EdgeType>>> nextParents(listGraph->getNodeCount());

    // Generate parent map
    nextParents[nextFirst->getNodeA()] = nextFirst;
    nextParents[nextFirst->getNodeB()] = nextFirst;

    for (auto ack = first->next; ack != nullptr; ack = ack->next) {
        nextLast->next = ack->clone();
        nextLast = shared_ptr<GSpanEdge<NodeType, EdgeType>>(nextLast->next);
        if (nextLast->isForward()) {
            nextParents[nextLast->getNodeB()] = nextLast;
        }
    }

    // Append new edge
    nextLast->next = make_shared<GSpanEdge<NodeType, EdgeType>>(gEdge);
    nextLast = shared_ptr<GSpanEdge<NodeType, EdgeType>>(nextLast->next);
    if (nextLast->isForward()) {
        nextParents[nextLast->getNodeB()] = nextLast;
    }

    // Get "new" DFSCode object
    if (currentVariables.empty()) {
        cout << "currentVariables==null" << endl;
    }

    unordered_map<int, unordered_set<int>> copyNonCandidates2(nonCandidates);
    return make_shared<DFSCode<NodeType, EdgeType>>(sortedFreqLabels, singleGraph, copyNonCandidates2,newGraph, nextFirst, nextLast, nextParents);
}

template <typename NodeType, typename EdgeType>
void DFSCode<NodeType, EdgeType>::finalizeIt() {
    parents.clear();
}


template <typename NodeType, typename EdgeType>
bool DFSCode<NodeType, EdgeType>::isCanonical() {

    // TODO: Implement canonical check
    vector<int> ackNodes(lg->getNodeCount(),-1);
    vector<int> usedNodes(lg->getNodeCount(),-1);
    vector<int> usedEdges(lg->getEdgeCount(),-1);
    MinExtension<NodeType, EdgeType> entry;
    entry.type=true;
    for(int node=lg->getNodeCount()-1;node>=0;node--){
        if(!lg->isValidNode(node)) continue;
        int nodeLabelIndex=find(sortedFreqLabels.begin(), sortedFreqLabels.end(), lg->getNodeLabel(node)) - sortedFreqLabels.begin();
        int foundEdge=-2;
        shared_ptr<GSpanEdge<NodeType, EdgeType>> ack=first;
        if (ack->getNodeA() == ack->getNodeB()) { // self edge
            int edge = lg->getEdge(node, node);
            if (edge != -1) {
                if (nodeLabelIndex < ack->getLabelAindex()) {
                    return false; // a smaller DFSCode is found
                }
                if (nodeLabelIndex == ack->getLabelAindex()) {
                    // only DFSCodes will searched which starts same as this
                    int edgeIndex = edge;
                    int edgeLabelIndex = 0;
                    if (edgeLabelIndex < ack->getEdgeLabel()) {
                        return false; // a smaller DFSCode is found
                    }
                    if (edgeLabelIndex == ack->getEdgeLabel()) {
                        // equal starting edge found
                        usedNodes[node] = 0;
                        ackNodes[0] = node;
                        usedEdges[edgeIndex] = 1;
                        foundEdge = edgeIndex;
                        ack = ack->next;
                    }
                }
            }
        } else { // no self-edges
            if (lg->getEdge(node, node) != -1) {
                return false; // a smaller DFSCode is found
            }
            if (nodeLabelIndex <= ack->getLabelAindex()) {
                // only DFSCodes will searched which starts same as this
                // first edge will be detected by recursion
                usedNodes[node] = 0;
                ackNodes[0] = node;
                foundEdge = -1;
            }
        }
        if (foundEdge > -2 && ack != nullptr) {// node is a start node
            MinExtension<NodeType, EdgeType>* exts = getExtensions(0,lg, node, usedEdges, usedNodes);
            entry.addAll(exts);
            // recursiv extension to find a smaller DFSCode
            if (!isCan(ack, entry, 0, usedNodes, usedEdges, ackNodes, lg)) {
                // a smaller DFSCode is found
                entry.removeAndFreeAll(exts);
                return false;
            }
            entry.removeAndFreeAll(exts);
        }
        usedNodes[node] = -1;
        if (foundEdge > -1) {
            usedEdges[foundEdge] = -1;
        }
    }
    return true;
}

template<typename NodeType, typename EdgeType>
bool DFSCode<NodeType, EdgeType>::isCan(shared_ptr<GSpanEdge<NodeType, EdgeType>> ackEdge, MinExtension<NodeType, EdgeType>& entry, int lastNode, vector<int> &usedNodes, vector<int> &usedEdges, vector<int> &ackNodes, shared_ptr<HPListGraph<NodeType, EdgeType>> graph){
    MinExtension<NodeType, EdgeType>* fir = entry.forward;
    for(MinExtension<NodeType, EdgeType>* ack = fir; ack->compareTo(*fir) == 0; ack = ack->forward){
        // for each extension that fits the first one
        // remove it from set
        MinExtension<NodeType, EdgeType>* next = entry.unlink(ack);

        if (usedEdges[ack->gEdgei] != -1) {
            // skip already used edges
            if (!isCan(ackEdge, entry, lastNode, usedNodes, usedEdges,
                    ackNodes, graph)) {
                // smaller DFSCode found
                entry.relink(ack, next);
                return false;
            }
        } else {
            if (ack->getNodeB() == -1) { // forward edge
                int tmp = ackEdge->compareTo(*ack,lastNode + 1);
                if (tmp > 0) {
                    // smaller DFSCode found
                    entry.relink(ack, next);
                    return false;
                }
                if (ackEdge->next == nullptr || tmp < 0) {
                    // smaller DFSCode found
                    entry.relink(ack, next);
                    return true;
                }
                // compute extensions from the new node
                usedNodes[ack->gNodeBi] = lastNode + 1;
                ackNodes[lastNode + 1] = ack->gNodeBi;
                usedEdges[ack->gEdgei] = 1;
                MinExtension<NodeType, EdgeType>* exts = getExtensions(lastNode+1, graph, ack->gNodeBi, usedEdges,usedNodes);
                entry.addAll(exts);
                // recursiv search
                if (!isCan(ackEdge->next, entry, lastNode + 1, usedNodes,
                        usedEdges, ackNodes, graph)) {
                    // smaller DFSCode found
                    entry.removeAndFreeAll(exts);
                    entry.relink(ack, next);
                    return false;
                }
                entry.removeAndFreeAll(exts);
                usedNodes[ack->gNodeBi] = -1;
                ackNodes[lastNode + 1] = -1;
                usedEdges[ack->gEdgei] = -1;
            } else { // backward edge
                int tmp = ackEdge->compareTo(*ack,ack->getNodeB());
                if (tmp > 0) {
                    // smaller DFSCode found
                    entry.relink(ack, next);
                    return false;
                }
                if (ackEdge->next == nullptr || tmp < 0) {
                    // smaller DFSCode found
                    entry.relink(ack, next);
                    return true;
                }
                // mark edge as used
                usedEdges[ack->gEdgei] = 1;
                // recursiv search
                if (!isCan(ackEdge->next, entry, lastNode, usedNodes,
                        usedEdges, ackNodes, graph)) {
                    // smaller DFSCode found
                    entry.relink(ack, next);
                    return false;
                }
                usedEdges[ack->gEdgei] = -1;
            }
        }
        entry.relink(ack, next);
    }
    return true;
}

template <typename NodeType, typename EdgeType>
MinExtension<NodeType, EdgeType>* DFSCode<NodeType, EdgeType>::getExtensions(int nodeA, shared_ptr<HPListGraph<NodeType, EdgeType>> lg, int gNodeA, vector<int>& usedEdges, vector<int>& usedNodes){
    MinExtension<NodeType, EdgeType>* last=nullptr;
    for (int i = lg->getDegree(gNodeA) - 1; i >= 0; --i) {
        // for each adjazent edge of A
        int edge = lg->getNodeEdge(gNodeA, i);
        int gNodeB = lg->getOtherNode(edge, gNodeA);
        int thelabelA = lg->getNodeLabel(gNodeA);
        int thelabelB = lg->getNodeLabel(gNodeB);
        if (usedEdges[edge] == -1) {
            // build extension for unused edges
            MinExtension<NodeType, EdgeType>* next = new MinExtension<NodeType, EdgeType>();
            next->set(nodeA,usedNodes[gNodeB],find(sortedFreqLabels.begin(), sortedFreqLabels.end(), thelabelA) - sortedFreqLabels.begin(),0,find(sortedFreqLabels.begin(), sortedFreqLabels.end(), thelabelB) - sortedFreqLabels.begin(),lg->getDirection(edge, gNodeA), edge, gNodeB, thelabelA, thelabelB);
            next->next = last;
            last = next;
        }
    }
    return last;
}

template <typename NodeType, typename EdgeType>
void DFSCode<NodeType, EdgeType>::release() {
    lg=nullptr;
}

template class DFSCode<int, double>;