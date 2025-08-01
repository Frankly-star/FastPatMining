#pragma once
#include <iostream>
using namespace std;

template <typename NodeType, typename EdgeType>
class MinExtension {
public:
    MinExtension();

    int getTheLabelA() const { return ThelabelA; }
    int getTheLabelB() const { return ThelabelB; }
    int getNodeB() const { return nodeB; }
    int getNodeA() const { return nodeA; }
    int getLabelAindex() const { return labelAindex; }
    int getLabelBindex() const { return labelBindex; }
    int getEdgeLabel() const { return edgeLabel; }
    int getDirection() const { return direction; }
    bool equals(const MinExtension<NodeType, EdgeType>& other) const;
    int hashCode() const;
    int compareTo(const MinExtension<NodeType, EdgeType>& other) const;
    int compareSameA(const MinExtension<NodeType, EdgeType>& other) const;
    bool add(MinExtension<NodeType, EdgeType>* extension);
    void addAll(MinExtension<NodeType, EdgeType>* ext);
    void clear();
    bool isEmpty() const;
    void relink(MinExtension<NodeType, EdgeType>* extension, MinExtension<NodeType, EdgeType>* next);
    bool removeAndFree(MinExtension<NodeType, EdgeType>* extension);
    bool removeAndFreeAll(MinExtension<NodeType, EdgeType>* ext);
    int size() const;
    MinExtension<NodeType, EdgeType>* unlink(MinExtension<NodeType, EdgeType>* extension);


    int gNodeBi;
    int gEdgei;    
    bool type;
    MinExtension<NodeType, EdgeType>* set(int nodeA, int nodeB, int labelAindex, int edgeLabel, int labelBindex, int dir, int gEdge, int gNodeB, int theLabelA, int theLabelB);
    MinExtension<NodeType, EdgeType>* forward;
    MinExtension<NodeType, EdgeType>* backward;
    MinExtension<NodeType, EdgeType>* next;
    int size_;

    int nodeA, nodeB;
    int labelAindex, labelBindex;
    int edgeLabel, direction;
    int ThelabelA, ThelabelB;

};


template class MinExtension<int, double>;
