#include "GSpanEdge.h"
using namespace std;

template <typename NodeType, typename EdgeType>
GSpanEdge<NodeType, EdgeType>::GSpanEdge():next(nullptr) {
}

template <typename NodeType, typename EdgeType>
GSpanEdge<NodeType, EdgeType>::GSpanEdge(int nodeA, int nodeB, int labelAindex, int edgeLabel, int labelBindex, int direction, int THElabelA, int THElabelB):next(nullptr) {
    this->nodeA = nodeA;
    this->nodeB = nodeB;
    this->edgeLabel = edgeLabel;
    this->direction = direction;
    if (direction == 0 && nodeA == 0 && nodeB == 1&& labelAindex > labelBindex) {
        this->labelAindex = labelBindex;
        this->labelBindex = labelAindex;
        this->ThelabelA = THElabelB;
        this->ThelabelB = THElabelA;
    } else {
        this->labelAindex = labelAindex;
        this->labelBindex = labelBindex;
        this->ThelabelA = THElabelA;
        this->ThelabelB = THElabelB;
    }
}

template <typename NodeType, typename EdgeType>
void GSpanEdge<NodeType, EdgeType>::set(int nodeA, int nodeB, int labelAindex, int edgeLabel, int labelBindex, int direction, int THElabelA, int THElabelB) {
    this->nodeA = nodeA;
    this->nodeB = nodeB;
    this->edgeLabel = edgeLabel;
    this->direction = direction;
    this->labelAindex = labelAindex;
    this->labelBindex = labelBindex;
    this->ThelabelA = THElabelA;
    this->ThelabelB = THElabelB;
}

template <typename NodeType, typename EdgeType>
shared_ptr<GSpanEdge<NodeType, EdgeType>> GSpanEdge<NodeType, EdgeType>::clone() const {
    auto newEdge=make_shared<GSpanEdge<NodeType, EdgeType>>(nodeA, nodeB,
				labelAindex, edgeLabel, labelBindex, direction, ThelabelA, ThelabelB);
    return newEdge;
}

template <typename NodeType, typename EdgeType>
int GSpanEdge<NodeType, EdgeType>::compareTo(const GSpanEdge<NodeType, EdgeType>& other,const GSpanEdge<NodeType, EdgeType>& thisedge) const {
    if (thisedge.nodeA == other.nodeA) {
        if (thisedge.nodeB != other.nodeB) {
            return thisedge.nodeB - other.nodeB;
        }
        if (thisedge.direction != other.direction) {
            return other.direction - thisedge.direction;
        }
        if (thisedge.labelAindex != other.labelAindex) {
            return thisedge.labelAindex - other.labelAindex;
        }
        if (thisedge.edgeLabel != other.edgeLabel) {
            return thisedge.edgeLabel - other.edgeLabel;
        }
        return thisedge.labelBindex - other.labelBindex;
    } else {
        if (thisedge.nodeA < thisedge.nodeB) {
            if (thisedge.nodeB == other.nodeA) {
                return -1;
            } else {
                if (other.nodeA > thisedge.nodeA) {
                    if (other.nodeA > thisedge.nodeB) {
                        return -1;
                    } else {
                        return 1;
                    }
                } else {
                    if (thisedge.nodeA >= other.nodeB) {
                        return 1;
                    } else {
                        return -1;
                    }
                }
            }
        } else if (other.nodeA < thisedge.nodeB) {
            if (thisedge.nodeB == other.nodeA) {
                return 1;
            } else {
                if (other.nodeA > thisedge.nodeA) {
                    if (other.nodeA >= thisedge.nodeB) {
                        return -1;
                    } else {
                        return 1;
                    }
                } else {
                    if (thisedge.nodeA > other.nodeB) {
                        return 1;
                    } else {
                        return -1;
                    }
                }
            }
        } else {
            return thisedge.nodeA - other.nodeA;
        }
    }
}

template <typename NodeType, typename EdgeType>
int GSpanEdge<NodeType, EdgeType>::compareTo(const MinExtension<NodeType, EdgeType>& other,int nodeB) const {
    if (this->nodeA == other.nodeA) {
        if (this->nodeB != nodeB) {
            return this->nodeB - nodeB;
        }
        if (this->direction != other.direction) {
            return other.direction - this->direction;
        }
        if (this->labelAindex != other.labelAindex) {
            return this->labelAindex - other.labelAindex;
        }
        if (this->edgeLabel != other.edgeLabel) {
            return this->edgeLabel - other.edgeLabel;
        }
        // TODO changed here<<!!
        return this->labelBindex - other.labelBindex;
    } else {
        // schreiben
        if (this->nodeA < this->nodeB) {
            if (this->nodeB == other.nodeA) {
                return -1; // see paper
            } else {
                if (other.nodeA > this->nodeA) {
                    if (other.nodeA > this->nodeB) {
                        return -1;
                    } else {
                        return 1;
                    }
                } else {
                    if (this->nodeA >= nodeB) {
                        return 1;
                    } else {
                        return -1;
                    }
                }
            }
        } else if (other.nodeA < nodeB) {
            if (nodeB == this->nodeA) {
                return 1; // see paper
            } else {
                if (other.nodeA > this->nodeA) {
                    if (other.nodeA >= this->nodeB) {
                        return -1;
                    } else {
                        return 1;
                    }
                } else {
                    if (this->nodeA > nodeB) {
                        return 1;
                    } else {
                        return -1;
                    }
                }
            }
        } else { // compare two backwards edges with different nodeA
            return this->nodeA - other.nodeA;
        }
    }
}

template <typename NodeType, typename EdgeType>
bool GSpanEdge<NodeType, EdgeType>::equals(const GSpanEdge<NodeType, EdgeType>& other) const {
    return compareTo(other, *this) == 0;
}

template <typename NodeType, typename EdgeType>
int GSpanEdge<NodeType, EdgeType>::hashCode() const {
    return (nodeA << 20) + (nodeB << 16) + (labelAindex << 12) + (labelBindex << 8) + (edgeLabel << 4) + direction;
}

template <typename NodeType, typename EdgeType>
bool GSpanEdge<NodeType, EdgeType>::isForward() const {
    return nodeA < nodeB;
}


template <typename NodeType, typename EdgeType>
string GSpanEdge<NodeType, EdgeType>::toString() const {
    return "(" + to_string(nodeA) + " " + to_string(nodeB) + ": " + to_string(labelAindex) + " " + to_string(edgeLabel) + " " + to_string(labelBindex) + " " + to_string(direction) + ")";
}

template <typename NodeType, typename EdgeType>
void GSpanEdge<NodeType, EdgeType>::addTo(HPListGraph<NodeType, EdgeType>& graph) {
    if (graph.getNodeCount() == nodeA) {
        graph.addNodeIndex(ThelabelA);
    }
    if (graph.getNodeCount() == nodeB) {
        graph.addNodeIndex(ThelabelB);
    }
    graph.addEdgeIndex(nodeA, nodeB, 0, direction);
}