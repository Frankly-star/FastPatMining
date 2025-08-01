#pragma once
#include<iostream>
#include <string>
#include <memory>
#include "HPListGraph.h"
#include "MinExtension.h"
using namespace std;
template <typename NodeType, typename EdgeType>
class GSpanEdge {
public:
    GSpanEdge();
    GSpanEdge(int nodeA, int nodeB, int labelAindex, int edgeLabel, int labelBindex, int direction, int THElabelA, int THElabelB);
    void set(int nodeA, int nodeB, int labelAindex, int edgeLabel, int labelBindex, int direction, int THElabelA, int THElabelB);
    shared_ptr<GSpanEdge<NodeType, EdgeType>> clone() const;
    int compareTo(const GSpanEdge<NodeType, EdgeType>& other,const GSpanEdge<NodeType, EdgeType>& thisedge) const;
    int compareTo(const MinExtension<NodeType, EdgeType>& other,int nodeB) const;
    bool equals(const GSpanEdge<NodeType, EdgeType>& other) const;
    int hashCode() const;
    bool isForward() const;
    string toString() const;
    int getTheLabelA() const { return ThelabelA; }
    int getTheLabelB() const { return ThelabelB; }
    int getNodeB() const { return nodeB; }
    int getNodeA() const { return nodeA; }
    int getLabelAindex() const { return labelAindex; }
    int getLabelBindex() const { return labelBindex; }
    int getEdgeLabel() const { return edgeLabel; }
    int getDirection() const { return direction; }
    void addTo(HPListGraph<NodeType, EdgeType>& graph);
    shared_ptr<GSpanEdge<NodeType, EdgeType>> getnext(){return next;}
    shared_ptr<GSpanEdge<NodeType, EdgeType>> next;

    // Override the equality operator
    bool operator==(const GSpanEdge& other) const {
        return compareTo(other, *this) == 0;
    }


private:
    int nodeA, nodeB;
    int labelAindex, labelBindex;
    int edgeLabel, direction;
    int ThelabelA, ThelabelB;
};

template class GSpanEdge<int, double>;