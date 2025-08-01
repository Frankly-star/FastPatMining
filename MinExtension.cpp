#include <iostream>
#include "MinExtension.h"
#include "DFSCode.h" 
using namespace std;

template <typename NodeType, typename EdgeType>
MinExtension<NodeType, EdgeType>::MinExtension() : forward(nullptr), backward(nullptr), gNodeBi(0), gEdgei(0),size_(0){
    // Constructor implementation
    GSpanEdge<NodeType,EdgeType>();
    this->forward = this->backward = this;
    this->nodeA = 0;
    this->nodeB = 0;
    this->edgeLabel = 0;
    this->direction = 0;
    this->labelAindex = 0;
    this->labelBindex = 0;
    this->ThelabelA = 0;
    this->ThelabelB = 0;
    this->gNodeBi = 0;
    this->gEdgei = 0;
    this->type = false;
}


template <typename NodeType, typename EdgeType>
int MinExtension<NodeType, EdgeType>::compareSameA(const MinExtension<NodeType, EdgeType>& other) const {
    if (this->getNodeB() != other.getNodeB()) {
        return this->getNodeB() - other.getNodeB();
    }
    if (this->getDirection() != other.getDirection()) {
        return other.getDirection() - this->getDirection();
    }
    if (this->getEdgeLabel() != other.getEdgeLabel()) {
        return this->getEdgeLabel() - other.getEdgeLabel();
    }
    return this->getLabelBindex() - other.getLabelBindex();
}

template <typename NodeType, typename EdgeType>
int MinExtension<NodeType, EdgeType>::compareTo(const MinExtension<NodeType, EdgeType>& other) const {
    if(this->type) return 1;
    if (this->getNodeB() == -1 && other.getNodeB() != -1) {
        return 1;
    }
    if (other.getNodeB() == -1 && this->getNodeB() != -1) {
        return -1;
    }
    if (this->getNodeB() == -1) {
        if (this->getNodeA() != other.getNodeA()) {
            return other.getNodeA() - this->getNodeA();
        }
        return compareSameA(other);
    } else {
        if (this->getNodeA() != other.getNodeA()) {
            return this->getNodeA() - other.getNodeA();
        }
        return compareSameA(other);
    }
}

template <typename NodeType, typename EdgeType>
bool MinExtension<NodeType, EdgeType>::equals(const MinExtension<NodeType, EdgeType>& other) const {
    return compareTo(other) == 0;
}

template <typename NodeType, typename EdgeType>
int MinExtension<NodeType, EdgeType>::hashCode() const {
    return (gNodeBi << 8) + gEdgei;
}

template <typename NodeType, typename EdgeType>
MinExtension<NodeType, EdgeType>* MinExtension<NodeType, EdgeType>::set(int nodeA, int nodeB, int labelAindex, int edgeLabel, int labelBindex, int dir, int gEdge, int gNodeB, int theLabelA, int theLabelB) {
    this->nodeA = nodeA;
    this->nodeB = nodeB;
    this->edgeLabel = edgeLabel;
    this->direction = direction;
    this->labelAindex = labelAindex;
    this->labelBindex = labelBindex;
    this->ThelabelA = theLabelA;
    this->ThelabelB = theLabelB;
    this->gNodeBi = gNodeB;
    this->gEdgei = gEdge;
    return this;
}



template <typename NodeType, typename EdgeType>
bool MinExtension<NodeType, EdgeType>::add(MinExtension<NodeType, EdgeType>* extension) {
    MinExtension<NodeType, EdgeType>* ack = this;
    while (ack->forward->compareTo(*extension) < 0) {
        ack = ack->forward;
    }
    extension->forward = ack->forward;
    extension->backward = ack;
    ack->forward = extension->forward->backward = extension;
    ++size_;
    return true;
}

template <typename NodeType, typename EdgeType>
void MinExtension<NodeType, EdgeType>::addAll(MinExtension<NodeType, EdgeType>* ext) {
    while (ext != nullptr) {
        add(ext);
        ext=ext->next;
    }
}

template <typename NodeType, typename EdgeType>
void MinExtension<NodeType, EdgeType>::clear() {
    while (!isEmpty()) {
        removeAndFree(this->forward);
    }
}

template <typename NodeType, typename EdgeType>
bool MinExtension<NodeType, EdgeType>::isEmpty() const {
    return this->forward == this;
}

template <typename NodeType, typename EdgeType>
void MinExtension<NodeType, EdgeType>::relink(MinExtension<NodeType, EdgeType>* extension, MinExtension<NodeType, EdgeType>* next) {
    extension->backward = next->backward;
    next->backward->forward = extension;
    extension->forward = next;
    next->backward = extension;
}

template <typename NodeType, typename EdgeType>
bool MinExtension<NodeType, EdgeType>::removeAndFree(MinExtension<NodeType, EdgeType>* extension) {
    if (extension->forward == nullptr || extension->backward == nullptr) {
        return false;
    }
    extension->forward->backward = extension->backward;
    extension->backward->forward = extension->forward;
    extension->backward = extension->forward = nullptr;
    --size_;
    return true;
}

template <typename NodeType, typename EdgeType>
bool MinExtension<NodeType, EdgeType>::removeAndFreeAll(MinExtension<NodeType, EdgeType>* ext) {
    bool ret = true;
    while (ext != nullptr) {
        MinExtension<NodeType, EdgeType>* next = static_cast<MinExtension<NodeType, EdgeType>*>(ext->next);
        ext->next = nullptr;
        ret = ret && removeAndFree(ext);
        ext = next;
    }
    return ret;
}

template <typename NodeType, typename EdgeType>
int MinExtension<NodeType, EdgeType>::size() const {
    return size_;
}

template <typename NodeType, typename EdgeType>
MinExtension<NodeType, EdgeType>* MinExtension<NodeType, EdgeType>::unlink(MinExtension<NodeType, EdgeType>* extension) {
    MinExtension<NodeType, EdgeType>* next = extension->forward;
    extension->backward->forward = next;
    next->backward = extension->backward;
    extension->forward = extension->backward = nullptr;
    return next;
}

