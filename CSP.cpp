#include "CSP.h"
#include "DFSSearch.h"
#include "Variable.h"
#include "HPListGraph.h"
#include <list>
#include <unordered_set>
#include <fstream>

using namespace std;

template <typename NodeType, typename EdgeType>
SPpruner<NodeType, EdgeType>::SPpruner() {
    // Constructor implementation
}

template <typename NodeType, typename EdgeType>
SPpruner<NodeType, EdgeType>::~SPpruner() {
    variables.clear();
}

template <typename NodeType, typename EdgeType>
vector<shared_ptr<Variable>> SPpruner<NodeType, EdgeType>::getVariables() {
    return variables;
}

template <typename NodeType, typename EdgeType>
void SPpruner<NodeType, EdgeType>::getPrunedLists(vector<map<int, shared_ptr<myNode>>>& candidatesByNodeID, shared_ptr<Query<NodeType, EdgeType>> qry) {
    auto cls = qry->getConnectedLabels();
    
    // Create the variables
    variables.resize(qry->getListGraph().getNodeCount());
    for (int i = 0; i < qry->getListGraph().getNodeCount(); ++i) {
        int label = qry->getListGraph().getNodeLabel(i);
        variables[i] = make_shared<Variable>(i, label, candidatesByNodeID[i], vector<int>());
    }
    
    for (const auto &c : cls) {
        int nodeA = c[0];
        int nodeB = c[2];
        
        variables[nodeA]->addConstraintWith(nodeB);
        variables[nodeB]->addConstraintWith(nodeA);
    }
    AC_3_New(variables, -1);
}

template <typename NodeType, typename EdgeType>
void SPpruner<NodeType, EdgeType>::getPrunedLists(map<int, map<int, shared_ptr<myNode>>>& nodesByLabel, shared_ptr<Query<NodeType, EdgeType>> qry) {
    cout << "called Automorphism pruned lists" << endl;
    map<int, map<int, shared_ptr<myNode>>> pruned;
    auto cls = qry->getConnectedLabels();

    // Refine according to nodeLabels
    auto listGraph = qry->getListGraph();
    for (int i = 0; i < listGraph.getNodeCount(); ++i) {
        int label = listGraph.getNodeLabel(i);
        pruned[i] = nodesByLabel[label]; // Assuming deep copy is not needed
    }

    // Refine according to degree
    map<int, map<int, int>> nodeLabelDegrees;

    for (const auto& c : cls) {
        int nodeA = c[0];
        int nodeB = c[2];
        auto& nodeAmap = nodeLabelDegrees[nodeA];
        auto& nodeBmap = nodeLabelDegrees[nodeB];

        int degreeA = nodeAmap[c[3]];
        int degreeB = nodeBmap[c[1]];

        nodeAmap[c[3]] = degreeA + 1;
        nodeBmap[c[1]] = degreeB + 1;
    }

    for (int i = 0; i < listGraph.getNodeCount(); ++i) {
        auto& degreeCons = nodeLabelDegrees[i];
        auto& candidates = pruned[i];
        bool isValidNode = true;

        for (auto it = candidates.begin(); it != candidates.end();) {
            auto node = it->second;
            isValidNode = true;
            for (const auto& entry : degreeCons) {
                int label = entry.first;
                int degree = entry.second;

                if (node->getOutDegree(label) < degree) {
                    isValidNode = false;
                    break;
                }
            }

            if (!isValidNode) {
                it = candidates.erase(it);
            } else {
                ++it;
            }
        }
    }

    // Create the variables
    variables.resize(listGraph.getNodeCount());
    for (int i = 0; i < listGraph.getNodeCount(); ++i) {
        int label = listGraph.getNodeLabel(i);
        variables[i] = make_shared<Variable>(i, label, pruned[i], vector<int>());
    }

    for (const auto& c : cls) {
        int nodeA = c[0];
        int nodeB = c[2];

        variables[nodeA]->addConstraintWith(nodeB);
        variables[nodeB]->addConstraintWith(nodeA);
    }
    AC_3_New(variables, -1);
}

template <typename NodeType, typename EdgeType>
void SPpruner<NodeType, EdgeType>::getPrunedLists(shared_ptr<Graph> graph, shared_ptr<Query<NodeType, EdgeType>> qry, unordered_map<int, unordered_set<int>>& nonCandidates) {
    // QueryID -> NodeID->NODE
    map<int, map<int, shared_ptr<myNode>>> pruned;
    vector<vector<int>> cls = qry->getConnectedLabels();

    // Refine according to nodeLabels
    for (int i = 0; i < qry->getListGraph().getNodeCount(); i++) {
        int label = qry->getListGraph().getNodeLabel(i);
        pruned[i] = graph->getFreqNodesByLabel()[label]; // Assuming deep copy in map assignment
    }

    // Refine nonCandidates
    for (const auto& [qryID, nonCands] : nonCandidates) {
        auto& prunedCands = pruned[qryID];
        for (int nonCandidate : nonCands) {
            prunedCands.erase(nonCandidate);
        }
    }

    // nodeID-->(Label,Degree)
    map<int, map<int, int>> nodeLabelDegrees;

    // Build degree constraints
    for (const auto& c : cls) {
        int nodeA = c[0];
        int nodeB = c[2];
        
        auto& nodeAmap = nodeLabelDegrees[nodeA];
        auto& nodeBmap = nodeLabelDegrees[nodeB];
        
        nodeAmap[c[3]]++;
        nodeBmap[c[1]]++;
    }

    // Apply degree constraints
    for (int i = 0; i < qry->getListGraph().getNodeCount(); i++) {
        const auto& degreeCons = nodeLabelDegrees[i];
        auto& candidates = pruned[i];

        for (auto it = candidates.begin(); it != candidates.end();) {
            const auto& node = it->second;
            bool isValidNode = true;

            if (!degreeCons.empty()) {
                for (const auto& [label, degree] : degreeCons) {
                    if (node->getOutDegree(label) < degree) {
                        isValidNode = false;
                        break;
                    }
                }
            }

            if (!isValidNode) {
                it = candidates.erase(it);
            } else {
                ++it;
            }
        }
    }

    // Create variables
    variables.resize(qry->getListGraph().getNodeCount());
    for (int i = 0; i < qry->getListGraph().getNodeCount(); i++) {
        int label = qry->getListGraph().getNodeLabel(i);
        variables[i] = make_shared<Variable>(i, label, pruned[i], vector<int>());
    }

    // Add constraints between variables
    for (const auto& c : cls) {
        int nodeA = c[0];
        int nodeB = c[2];
        
        variables[nodeA]->addConstraintWith(nodeB);
        variables[nodeB]->addConstraintWith(nodeA);
    }
}

template <typename NodeType, typename EdgeType>
void SPpruner<NodeType, EdgeType>::AC_3_New(vector<shared_ptr<Variable>>& input, int freqThreshold) {//AC_3_New 是一个约束传播算法（Constraint Propagation Algorithm），主要用于图匹配中的候选节点过滤。
    list<pair<shared_ptr<Variable> ,shared_ptr<Variable>>> Q;
    unordered_set<string> contains;
    pair<shared_ptr<Variable> ,shared_ptr<Variable>> vp;

    // Initialize...
    for (auto& currentVar : input) {
        vector<int> list = currentVar->getDistanceConstrainedWith();
        for (int j : list) {
            shared_ptr<Variable> consVar = input[j];
            vp = pair<shared_ptr<Variable> ,shared_ptr<Variable>>(currentVar, consVar);
            auto p=Q.begin();
            while(p!=Q.end()) {
                if(min(p->first->getListSize(),p->second->getListSize())<min(vp.first->getListSize(),vp.second->getListSize())) {
                    break;
                }
                p++;
            }
            Q.insert(p,vp);
            //add new variables at the begining
            string str=vp.first->toString() + "-" + vp.second->toString();
            contains.insert(str);
        }
    }

    while (!Q.empty()) {       
        // 取出一对需要检查的节点
        // 使用refine_Newest检查它们的候选列表
        // 如果候选列表发生变化，将相关的节点对重新加入队列
        vp = Q.front();
        Q.pop_front();

        string str=vp.first->toString() + "-" + vp.second->toString();
        contains.erase(str);
        shared_ptr<Variable> v1 = vp.first;
        shared_ptr<Variable> v2 = vp.second;
        if (v1->getListSize() < freqThreshold || v2->getListSize() < freqThreshold) return;
        int oldV1Size = v1->getListSize();
        int oldV2Size = v2->getListSize();
        refine_Newest(v1, v2, freqThreshold);
        if (oldV1Size != v1->getListSize()) {
            if (v1->getListSize() < freqThreshold) return;
            // Add to queue
            vector<int> list = v1->getDistanceConstrainedWith();
            for (int j : list) {
                shared_ptr<Variable> consVar = input[j];
                vp = pair<shared_ptr<Variable> ,shared_ptr<Variable>>(consVar, v1);
                string str=vp.first->toString() + "-" + vp.second->toString();
                if (contains.find(str) == contains.end()) {
                    auto p=Q.begin();
                    while(p!=Q.end()) {
                        if(min(p->first->getListSize(),p->second->getListSize())<min(vp.first->getListSize(),vp.second->getListSize())) {
                            break;
                        }
                        p++;
                    }
                    Q.insert(p,vp);
                    //add new variables at the begining
                    contains.insert(str);
                }
            }
        }
        if (oldV2Size != v2->getListSize()) {
            if (v2->getListSize() < freqThreshold) return;
            // Add to queue
            vector<int> list = v2->getDistanceConstrainedWith();
            for (int j : list) {
                shared_ptr<Variable> consVar = input[j];
                vp = pair<shared_ptr<Variable> ,shared_ptr<Variable>>(consVar, v2);
                string str=vp.first->toString() + "-" + vp.second->toString();
                if (contains.find(str) == contains.end()) {
                    auto p=Q.begin();
                    while(p!=Q.end()) {
                        if(min(p->first->getListSize(),p->second->getListSize())<min(vp.first->getListSize(),vp.second->getListSize())) {
                            break;
                        }
                        p++;
                    }
                    Q.insert(p,vp);
                    //add new variables at the begining
                    contains.insert(str);
                }
            }
        }
    }
}


template <typename NodeType, typename EdgeType>
void SPpruner<NodeType, EdgeType>::refine_Newest(shared_ptr<Variable> v1, shared_ptr<Variable> v2, int freqThreshold) {
    map<int, shared_ptr<myNode>> listA, listB;
    
    int labelB = v2->getLabel(); // label of my neighbor
    listA = v1->getList(); // the first column
    listB = v2->getList(); // the second column
    map<int, shared_ptr<myNode>> newList; // the newly assigned first column
    map<int, shared_ptr<myNode>> newReachableListB; // the newly assigned second column
    
    // go over the first column
    for (auto& pair : listA) {
        shared_ptr<myNode> n1 = pair.second; // get the current node
        if (!n1->hasReachableNodes()) // prune a node without reachable nodes
            continue;
        
        vector<int> neighbors = n1->getRechableWithNodeIDs(labelB); // get a list of current node's neighbors
        for (int mp : neighbors) { // go over each neighbor
            // check the second column if it contains the current neighbor node
            if (listB.find(mp) != listB.end()) {
                // if true, put the current node in the first column, and the neighbor node in the second column
                newList[n1->getID()] = n1;
                newReachableListB[mp] = listB[mp];
            }
        }
    }
    
    // set the newly assigned columns
    v1->setList(newList);
    v2->setList(newReachableListB);
}



//------------------------------------------------------------------------------------------------------------------------------
template <typename NodeType, typename EdgeType>
Automorphism<NodeType, EdgeType>::Automorphism(HPListGraph<NodeType, EdgeType> graph) {
    patternGraph = graph;
    result.resize(graph.getNodeCount());
    nodes = unordered_map<int, shared_ptr<myNode>>();
    nodesByLabel = map<int, map<int, shared_ptr<myNode>>>();

    shared_ptr<Query<NodeType, EdgeType>> qry = make_shared<Query<NodeType, EdgeType>>(graph);

    // Create my nodes first
    for (int i = 0; i < graph.getNodeCount(); i++) {
        vector<int> x;
        x.push_back(static_cast<int>(graph.getNodeLabel(i)));

        shared_ptr<myNode> newNode = make_shared<myNode>(i, x);
        nodes[newNode->getID()] = newNode;
    }

    for (int i = 0; i < graph.getNodeCount(); i++) {
        shared_ptr<myNode> currentNode = nodes[i];
        for (int pos=FIRSTEDGE;pos<graph.getEdgeIndices(i)[DEGREE]+FIRSTEDGE;pos++) {
            int edge=graph.getEdgeIndices(i)[pos];
            int direction = graph.getDirection(edge, i);
            int otherNodeIndex = graph.getOtherNode(edge, i);
            shared_ptr<myNode> otherNode = nodes[otherNodeIndex];
            if (direction == 1)
                currentNode->addreachableNode(otherNode, map<int, map<int, shared_ptr<myNode>>>());
            else if (direction == -1)
                otherNode->addreachableNode(currentNode, map<int, map<int, shared_ptr<myNode>>>());
            else if (direction == 0) {
                currentNode->addreachableNode(otherNode, map<int, map<int, shared_ptr<myNode>>>());
                otherNode->addreachableNode(currentNode, map<int, map<int, shared_ptr<myNode>>>());
            }

        }
    }

    // Now fill by label
    for (int i = 0; i < graph.getNodeCount(); i++) {
        shared_ptr<myNode> currentNode = nodes[i];

        auto& currentLabelNodes = nodesByLabel[currentNode->getLabel()[0]];
        currentLabelNodes[currentNode->getID()] = currentNode;
    }

    shared_ptr<SPpruner<NodeType, EdgeType>> sp = make_shared<SPpruner<NodeType, EdgeType>>();
    sp->getPrunedLists(nodesByLabel, qry);
    DFSSearch<NodeType, EdgeType> df(sp, qry, -1);
    df.searchAll();
    resultCounter = df.getResultCounter();
    result = df.getResultVariables();
}

template <typename NodeType, typename EdgeType>
vector<shared_ptr<Variable>> Automorphism<NodeType, EdgeType>::getResult() {
    return result;
}

template <typename NodeType, typename EdgeType>
bool Automorphism<NodeType, EdgeType>::hasAutomorphisms() {
    return resultCounter != 1;
}

//------------------------------------------------------------------------------------------------------------------------------

AssignmentInstance::AssignmentInstance(int size) 
    : assignments(size)
    , assignmentOrder(size)
    , order(0)
    , minCOST(nullptr) {
}

int AssignmentInstance::getMinCOST() const {
    if (minCOST) {
        return *minCOST;
    }
    return 0; // or throw an exception if you prefer
}

void AssignmentInstance::setMinCOST(int cost) {
    minCOST = make_unique<int>(cost);
}

int AssignmentInstance::getAssignnedValuesSize() const {
    int counter = 0;
    for (const auto& assignment : assignments) {
        if (assignment) {
            counter++;
        }
    }
    return counter;
}

int AssignmentInstance::getAssignmentSize() const {
    return static_cast<int>(assignments.size());
}

void AssignmentInstance::assign(int index, const shared_ptr<myNode> node) {
    assignments[index] = node;
    assignmentOrder[index] = make_unique<int>(order);
    order++;
}

void AssignmentInstance::deAssign(int index) {
    assignments[index] = nullptr;
    assignmentOrder[index] = nullptr;
    order--;
}

void AssignmentInstance::clear() {
    for (size_t i = 0; i < assignments.size(); i++) {
        deAssign(i);
    }
    order = 0;
    minCOST = nullptr;
}

shared_ptr<myNode> AssignmentInstance::getAssignment(int index) const {
    return assignments[index];
}

void AssignmentInstance::printInstance() const {
    cout << "Assignment: ";
    for (const auto& node : assignments) {
        if (node) {
            cout << node->getID() << ",(";
            for (int label : node->getLabel()) {
                cout << label << " ";
            }
            cout << ")   ";
        }
    }
    cout << endl;
}

bool AssignmentInstance::ensureIDValidty(const AssignmentInstance& ass) {
    unordered_set<int> container;
    for (int i = 0; i < ass.getAssignmentSize(); i++) {
        auto node = ass.getAssignment(i);
        if (!node) {
            continue;
        }
        int ID = node->getID();
        if (container.find(ID) != container.end()) {
            return false;
        }
        container.insert(ID);
    }
    return true;
}

string AssignmentInstance::toString() const {
    string rep;
    for (size_t i = 0; i < assignments.size(); i++) {
        const auto& node = assignments[i];
        if (!node) {
            rep += " _";
        } else {
            rep += " " + to_string(node->getID()) + "(";
            if (assignmentOrder[i]) {
                rep += to_string(*assignmentOrder[i]);
            }
            rep += ")";
        }
    }
    return rep;
}
