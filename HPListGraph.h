#pragma once

#include <vector>
#include <map>
#include <string>
#include <memory>
#include <bitset>
using namespace std;



static int NODEA = 0, NODEB = 1, DIRECTION = 2,//edge_nodes_and_direction not used
		NEXTEMPTY = 0, EMPTYNODE = 0, EMPTYEDGE = 1, NODECOUNT = 2,EDGECOUNT = 3, MAXNODE = 4, MAXEDGE = 5, //status
        DEGREE = 0, INDEGREE = 1,OUTDEGREE = 2, FIRSTEDGE = 3, DEFAULTSIZE = 4, DEFAULTNODESIZE = 6,//node_edges
        INCOMING=-1,OUTGOING=1,UNDIRECTED=0;

template <typename NodeType, typename EdgeType>
class HPListGraph {
public:
    HPListGraph();
    HPListGraph(const string& name);
    HPListGraph(string name, int id, int nodesize, int edgesize);

    int addNodeIndex(NodeType label);
    int addEdgeIndex(int nodeA, int nodeB, EdgeType label, int direction);

    int getNodeCount() const;
    int getEdgeCount() const;
    NodeType getNodeLabel(int nodeIndex) const;
    EdgeType getEdgeLabel(int edgeIndex) const;
    int getEdge(int start, int end) const;
    int getOtherNode(int edge, int node) const;
    int getDirection(int edgeIndex) const;
    int getDirection(int edgeIndex, int nodeIndex) const;
    bool isValidNode(int nodeIndex) const;
    int getNodeEdge(int nodeIdx, int pos) const;

    vector<int> getEdgeIndices(int node) const;
    int getNodeA(int edgeIndex) const;
    int getNodeB(int edgeIndex) const;
    int getDegree(int nodeIdx) const;
    vector<vector<int>> getNodeEdges() const;
    vector<int> getEdgeNodesAndDirection() const;

    string toString();

    shared_ptr<HPListGraph<NodeType, EdgeType>> DeepCopy() const;
    bool removeEdge(int edgeIndex);
    bool removeNode(int nodeIndex);

    void changeNodeLabel(int nodeIndex, NodeType newLabel);

    // Additional methods as needed

    vector<bool> edges; // Adjust size as needed
    vector<bool> nodes; // Adjust size as needed
    
    /**
	 * stores for each node in the array[nodeIndex] the degree ([x][0]), the
	 * in/outdegree ([x][1/2]) and the connected edge [x][3..].
	 * 
	 * It also contains the single linked deleted list at [x][NEXTEMPTY] in each
	 * deleted node. -1 marks the end of this list.
	 */
    vector<vector<int>> node_edges;
    /**
	 * stores the first node of each edge at [edgeIdx*3+NODEA], the second node
	 * at [edgeIdx*3+NODEB] and the direction in respect to nodeA at
	 * [edgeIdx*3+DIRECTION].
	 * 
	 * It also contains the single linked deleted list at [edgeIdx*3+NEXTEMPTY]
	 * in each deleted edge. -1 marks the end of the list.
	 */
    vector<int> edge_nodes_and_direction;
    vector<NodeType> node_labels;
    vector<EdgeType> edge_labels;

private:

    static int ID;
    int id;
    string name;
    int nodeCount;
    int edgeCount;
};



template <typename NodeType, typename EdgeType> class Query{
    public:
    Query(HPListGraph<NodeType, EdgeType> lg) : lg(lg) {}
    HPListGraph<NodeType, EdgeType> getListGraph(){return lg;}
    vector<vector<int>> getConnectedLabels();

    private:
    HPListGraph<NodeType, EdgeType> lg;
};

