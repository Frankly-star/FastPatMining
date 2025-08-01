#include "HPListGraph.h"
#include <stdexcept>
#include <iostream>
#include <cassert>
using namespace std;

int DELETE=-1;


template <typename NodeType, typename EdgeType>
HPListGraph<NodeType, EdgeType>::HPListGraph() : name(""),nodeCount(0),edgeCount(0) {}

template <typename NodeType, typename EdgeType>
HPListGraph<NodeType, EdgeType>::HPListGraph(const string& name) : name(name),nodeCount(0),edgeCount(0) {}

template <typename NodeType, typename EdgeType>
HPListGraph<NodeType, EdgeType>::HPListGraph(string name, int id, int nodesize, int edgesize) : name(name), id(id) {
    node_edges=vector<vector<int>>(nodesize,vector<int>(DEFAULTNODESIZE,0));
    edge_nodes_and_direction=vector<int>(edgesize,0);
    node_labels=vector<NodeType>(nodesize,0);
    edge_labels=vector<EdgeType>(edgesize,0);
    nodeCount=0;
    edgeCount=0;
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::addNodeIndex(NodeType label) {
    int index = node_labels.size();
    node_labels.emplace_back(label);
    node_edges.emplace_back();
    for(int i=index;i<node_edges.size();i++){
        node_edges[i]=vector<int>(DEFAULTNODESIZE,0);
    }
    nodes.emplace_back(true);
    nodeCount++;
    return index;
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::addEdgeIndex(int nodeA, int nodeB, EdgeType label, int direction) {
    if (nodeA >= node_labels.size() || nodeB >= node_labels.size()) {
        throw out_of_range("Node index out of range");
    }
    int index = edge_labels.size();
    edge_labels.emplace_back(label);
    edge_nodes_and_direction.emplace_back(nodeA);
    edge_nodes_and_direction.emplace_back(nodeB);
    edge_nodes_and_direction.emplace_back(direction);
    int posA=++node_edges[nodeA][DEGREE]+FIRSTEDGE-1;
    if (posA>=node_edges[nodeA].size()) node_edges[nodeA].resize(posA+1);
    node_edges[nodeA][posA]=index;
    int posB=++node_edges[nodeB][DEGREE]+FIRSTEDGE-1;
    if (posB>=node_edges[nodeB].size()) node_edges[nodeB].resize(posB+1);
    node_edges[nodeB][posB]=index;
    edges.emplace_back(true);
    edgeCount++;
    return index;
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getNodeCount() const {
    return nodeCount;
}

template <typename NodeType, typename EdgeType>
vector<int> HPListGraph<NodeType, EdgeType>::getEdgeNodesAndDirection() const {
    return edge_nodes_and_direction;
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getEdgeCount() const {
    return edgeCount;
}

template <typename NodeType, typename EdgeType>
vector<vector<int>> HPListGraph<NodeType, EdgeType>::getNodeEdges() const {
    return node_edges;
}

template <typename NodeType, typename EdgeType>
NodeType HPListGraph<NodeType, EdgeType>::getNodeLabel(int nodeIndex) const {
    if (nodeIndex >= node_labels.size()) {
        return -1;
        throw out_of_range("Node index out of range");
    }
    return node_labels[nodeIndex];
}

template <typename NodeType, typename EdgeType>
EdgeType HPListGraph<NodeType, EdgeType>::getEdgeLabel(int edgeIndex) const {
    if (edgeIndex >= edge_labels.size()) {
        return -1;
        throw out_of_range("Edge index out of range");
    }
    return edge_labels[edgeIndex];
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getEdge(int nodeA, int nodeB) const {
    vector<int> nodesA = node_edges[nodeA];
    for (int i = nodesA[DEGREE] + FIRSTEDGE - 1; i >= FIRSTEDGE; --i) {
        int edgeIdx = nodesA[i];
        int NA = edge_nodes_and_direction[edgeIdx * 3 + NODEA];
        int NB = edge_nodes_and_direction[edgeIdx * 3 + NODEB];
        int Dir = edge_nodes_and_direction[edgeIdx * 3+ DIRECTION];
        if ((NA == nodeA && NB == nodeB && Dir != -1)
                || (NA == nodeB && NB == nodeA && Dir != 1)) {
            return edgeIdx;
        }
    }    
    return -1; // NO_EDGE
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getOtherNode(int edgeIndex, int nodeIdx) const {
    if (edge_nodes_and_direction[edgeIndex * 3 + NODEA] == nodeIdx) {
        return edge_nodes_and_direction[edgeIndex * 3 + NODEB];
    }
    return edge_nodes_and_direction[edgeIndex * 3 + NODEA];
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getDirection(int edgeIndex) const {
    return edge_nodes_and_direction[edgeIndex * 3 + 2];
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getDirection(int edgeIndex, int nodeIndex) const {
		if (edge_nodes_and_direction[edgeIndex * 3 + NODEA] == nodeIndex) {
			return edge_nodes_and_direction[edgeIndex * 3 + DIRECTION];
		}
		if (edge_nodes_and_direction[edgeIndex * 3 + NODEB] == nodeIndex) {
			return -edge_nodes_and_direction[edgeIndex * 3 + DIRECTION];
		}
		cout<<"node index "<< nodeIndex << " is invalid for the edge" << edgeIndex << "!";
        return -1;
	}

template <typename NodeType, typename EdgeType>
vector<int> HPListGraph<NodeType, EdgeType>::getEdgeIndices(int node) const {
    return node_edges[node];
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getNodeA(int edgeIndex) const {
    return edge_nodes_and_direction[edgeIndex * 3];
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getNodeB(int edgeIndex) const {
    return edge_nodes_and_direction[edgeIndex * 3 + 1];
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getDegree(int nodeIdx) const {
    return node_edges[nodeIdx][DEGREE];
}


template <typename NodeType, typename EdgeType>
string HPListGraph<NodeType, EdgeType>::toString(){
    string text = "";
	//text += "t # " + graph.getName() + "\n";
	for (int nodeIdx = 0; nodeIdx < nodes.size() && nodes[nodeIdx]!=0; nodeIdx++) 
	{
		int label= getNodeLabel(nodeIdx);
		text += "v " + to_string(nodeIdx) + " "+ to_string(label) + "\n";
			
	}
		
	for (int edgeIdx = 0; edgeIdx < edge_labels.size(); edgeIdx++) 
	{
        if(edges[edgeIdx]==0) continue;
		int node1=this->getNodeA(edgeIdx);
		int node2=this->getNodeB(edgeIdx);
		int edgeLabel=static_cast<int>(this->getEdgeLabel(edgeIdx));
		if(this->getDirection(edgeIdx)>=0)
		{text += "e " + to_string(node1)+ " " + to_string(node2)+ " " + to_string(edgeLabel) + "\n";}
		else
		{text += "e " + to_string(node2)+ " " + to_string(node1)+ " " + to_string(edgeLabel) + "\n";}
	}
    name=text;
	return text;
}
// Additional methods as needed

template <typename NodeType, typename EdgeType>
shared_ptr<HPListGraph<NodeType, EdgeType>> HPListGraph<NodeType, EdgeType>::DeepCopy() const {
    assert(!node_edges.empty() && !node_edges[0].empty() && "clone(): original wrong");

    int ns = node_labels.size();
    int es = edge_labels.size();
    auto ret = make_shared<HPListGraph<NodeType, EdgeType>>(name, ++ID, ns, es);

    assert(node_edges.size() == ns && "clone(): node_edges.length wrong");
    assert(ret->node_edges.size() == ns && "clone(): node_edges.length wrong");

    for (int i = ns - 1; i >= 0; --i) {
        ret->node_edges[i] = node_edges[i];
    }
    ret->edge_nodes_and_direction = edge_nodes_and_direction;
    ret->node_labels = node_labels;
    ret->edge_labels = edge_labels;
    ret->nodes = nodes;
    ret->edges = edges;
    ret->nodeCount=nodeCount;
    ret->edgeCount=edgeCount;

    assert(!ret->node_edges.empty() && !ret->node_edges[0].empty() && "clone(): original");

    return ret;
}

template <typename NodeType, typename EdgeType>
bool HPListGraph<NodeType, EdgeType>::removeEdge(int edgeIndex) {
    if (edgeIndex >= edges.size()||edgeIndex<0||edge_labels[edgeIndex]==DELETE) {
        return false;
    }

    if(edges[edgeIndex]==0) return false;

    //Remove node_edges about NODEA
    int lastPos=--node_edges[edge_nodes_and_direction[edgeIndex * 3 + NODEA]][DEGREE]+FIRSTEDGE;
    int i=lastPos;
    while (node_edges[edge_nodes_and_direction[edgeIndex * 3 + NODEA]][i]!=edgeIndex)
    {
        i--;
    }
    node_edges[edge_nodes_and_direction[edgeIndex * 3 + NODEA]][i]=node_edges[edge_nodes_and_direction[edgeIndex * 3 + NODEA]][lastPos];

    //Remove node_edges about NODEB
    lastPos=--node_edges[edge_nodes_and_direction[edgeIndex * 3 + NODEB]][DEGREE]+FIRSTEDGE;
    i=lastPos;
    while (node_edges[edge_nodes_and_direction[edgeIndex * 3 + NODEB]][i]!=edgeIndex)
    {
        i--;
    }
    node_edges[edge_nodes_and_direction[edgeIndex * 3 + NODEB]][i]=node_edges[edge_nodes_and_direction[edgeIndex * 3 + NODEB]][lastPos];

    // Clear the edge from the bitset
    edges[edgeIndex]=0;

    // Optionally, clear the edge label and nodes from edge_nodes_and_direction
    edge_labels[edgeIndex] = DELETE; // Reset the label to default
    edge_nodes_and_direction[edgeIndex * 3] = DELETE; // Invalidate the nodeA
    edge_nodes_and_direction[edgeIndex * 3 + 1] = DELETE; // Invalidate the nodeB
    edge_nodes_and_direction[edgeIndex * 3 + 2] = 0; // Reset the direction
    edgeCount--;
    return true;
}

template <typename NodeType, typename EdgeType>
bool HPListGraph<NodeType, EdgeType>::removeNode(int nodeIndex) {
    if (nodeIndex >= nodes.size()||nodeIndex<0||nodes[nodeIndex]==DELETE) {
        return false;
    }
    vector<int> nodeEdges=node_edges[nodeIndex];
    for(int eii = nodeEdges[DEGREE] + FIRSTEDGE - 1; eii >= FIRSTEDGE; --eii)
    {
        removeEdge(nodeEdges[eii]);
    }
    nodes[nodeIndex]=DELETE;
    nodeCount--;
    return true;
}

template <typename NodeType, typename EdgeType>
void HPListGraph<NodeType, EdgeType>::changeNodeLabel(int nodeIndex, NodeType newLabel) {
    node_labels[nodeIndex] = newLabel;
}

template <typename NodeType, typename EdgeType>
vector<vector<int>> Query<NodeType, EdgeType>::getConnectedLabels() {
     vector<vector<int>> connectedLabels;
     for(int edgeIdx = 0; edgeIdx < lg.edge_labels.size() && lg.edges[edgeIdx]!=0; edgeIdx++) {//edges[edgeIdx]!=0可能会出现问题
        int nodeA = lg.getNodeA(edgeIdx);
        int labelA = lg.getNodeLabel(nodeA);
        int nodeB = lg.getNodeB(edgeIdx);
        int labelB = lg.getNodeLabel(nodeB);
        connectedLabels.push_back({nodeA, labelA, nodeB, labelB});
     }
     return connectedLabels;
}

template <typename NodeType, typename EdgeType>
bool HPListGraph<NodeType, EdgeType>::isValidNode(int nodeIndex) const {
    return nodes[nodeIndex] != DELETE;
}

template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::getNodeEdge(int nodeIdx, int pos) const {
    return node_edges[nodeIdx][FIRSTEDGE + pos];
}

// Explicit template instantiation
template class HPListGraph<int, double>;
template <typename NodeType, typename EdgeType>
int HPListGraph<NodeType, EdgeType>::ID = 0;


template class Query<int, double>;