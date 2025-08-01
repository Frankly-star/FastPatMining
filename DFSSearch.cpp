#include "DFSSearch.h"
#include "Variable.h"
#include "HPListGraph.h"
#include "Graph.h"
#include "CSP.h"
#include "Decomposer.h"
#include <algorithm>
#include <fstream>
using namespace std;

static const bool PRINT = false;
static const bool AUTOMORPHISM = true;
static const bool DECOMPOSE = true;

template <typename NodeType, typename EdgeType>
DFSSearch<NodeType, EdgeType>::DFSSearch(shared_ptr<Graph> graph, shared_ptr<Query<NodeType, EdgeType>> qry, int minFreqThreshold, unordered_map<int, unordered_set<int>> nonCands)
    : minFreqThreshold(minFreqThreshold), isStopped(false) {
    this->qry = qry;
    nonCandidates = nonCands;
    shared_ptr<SPpruner<NodeType, EdgeType>> sp = make_shared<SPpruner<NodeType, EdgeType>>();
    sp->getPrunedLists(graph, qry, nonCandidates);
    variables = sp->getVariables();
    result.resize(variables.size());
    for (size_t i = 0; i < variables.size(); ++i) {
        result[i] = make_shared<Variable>(variables[i]->getID(), variables[i]->getLabel(), map<int, shared_ptr<myNode>>(), variables[i]->getDistanceConstrainedWith());
    }
    visitedVariables = unordered_set<int>();
    sOrder = make_shared<SearchOrder>(variables.size());
}

template <typename NodeType, typename EdgeType>
DFSSearch<NodeType, EdgeType>::DFSSearch(shared_ptr<SPpruner<NodeType, EdgeType>> sp, shared_ptr<Query<NodeType, EdgeType>> qry, int minFreqThreshold)
    : minFreqThreshold(minFreqThreshold), qry(qry), isStopped(false) {
    nonCandidates = unordered_map<int, unordered_set<int>>();
    variables = sp->getVariables();
    result.resize(variables.size());
    for (size_t i = 0; i < variables.size(); ++i) {
        result[i] = make_shared<Variable>(variables[i]->getID(), variables[i]->getLabel(), map<int, shared_ptr<myNode>>(), variables[i]->getDistanceConstrainedWith());
    }
    visitedVariables = unordered_set<int>();
    sOrder = make_shared<SearchOrder>(variables.size());
}

template <typename NodeType, typename EdgeType>
unordered_map<int, unordered_set<int>>& DFSSearch<NodeType, EdgeType>::getNonCandidates() {
    return nonCandidates;
}
    
template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::searchExistances() {

    //fast check for the min size of all the candidates, if any of them is below the minimum threshold break
    vector<int> X;
    int min = variables[0]->getListSize();
    for (int i = 0; i < variables.size(); ++i) {
        if (min > variables[i]->getListSize())
            min = variables[i]->getListSize();
        X.push_back(variables[i]->getID());
    }
    if (min < minFreqThreshold)
        return;

    if (variables.size() == 2 && variables[0]->getLabel() != variables[1]->getLabel()) {
        result = this->cloneDomian(variables);
        return;
    }


    unique_ptr<Automorphism<NodeType, EdgeType>> atm = make_unique<Automorphism<NodeType, EdgeType>>(qry->getListGraph());
    // Automorphisms
    vector<shared_ptr<Variable>> autos;
    vector<int> preComputed(variables.size(), 0);
    if (AUTOMORPHISM) {
        autos = atm->getResult();
    }   

    // SEARCH
    vector<shared_ptr<myNode>> tmp;
    vector<int> costs;
    for (int i = variables.size() - 1; i >= 0; --i) {
        bool search = true;
        if (AUTOMORPHISM && atm->hasAutomorphisms()) {
            int preIndex = hasBeenPrecomputed(autos, preComputed, i);
            if (i != preIndex) {
                search = false;
                if (PRINT)
                    cout << "It has automorphisms" << endl;
                map<int, shared_ptr<myNode>> preList(variables[preIndex]->getList());
                variables[i]->setList(preList);
                
                map<int, shared_ptr<myNode>> preList2(result[preIndex]->getList());
                result[i]->setList(preList2);
            }
        }
        if (search) {
            // Fast check
            min = variables[0]->getListSize();
            for (int l = 0; l < variables.size(); ++l) {
                if (min > variables[l]->getListSize())
                    min = variables[l]->getListSize();
            }
            if (min < minFreqThreshold)
                return;

            setVariableVisitingOrder(i);
            int index = sOrder->getNext();
            shared_ptr<Variable> firstVB = variables[index];
            map<int, shared_ptr<myNode>> firstList = firstVB->getList();
            AssignmentInstance instance(variables.size());
            tmp.clear();
            auto iter=firstList.begin();
            while (iter!= firstList.end()) {
                // if already marked dont search it
                const shared_ptr<myNode>& firstNode = iter->second;
                if (result[index]->getList().count(firstNode->getID())) {
                    if (PRINT)
                        cout << "Already searched before !!" << endl;
                    iter++;
                    continue;
                }
                sOrder->reset();
                instance.assign(firstVB->getID(), firstNode);
                if (PRINT) {
                    cout << "Instance: ";
                    instance.printInstance();
                }

                int value = searchExistances(instance);

                numberOfIterations = 0;

                if (value == -3) {
                    tmp.push_back(firstNode);
                    if (PRINT)
                        cout << "Passed the time threshold!!" << endl;
                    isStopped = false;
                    iter++;
                }

                if (value == -2) { // Not Found
                    if (AUTOMORPHISM && atm->hasAutomorphisms()) {
                        map<int, shared_ptr<myNode>> list = autos[firstVB->getID()]->getList();
                        for (auto& nodeIndex : list) {
                            auto nonCanIt = nonCandidates.find(nodeIndex.first);
                            if (nonCanIt == nonCandidates.end()) {
                                unordered_set<int> nonCan;
                                nonCan.insert(firstNode->getID());
                                nonCandidates[nodeIndex.first] = nonCan;
                            } else {
                                nonCanIt->second.insert(firstNode->getID());
                            }
                        }
                    } else {
                        auto nonCanIt = nonCandidates.find(firstVB->getID());
                        if (nonCanIt == nonCandidates.end()) {
                            unordered_set<int> nonCan;
                            nonCan.insert(firstNode->getID());
                            nonCandidates[firstVB->getID()] = nonCan;
                        } else {
                            nonCanIt->second.insert(firstNode->getID());
                        }
                    }
                    if (PRINT)
                        cout << "ERRRRRRRRRRRRRRRRRRR........................................Not Found: " << endl;
                    
                    iter=firstList.erase(iter);
                }
                if (value == -1) {
                    for(int j=0;j<variables.size();j++) {                    
                        shared_ptr<myNode> assignedNode = instance.getAssignment(j);
                        if (AUTOMORPHISM && atm->hasAutomorphisms()) {
                            map<int, shared_ptr<myNode>> list = autos[j]->getList();
                            for (const auto& pair : list) {
                                int nodeIndex = pair.first;
                                if (result[nodeIndex]->getList().find(assignedNode->getID()) == result[nodeIndex]->getList().end()) {
                                    result[nodeIndex]->getList().emplace(assignedNode->getID(), assignedNode);
                                }
                            }
                        } else {
                            if (result[j]->getList().find(assignedNode->getID()) == result[j]->getList().end()) {
                                result[j]->getList().emplace(assignedNode->getID(), assignedNode);
                            }
                        }
                    }   
                    
                    iter++;

                } else if (value >= 0 && PRINT) {
                    cout << "ERRRRRRRRRRRRRRRRRRR........................................Value: " << value << endl;
                    iter++;
                }

                instance.clear();
            }
            if (result[index]->getList().size() < minFreqThreshold) {
                cout << "into TMP Part 1" << endl;
                // fast check
                if (result[index]->getList().size() + tmp.size() < minFreqThreshold)
                    return;
            }

            // INTO Timedout search
            for (size_t j = 0; j < tmp.size(); j++) {
                if ((result[index]->getList().size() + (tmp.size() - j)) < minFreqThreshold)
                    return;

                bool isExistant = true;

                if (DECOMPOSE) { // decomposition is ON !!!
                    HPListGraph<int, double> actualPatternGraph = qry->getListGraph();
                    Decomposer<int, double> com(make_shared<HPListGraph<int, double>>(actualPatternGraph));
                    com.decompose();
                    vector<unordered_map<shared_ptr<HPListGraph<int, double>>, vector<int>>> maps = com.getMappings();  // vector<unordered_map<HPListGraph<int, double>, vector<int>>>
                    
                    for (size_t k = 0; k < maps.size(); k++) { // iterate over edges removed!!
                        unordered_map<shared_ptr<HPListGraph<int, double>>, vector<int>>& edgeRemoved = maps[k];

                        for (const auto& removedEdgeEntry : edgeRemoved) {
                            shared_ptr<HPListGraph<int, double>> listGraph = removedEdgeEntry.first;// ---------------------------->each
																										// graph
																										// candidate
                            const shared_ptr<myNode> firstNode = tmp[j];

                            const auto& graphMappings = removedEdgeEntry.second;// pattern
																		        // nodeID ~
																				// original 
																				// ID
                            int correspondingIndex = searchMappings(graphMappings, i);
                            if (correspondingIndex == -1)
                                continue;

                            instance.assign(correspondingIndex, firstNode);

                            shared_ptr<Query<NodeType, EdgeType>> qry = make_shared<Query<NodeType, EdgeType>>(*listGraph);
                            shared_ptr<SPpruner<NodeType, EdgeType>> sp = make_shared<SPpruner<NodeType, EdgeType>>();
                            vector<map<int, shared_ptr<myNode>>> candidatesByNodeID;
                            
                            for (int l = 0; l < listGraph->getNodeCount(); l++) {
                                map<int, shared_ptr<myNode>> deepcopy(variables[graphMappings[l]]->getList());
                                candidatesByNodeID.push_back(deepcopy);
                            }
                            
                            sp->getPrunedLists(candidatesByNodeID, qry);
                            DFSSearch df(sp, qry, -1);

                            isExistant = df.searchParticularExistance(instance, correspondingIndex);
                            if (!isExistant) {
                                auto nonCanIt = nonCandidates.find(firstVB->getID());
                                if (nonCanIt == nonCandidates.end()) {
                                    unordered_set<int> nonCan;
                                    nonCan.insert(firstNode->getID());
                                    nonCandidates[firstVB->getID()] = nonCan;
                                } else {
                                    nonCanIt->second.insert(firstNode->getID());
                                }
                                firstList.erase(firstNode->getID());
                                break;
                            }
                            instance.clear();
                        }
                        if (!isExistant)
                            break;
                    }
                }

                if (!isExistant) {
                    continue;
                }

                const shared_ptr<myNode> firstNode = tmp[j];
                sOrder->reset();
                instance.assign(firstVB->getID(), firstNode);
                if (PRINT) {
                    cout << "Instance: " << endl;
                    instance.printInstance();
                }

                int value = searchExistances(instance);

                if (value == -2) {

                    if (AUTOMORPHISM && atm->hasAutomorphisms()) {
                        const auto& list = autos[firstVB->getID()]->getList();
                        for (const auto& nodeIndex : list) {
                            auto nonCanIt = nonCandidates.find(nodeIndex.first);
                            if (nonCanIt == nonCandidates.end()) {
                                unordered_set<int> nonCan;
                                nonCan.insert(firstNode->getID());
                                nonCandidates[nodeIndex.first] = nonCan;
                            } else {
                                nonCanIt->second.insert(firstNode->getID());
                            }
                        }
                    } else {
                        auto nonCanIt = nonCandidates.find(firstVB->getID());
                        if (nonCanIt == nonCandidates.end()) {
                            unordered_set<int> nonCan;
                            nonCan.insert(firstNode->getID());
                            nonCandidates[firstVB->getID()] = nonCan;
                        } else {
                            nonCanIt->second.insert(firstNode->getID());
                        }
                    }
                    if (PRINT) {
                        cout << "ERRRRRRRRRRRRRRRRRRR........................................Not Found: " << endl;
                    }
                    firstList.erase(firstNode->getID());
                }
                
                if (value == -1) {
                    cout << "Found..." << endl;
                    // instance Found
                    for (size_t k = 0; k < variables.size(); k++) {
                        auto assignedNode = instance.getAssignment(k);
                        if (AUTOMORPHISM && atm->hasAutomorphisms()) {
                            const auto& list = autos[k]->getList();
                            for (const auto& nodeEntry : list) {
                                int nodeIndex = nodeEntry.first;
                                if (result[nodeIndex]->getList().find(assignedNode->getID()) == result[nodeIndex]->getList().end()) {
                                    result[nodeIndex]->getList()[assignedNode->getID()] = assignedNode;
                                }
                            }
                        } else {
                            if (result[k]->getList().find(assignedNode->getID()) == result[k]->getList().end()) {
                                result[k]->getList()[assignedNode->getID()] = assignedNode;
                            }
                        }
                    }
                }
                instance.clear();
            }

            // end of Search
            if (result[index]->getList().size() < minFreqThreshold)
                return;
        }

        resetVariableVisitingOrder();

        AC_3_New(variables, minFreqThreshold);
        if (AUTOMORPHISM)
            preComputed[i] = 1;
    }
}


template <typename NodeType, typename EdgeType>
int DFSSearch<NodeType, EdgeType>::searchExistances(AssignmentInstance& instance) {
    // 如果搜索被停止则返回-3
    //if (isStopped)return -3;

    // 获取下一个待处理的变量索引
    int index = sOrder->getNext();
    if (index != -1) {
        // 获取当前变量及其约束变量列表
        shared_ptr<Variable> currentVB = variables[index];
        const vector<int>& constrainingVariables = currentVB->getDistanceConstrainedWith();

        // 存储候选节点和变量候选对象
        vector<vector<int>> candidates;
        vector<VariableCandidates> variableCandidates;

        // 检查与约束变量的有效性
        for (size_t i = 0; i < constrainingVariables.size(); i++) {
            shared_ptr<Variable> cnVariable = variables[constrainingVariables[i]];
            int cnVariableIndex = cnVariable->getID();
            shared_ptr<myNode> cnVariableInstance = instance.getAssignment(cnVariableIndex);
            
            // 如果约束变量已被赋值,获取其可达节点
            if (cnVariableInstance) {
                auto reachableNodes = cnVariableInstance->getRechableWithNodeIDs(currentVB->getLabel());
                candidates.push_back(reachableNodes);
                variableCandidates.emplace_back(cnVariableIndex, reachableNodes);
            }
        }

        // 获取所有候选集的交集
        vector<int> finalCandidates = getIntersection(candidates);
        if (finalCandidates.empty()) {
            // 如果交集为空,学习新的约束
            vector<pair<int, int>> constrainedVariableIndices = getZerosIntersectionIndices(variableCandidates);
            if (!constrainedVariableIndices.empty()) {
                // 找到最小的二阶约束值
                pair<int, int> p = constrainedVariableIndices[0];
                int minValue = sOrder->getSecondOrderValue(p.first, p.second);
                
                for (size_t i = 1; i < constrainedVariableIndices.size(); i++) {
                    p = constrainedVariableIndices[i];
                    int value = sOrder->getSecondOrderValue(p.first, p.second);
                    if (minValue > value)
                        minValue = value;
                }

                // 跳转到对应变量
                int jumpToIndex = sOrder->getVariableIndex(minValue);
                sOrder->stepBack();
                instance.deAssign(currentVB->getID());
                return jumpToIndex;
            }
        }

        int hasResult = 0;

        // 遍历所有候选节点
        for (size_t i = 0; i < finalCandidates.size(); i++) {
            int candidateIndex = finalCandidates[i];
            auto candidateNode = currentVB->getList().find(candidateIndex);

            if (candidateNode != currentVB->getList().end()) {
                // 将候选节点分配给当前变量
                instance.assign(currentVB->getID(), candidateNode->second);

                // 检查ID有效性
                if (instance.ensureIDValidty(instance)) {
                    // 递归搜索下一个变量
                    hasResult = searchExistances(instance);
                    if (hasResult == -3)  // 搜索被停止
                        return -3;
                    if (hasResult == -1)  // 找到有效匹配
                        return -1;
                    else if (hasResult >= 0) {  // 需要回溯
                        if (currentVB->getID() != hasResult) {
                            sOrder->stepBack();
                            instance.deAssign(currentVB->getID());
                            return hasResult;
                        }
                    }
                } else {
                    instance.deAssign(currentVB->getID());
                }
            }
        }
        // 回溯到之前状态
        sOrder->stepBack();
        instance.deAssign(currentVB->getID());

    } else {  // index == -1 表示已找到合法的完整匹配
        return -1;  // 返回成功
    }
    return -2;  // 返回失败
}

template <typename NodeType, typename EdgeType>
bool DFSSearch<NodeType, EdgeType>::searchParticularExistance(AssignmentInstance& instance, int orderIndex) {
    sOrder.reset();
    setVariableVisitingOrder(orderIndex);

    int value = searchExistances(instance);
    isStopped = false;

    return value != -2;
}

template <typename NodeType, typename EdgeType>
int DFSSearch<NodeType, EdgeType>::searchMappings(vector<int> mappings, int variableINdex) {
    for (int i = 0; i < mappings.size(); i++) {
        if (mappings[i] == variableINdex)
            return i;
    }
    return -1;
}


template <typename NodeType, typename EdgeType>
vector<pair<int, int>> getZerosIntersectionIndices(const vector<VariableCandidates>& sets) {
    vector<pair<int, int>> pairs;

    for (size_t i = 0; i < sets.size(); ++i) {
        const VariableCandidates& firstVariableCandidate = sets[i];  // Use reference
        const vector<int>& firstElement = firstVariableCandidate.getCandidates();
        if (firstElement.empty()) continue;

        for (size_t j = i + 1; j < sets.size(); ++j) {
            const VariableCandidates& secondVariableCandidate = sets[j];  // Use reference
            const vector<int>& secondElement = secondVariableCandidate.getCandidates();
            if (secondElement.empty()) continue;

            bool doesIntersect = false;
            for (int element : firstElement) {
                if (find(secondElement.begin(), secondElement.end(), element) != secondElement.end()) {
                    doesIntersect = true;
                    break;
                }
            }

            if (!doesIntersect) {
                pairs.emplace_back(firstVariableCandidate.getVariableID(), secondVariableCandidate.getVariableID());
            }
        }
    }
    return pairs;
}

template <typename NodeType, typename EdgeType>
vector<int> getIntersection(const vector<vector<int>>& sets) {
    vector<int> inter;
    if (sets.empty()) {
        return inter;
    }
    
    const vector<int>& firstSet = sets[0];
    if (firstSet.empty()) {
        return inter;
    }
    
    for (int element : firstSet) {
        bool doesIntersect = true;
        for (size_t j = 1; j < sets.size(); ++j) {
            const vector<int>& otherSet = sets[j];
            if (otherSet.empty() || find(otherSet.begin(), otherSet.end(), element) == otherSet.end()) {
                doesIntersect = false;
                break;
            }
        }
        if (doesIntersect) {
            inter.push_back(element);
        }
    }
    return inter;
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::stopSearching() {
    isStopped = true;
}

template <typename NodeType, typename EdgeType>
int DFSSearch<NodeType, EdgeType>::getResultCounter() {
    return resultCounter;
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::resetVariableVisitingOrder() {
    sOrder = make_shared<SearchOrder>(variables.size());
    visitedVariables.clear();
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::setVariableVisitingOrder(int begin) {
    sOrder->addNext(begin);
    visitedVariables.insert(begin);
    searchOrder(variables[begin]);
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::searchOrder(shared_ptr<Variable> vb) {
    auto list = vb->getList();
    auto constrains = vb->getDistanceConstrainedWith();
    for (int i : constrains) {
        shared_ptr<Variable> currentVB = variables[i];
        if (visitedVariables.find(currentVB->getID()) == visitedVariables.end()) {
            visitedVariables.insert(currentVB->getID());
            sOrder->addNext(currentVB->getID());
            searchOrder(currentVB);
        }
    }
}

template <typename NodeType, typename EdgeType>
int DFSSearch<NodeType, EdgeType>::getFrequencyOfPattern() {
    int min = result[0]->getListSize();
    for (size_t i = 1; i < result.size(); ++i) {
        if (min > result[i]->getListSize()) {
            min = result[i]->getListSize();
        }
    }
    return min;
}

template <typename NodeType, typename EdgeType>
int DFSSearch<NodeType, EdgeType>::getFrequencyOfPattern(vector<int>& nodeInstances, vector<bool>& nodeSignatures,int maxNodeLabel) {
    int min = result[0]->getListSize();
    for (size_t i = 1; i < result.size(); ++i) {
        if (min > result[i]->getListSize()) {
            min = result[i]->getListSize();
        }
    }
    for(int i=0;i<result.size();i++){
        if(result[i]->getLabel()==maxNodeLabel){
            for(auto& node:result[i]->getList()){
                nodeSignatures[node.second->getID()]=true;
                nodeInstances.emplace_back(node.second->getID());
            }
        }
    }
    return min;
}

template <typename NodeType, typename EdgeType>    
vector<shared_ptr<Variable>> DFSSearch<NodeType,EdgeType>::getResultVariables() {
    vector<shared_ptr<Variable>> vars;
    for (auto& ptr : result) {
        vars.push_back(ptr);  // Dereference pointer to get Variable object
    }
    return vars;
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::printListFrequencies() {
    for (const auto& res : result) {
        cout << "Result[" << res->getID() << "] (Label:" << res->getLabel() << ")= " << res->getListSize() << endl;
    }
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::searchAll() {
    setVariableVisitingOrder(getMaxDegreeVariableIndex());
    int index = sOrder->getNext();
    shared_ptr<Variable> firstVB = variables[index];
    auto firstList = firstVB->getList();

    int tempCounter = 0;
    AssignmentInstance instance(variables.size());

    for (auto firstNode : firstList) {
        instance.assign(firstVB->getID(), firstNode.second);
        cout << tempCounter++ << endl;
        search(instance);
    }
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::search(AssignmentInstance& instance) {
    int index = sOrder->getNext();
    if (index != -1) {
        shared_ptr<Variable> currentVB = variables[index];
        vector<int> constrainingVariables = currentVB->getDistanceConstrainedWith();

        vector<vector<int>> candidates;
        vector<VariableCandidates> variableCandidates;

        // Check validity with constraint variables
        for (int cnIndex : constrainingVariables) {
            shared_ptr<Variable> cnVariable = variables[cnIndex];
            int cnVariableIndex = cnVariable->getID();
            shared_ptr<myNode> cnVariableInstance = instance.getAssignment(cnVariableIndex);
            if (cnVariableInstance!=nullptr) { // Assuming -1 indicates a null equivalent
                    candidates.push_back(cnVariableInstance->getRechableWithNodeIDs(currentVB->getLabel()));
                variableCandidates.emplace_back(cnVariableIndex, cnVariableInstance->getRechableWithNodeIDs(currentVB->getLabel()));
            }
        }

        vector<int> finalCandidates = getIntersection(candidates);
        int hasResult = 0;

        // End check validity with constraint variables
        for (int candidateIndex : finalCandidates) {
            auto tmp=currentVB->getList().find(candidateIndex);
            if (tmp!=currentVB->getList().end()) {
                shared_ptr<myNode> candidateNode = tmp->second;
                instance.assign(currentVB->getID(), candidateNode);
                    // Check identity validity
                if (instance.ensureIDValidty(instance)) {
                    // Proceed with next
                    search(instance);
                } else {
                    instance.deAssign(currentVB->getID());
                }
                // End ID Validity
            }
        }
        // After finishing... step back to before state
        sOrder->stepBack();
        instance.deAssign(currentVB->getID());

    }else { // index == -1 means that I reached the point where the assignment is legal
        // ADD element
        resultCounter++;
        for (int i = 0; i < instance.getAssignmentSize(); ++i) {
            shared_ptr<myNode> nodeInstance = instance.getAssignment(i);
            if (result[i]->getList().find(nodeInstance->getID()) == result[i]->getList().end()) {
                result[i]->getList().emplace(nodeInstance->getID(), nodeInstance);
            }
        }
    }
}

template <typename NodeType, typename EdgeType>
vector<shared_ptr<Variable>> DFSSearch<NodeType, EdgeType>::cloneDomian(const vector<shared_ptr<Variable>>& domain) {
	vector<shared_ptr<Variable>> cloneDomian;
	for (const auto& currentDomain : domain) {
        map<int, shared_ptr<myNode>> deepcopy(currentDomain->getList());
		cloneDomian.push_back(make_shared<Variable>(currentDomain->getID(), currentDomain->getLabel(),deepcopy, vector<int>()));
	}

    // add constraints !!
    for (int i = 0; i < cloneDomian.size(); i++) {
        cloneDomian[i]->setDistanceConstrainedWith(domain[i]->getDistanceConstrainedWith());
    }
    return cloneDomian;
}

template <typename NodeType, typename EdgeType>
int DFSSearch<NodeType, EdgeType>::getMaxDegreeVariableIndex() {
	vector<shared_ptr<Variable>> vs = variables;
	int index = 0;
	int max = vs[0]->getConstraintDegree();
	for (int i = 1; i < vs.size(); i++) {
        int degree = vs[i]->getConstraintDegree();
        if (max < degree) {
            max = degree;
            index = i;
        }
    }
    return index;
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::AC_3_New(vector<shared_ptr<Variable>>& input, int freqThreshold) {
    list<pair<shared_ptr<Variable> ,shared_ptr<Variable>>> Q;
    unordered_set<string> contains;
    pair<shared_ptr<Variable> ,shared_ptr<Variable>> vp;

    // Initialize...
    for (auto& currentVar : input) {
        vector<int> list = currentVar->getDistanceConstrainedWith();
        for (int j : list) {
            shared_ptr<Variable> consVar = input[j];
            vp = pair<shared_ptr<Variable> ,shared_ptr<Variable>>(currentVar, consVar);
            Q.push_back(vp);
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
                    contains.emplace(str);
                }
            }
        }
    }
}

template <typename NodeType, typename EdgeType>
void DFSSearch<NodeType, EdgeType>::refine_Newest(shared_ptr<Variable> v1, shared_ptr<Variable> v2, int freqThreshold) {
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

template <typename NodeType, typename EdgeType>
int DFSSearch<NodeType, EdgeType>::hasBeenPrecomputed(vector<shared_ptr<Variable>>& autos,vector<int>& preComputed,int i) {
    // Implementation here
    map<int, shared_ptr<myNode>> list = autos[i]->getList();
    
    for (const auto& pair : list) {
        int nodeIndex = pair.first;
        if (preComputed[nodeIndex] == 1) {
            return nodeIndex;
        }
    }
    return i;
}

template <typename NodeType, typename EdgeType>
vector<int> DFSSearch<NodeType, EdgeType>::getIntersection(const vector<vector<int>>& candidates) {
    // Implementation here
    vector<int> inter;
    if (candidates.empty()) {
        return inter;
    }

    const vector<int>& firstSet = candidates[0];
    if (firstSet.empty()) {
        return inter;
    }

    for (int element : firstSet) {
        bool doesIntersect = true;
        for (size_t j = 1; j < candidates.size(); j++) {
            const vector<int>& otherset = candidates[j];
            if (otherset.empty()) {
                return vector<int>();
            }
            if (find(otherset.begin(), otherset.end(), element) == otherset.end()) {
                doesIntersect = false;
                break;
            }
        }
        if (doesIntersect) {
            inter.push_back(element);
        }
    }
    return inter;
}

template <typename NodeType, typename EdgeType>
vector<pair<int, int>> DFSSearch<NodeType, EdgeType>::getZerosIntersectionIndices(
    const vector<VariableCandidates>& variableCandidates) {
    vector<pair<int, int>> points;
    
    // 遍历所有变量候选集对
    for (size_t i = 0; i < variableCandidates.size(); i++) {
        // 获取第一个变量的候选集
        const vector<int>& firstElement = variableCandidates[i].getCandidates();
        if (firstElement.empty()) continue;  // 跳过空的候选集
        
        // 与其他变量的候选集比较
        for (size_t j = i + 1; j < variableCandidates.size(); j++) {
            const vector<int>& secondElement = variableCandidates[j].getCandidates();
            if (secondElement.empty()) continue;  // 跳过空的候选集
            
            // 检查两个候选集是否有交集
            bool doesIntersect = false;
            for (int element : firstElement) {
                if (find(secondElement.begin(), secondElement.end(), element) 
                    != secondElement.end()) {
                    doesIntersect = true;
                    break;
                }
            }
            
            // 如果没有交集，记录这对变量的ID
            if (!doesIntersect) {
                points.emplace_back(
                    variableCandidates[i].getVariableID(), 
                    variableCandidates[j].getVariableID()
                );
            }
        }
    }
    return points;
}

template class DFSSearch<int, double>;