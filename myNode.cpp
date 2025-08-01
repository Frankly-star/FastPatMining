#include <iostream>
#include <algorithm>
#include <map>
#include <sstream>
#include "myNode.h"
#include "Graph.h"
#include "HPListGraph.h"
using namespace std;

myNode::myNode(int ID, const vector<int>& label)
    : ID(ID)
    , label(label)
{
}

myNode::myNode(shared_ptr<myNode> node)
    : ID(node->getID())
    , label(node->getLabel())
{
}

void myNode::addLabel(int label) {
    this->label.push_back(label);
}

int myNode::getOutDegree(int label) const {
    auto it = reachableNodes.find(label);
    if (it == reachableNodes.end()) {
        return 0;
    }
    return it->second.size();
}

void myNode::addreachableNode(shared_ptr<myNode> node,const map<int, map<int, shared_ptr<myNode>>>& freqNodesByLabel) 
{
    const vector<int>& reachableLabels = node->getLabel();
    
    for (int reachableLabel : reachableLabels) {
        if (freqNodesByLabel.find(reachableLabel) == freqNodesByLabel.end() && !freqNodesByLabel.empty()) {
            continue;
        }
        
        auto& list = reachableNodes[reachableLabel];
        if (find(list.begin(), list.end(), node->getID()) == list.end()) {
            list.push_back(node->getID());
        }
    }

}

void myNode::printOutReachableNodes() const {
    for (const auto& pair : reachableNodes) {
        for (int nodeId : pair.second) {
            cout << "Node: " << ID << " is within reach of Node " << nodeId << endl;
        }
    }
}

void myNode::setReachableNodes(DijkstraEngine& dj,const map<int, map<int, shared_ptr<myNode>>>& freqNodesByLabel)
{
    for (const auto& labelPair : freqNodesByLabel) {
        for (const auto& nodePair : labelPair.second) {
            if (ID == nodePair.second->getID()) {
                continue;
            }
            double dist = dj.getShortestDistance(nodePair.second->getID());
            if (dist != numeric_limits<double>::max()) {
                addreachableNode(nodePair.second, freqNodesByLabel);
            }
        }
    }
}

void myNode::setReachableNodes_1hop(Graph* graph, const map<int, map<int, shared_ptr<myNode>>>& freqNodesByLabel,double distanceThreshold) {
    vector<int> edgeIndices = graph->getListGraph()->getEdgeIndices(getID());
    for (int pos=FIRSTEDGE;pos<edgeIndices[DEGREE]+FIRSTEDGE;pos++) {
        int edge = edgeIndices[pos];
        auto otherNode = graph->getNode(graph->getListGraph()->getOtherNode(edge, getID()));
        const vector<int>& labels = otherNode->getLabel();


        for (int label : labels) {
            if (freqNodesByLabel.find(label) != freqNodesByLabel.end()) {
                addreachableNode(otherNode, freqNodesByLabel);
            }
        }

    }
}

bool myNode::hasReachableNodes() const {
    return !reachableNodes.empty();
}

vector<int> myNode::getRechableWithNodeIDs(int label) const {
    auto it = reachableNodes.find(label);
    if (it == reachableNodes.end()) {
        return vector<int>();
    }
    return vector<int>(it->second.begin(), it->second.end());
}
