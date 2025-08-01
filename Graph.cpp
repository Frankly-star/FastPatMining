#include "Graph.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <stdexcept>
#include <iostream>
#include <unordered_map>
#include <memory>
#include <queue>
using namespace std;


Graph::Graph(int ID, int freqThresh,int distanceThreshold)
    : nodeCount(0), freqThreshold(freqThresh), m_id(ID), distanceThreshold(distanceThreshold) {
        m_matrix = make_shared<HPListGraph<int, double>>();
    }


void Graph::loadFromFile(const string& fileName) {
    ifstream file(fileName);
    if (!file.is_open()) {
        throw runtime_error("Cannot open file: " + fileName);
    }

    string line;
    int numberOfNodes = 0;

    // Read nodes
    while (getline(file, line)) {
        if (line[0] != 'v') break;

        istringstream iss(line);
        char type;
        int index, label;
        iss >> type >> index >> label;

        if (index != numberOfNodes) {
            throw runtime_error("The node list is not sorted");
        }

        addNode(label);
        vector<int> nLabels{label};
        auto n = make_shared<myNode>(numberOfNodes, nLabels);
        nodes.push_back(n);

        auto& tmp = nodesByLabel[label];
        tmp[n->getID()] = n;
        numberOfNodes++;
    }
    nodeCount = numberOfNodes;


    // Read edges
    do{
        if (line[0] != 'e') break;

        istringstream iss(line);
        char type;
        int index1, index2;
        double label;
        iss >> type >> index1 >> index2 >> label;

        addEdge(index1, index2, label);
    }while (getline(file, line)) ;

    freqNodesByLabel.clear(); 

    
    for(const auto& tmp : nodesByLabel) {
        if (tmp.second.size() >= freqThreshold) {
            sortedFreqLabelsWithFreq.emplace_back(tmp.first, tmp.second.size());
            freqNodesByLabel.emplace(tmp.first, tmp.second);
        }
    }

    // Sort by frequency
    sort(sortedFreqLabelsWithFreq.begin(), sortedFreqLabelsWithFreq.end(),
              [](const auto a, const auto b) {
                if(a.second==b.second) return a.first<b.first; 
                return a.second>b.second;
               });

    // Create sorted labels
    for (const auto& pair : sortedFreqLabelsWithFreq) {
        sortedFreqLabels.emplace_back(pair.first);
    }
}

void Graph::printFreqNodes() const {
    for (const auto& pair : freqNodesByLabel) {
        cout << "Freq Label: " << pair.first << " with size: " << pair.second.size() << endl;
    }
}

void Graph::setShortestPaths(DijkstraEngine& dj, int shortestDistance) {
    for (const auto& pair : freqNodesByLabel) {
        const auto& freqNodes = pair.second;
        int counter = 0;
        for (const auto& nodePair : freqNodes) {
            const auto& node = nodePair.second;
            dj.execute(node->getID(), -2);
            cout << counter++ << endl;
            node->setReachableNodes(dj, freqNodesByLabel);
        }
    }
}

void Graph::setShortestPaths_1hop() {
    for (const auto& pair : freqNodesByLabel) {
        const auto& freqNodes = pair.second;
        int counter = 0;
        for (const auto& nodePair : freqNodes) {
            const auto& node = nodePair.second;
            cout << counter++ << endl;
            node->setReachableNodes_1hop(this, freqNodesByLabel,distanceThreshold);
        }
    }
}

void Graph::setReachablePaths() {
    for (const auto& pair : freqNodesByLabel) {
        const auto& freqNodes = pair.second;
        int counter = 0;
        for (const auto& nodePair : freqNodes) {
            const auto nodeID = nodePair.first;
            vector<bool> visited(nodeCount, false);
            cout << counter++ << endl;
            dfs(nodeID, nodeID, visited, 0, to_string(nodes[nodeID]->getLabel()[0]));
        }
    }
}

void Graph::dfs(int start, int nodeID, vector<bool>& visited, int current_distance, const string& path) {
    visited[nodeID] = true;

    // 遍历邻接边
    auto edge_info = m_matrix->getEdgeIndices(nodeID);

    for (auto edge = edge_info.begin() + FIRSTEDGE; edge < edge_info.begin() + FIRSTEDGE + edge_info[DEGREE]; ++edge) {
        int otherNodeID = m_matrix->getOtherNode(*edge, nodeID);
        char otherLabel = nodes[otherNodeID]->getLabel()[0];

        // 跳过不符合频率要求的节点
        if (freqNodesByLabel.find(otherLabel) == freqNodesByLabel.end()) continue;

        // 计算新距离
        int edge_weight = m_matrix->getEdgeLabel(*edge);
        int new_distance = current_distance + 1;

        // 提前终止条件
        if (new_distance > distanceThreshold) continue;

        if (!visited[otherNodeID]) {
            // 更新路径信息
            string new_path = path + "-" + to_string(otherLabel);
            nodes[start]->dfsReachableEdges[otherLabel][new_path]++;

            // 递归调用（注意传值调用保持visited隔离）
            dfs(start, otherNodeID, visited, new_distance, new_path);
        }
    }

    visited[nodeID] = false; // 取消标记
}




shared_ptr<myNode> Graph::getNode(int ID) {
    return nodes.at(ID);
}

int Graph::addNode(int nodeLabel) {
    return m_matrix->addNodeIndex(nodeLabel);
}

int Graph::addEdge(int nodeA, int nodeB, double edgeLabel) {
    return m_matrix->addEdgeIndex(nodeA, nodeB, edgeLabel, 0);
}

bool Graph::deleteNode(int nodeID,int label)
{
    nodes[nodeID]=nullptr;
    nodeCount--;
    freqNodesByLabel[label].erase(nodeID);
    nodesByLabel[label].erase(nodeID);
    return m_matrix->removeNode(nodeID);
}



int Graph::getDegree(int node) const {
    return m_matrix->getDegree(node);
}


void Graph::getSubgraph(int nodecount) {
    queue<int> q;
    vector<pair<int,int>> nodes;
    vector<pair<pair<int,int>,int>> edges;
    q.push(0);
    int count=0;
    while(!q.empty()&&count<nodecount) {
        int nodeindex = q.front();
        q.pop();
        int label=m_matrix->getNodeLabel(nodeindex);
        nodes.push_back(make_pair(nodeindex,label));
        count++;
        cout<<count<<endl;
        for(int pos=FIRSTEDGE;pos<m_matrix->getEdgeIndices(nodeindex)[DEGREE]+FIRSTEDGE;pos++) {
            int edge=m_matrix->getEdgeIndices(nodeindex)[pos];
            int othernodeindex=m_matrix->getOtherNode(edge, nodeindex);
            int edgelabel=m_matrix->getEdgeLabel(edge);
            edges.push_back(make_pair(make_pair(nodeindex,othernodeindex),edgelabel));
            q.push(othernodeindex);
        }
    }
    ofstream of;
    of.open("subgraph.lg");
    for(int i=0;i<nodes.size();i++) {
        of<<'v'<<' '<<i<<' '<<nodes[i].second<<endl;
    }
    for(int i=0;i<edges.size();i++) {
        for(int j=0;j<nodes.size();j++) {
            if(edges[i].first.first==nodes[j].first) {
                edges[i].first.first=j;
            }
            if(edges[i].first.second==nodes[j].first) {
                edges[i].first.second=j;
            }
        }
        cout<<i<<endl;
    }
    int m=0;
    vector<pair<pair<int,int>,int>>::iterator it=edges.begin();
    while (it != edges.end()) {
        if(it->first.first>nodecount||it->first.second>nodecount) {
            it=edges.erase(it);
            continue;
        }
        cout<<++m<<endl;
        it++;
    }
    sort(edges.begin(),edges.end(),[](const auto& a,const auto& b){
        return a.first.first==b.first.first?a.first.second<b.first.second:a.first.first<b.first.first;
    });
    for(int i=0;i<edges.size();i++) {
        if(i>0&&edges[i].first.first==edges[i-1].first.first&&edges[i].first.second==edges[i-1].first.second&&edges[i].second==edges[i-1].second) {
            continue;
        }
        of<<'e'<<' '<<edges[i].first.first<<' '<<edges[i].first.second<<' '<<edges[i].second<<endl;
    }
    of.close();
}

