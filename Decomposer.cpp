#include "Decomposer.h"
#include "HPListGraph.h"
#include <stack>
#include <cassert>
#include <algorithm>
using namespace std;

template <typename NodeType, typename EdgeType>
Decomposer<NodeType, EdgeType>::Decomposer(shared_ptr<DFSCode<NodeType, EdgeType>> code)
    : code(code), listGraph(nullptr) {
    mappings = vector<unordered_map<shared_ptr<HPListGraph<NodeType, EdgeType>>, vector<int>>>();
}

template <typename NodeType, typename EdgeType>
Decomposer<NodeType, EdgeType>::Decomposer(shared_ptr<HPListGraph<NodeType, EdgeType>> listGraph)
    : code(nullptr), listGraph(listGraph) {
    mappings = vector<unordered_map<shared_ptr<HPListGraph<NodeType, EdgeType>>, vector<int>>>();
}

template <typename NodeType, typename EdgeType>
vector<unordered_map<shared_ptr<HPListGraph<NodeType, EdgeType>>, vector<int>>> Decomposer<NodeType, EdgeType>::getMappings() const {
    return mappings;
}

template <typename NodeType, typename EdgeType>
void Decomposer<NodeType, EdgeType>::printResults() const {
    for (size_t i = 0; i < mappings.size(); ++i) {
        const auto& currentMap = mappings[i];
        cout << "when removing edge " << i << endl;
        for (const auto& entry : currentMap) {
            cout << entry.first << endl;
            cout << "with mappings: " << endl;
            const auto& maps = entry.second;
            for (size_t j = 0; j < maps.size(); ++j) {
                cout << j << " : " << maps[j] << endl;
            }
            cout << "-------------" << endl;
        }
        cout << "*************************************************" << endl;
    }
}

template <typename NodeType, typename EdgeType>
void Decomposer<NodeType, EdgeType>::decompose() {
    shared_ptr<HPListGraph<NodeType, EdgeType>> currentGraph = listGraph;
    vector<int> colored;

    for (int i = 0; i < currentGraph->getEdgeCount(); ++i) {
        colored = vector<int>(currentGraph->getNodeCount(), 0);
        int currentEdge = i;
        shared_ptr<HPListGraph<NodeType, EdgeType>> newGraph = currentGraph->DeepCopy();
        newGraph->removeEdge(currentEdge);
        unordered_map<shared_ptr<HPListGraph<NodeType, EdgeType>>, vector<int>> currentEdgeMapping;
        for (int j = 0; j < newGraph->getNodeCount(); ++j) {
            shared_ptr<HPListGraph<NodeType, EdgeType>> connectedComp = make_shared<HPListGraph<NodeType, EdgeType>>();
            vector<int> mapping;

            int nodeID = j;//start from here and search
            if (colored[j] == 1)
                continue;

            stack<int> DFSstack;
            DFSstack.push(nodeID);

            connectedComp->addNodeIndex(newGraph->getNodeLabel(nodeID));
            mapping.push_back(nodeID);

            while (!DFSstack.empty()) {
                int currentNodeIDmapping = DFSstack.top();
                DFSstack.pop();
                if (colored[currentNodeIDmapping] == 1)
                    continue;

                colored[currentNodeIDmapping] = 1;

                for (int pos=FIRSTEDGE;pos<newGraph->getEdgeIndices(currentNodeIDmapping)[DEGREE]+FIRSTEDGE;pos++) {
                    int edge=newGraph->getEdgeIndices(currentNodeIDmapping)[pos];
                    int otherNodeMapping = newGraph->getOtherNode(edge, currentNodeIDmapping);
                    if(otherNodeMapping==-1) continue;
                    if (colored[otherNodeMapping] == 1)
                        continue;

                    auto otherNodeIt = find(mapping.begin(), mapping.end(), otherNodeMapping);
                    auto currentNodeIt = find(mapping.begin(), mapping.end(), currentNodeIDmapping);
                    
                    int currentNodeID = currentNodeIt - mapping.begin();
                    int otherNode;
                    if(currentNodeIt == mapping.end()) {
                        currentNodeID=-1;
                    }
                    
                    if (otherNodeIt == mapping.end()) {
                        otherNode = connectedComp->getNodeCount();
                        connectedComp->addNodeIndex(newGraph->getNodeLabel(otherNodeMapping));
                        mapping.push_back(otherNodeMapping);
                    } else {
                        otherNode = otherNodeIt - mapping.begin();
                    }

                    connectedComp->addEdgeIndex(currentNodeID, otherNode, 0, newGraph->getDirection(edge, currentNodeIDmapping));

                    DFSstack.push(otherNodeMapping);
                }
            }
            if (connectedComp->getNodeCount() > 1 && find(mapping.begin(), mapping.end(), currentGraph->getNodeCount() - 1) != mapping.end())
                currentEdgeMapping[connectedComp] = mapping;
        }
        mappings.push_back(currentEdgeMapping);
    }
}

template class Decomposer<int, double>;