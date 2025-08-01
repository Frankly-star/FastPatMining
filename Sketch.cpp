#include"Sketch.h"
#include"DFSCode.h"
#include"HPListGraph.h"
#include"GSpanEdge.h"
#include<fstream>
#include <sstream>
#include<queue>
#include<algorithm>
using namespace std;
bool ifLoad=false;

bool isEnd=false;

Sketch::Sketch(int distance, int freqThreshold,int knums,int extendedge,int ith){
    this->distance = distance;
    this->freqThreshold = freqThreshold;
    this->knums=knums;
    this->extendedge=extendedge;
    this->ith=ith;
    pseudoEdges=map<pair<int,int>,unordered_map<string,int>>();
    lowerBound=-1;
    isEnd=false;
}

shared_ptr<HPListGraph<int, double>> Sketch::getCompleteSketch(int i){
    return completeSketches[i];
}

int Sketch::addNode(int nodeLabel) {
    return sketch.addNodeIndex(nodeLabel);
}

int Sketch::addEdge(int nodeA, int nodeB, double edgeLabel) {
    return sketch.addEdgeIndex(nodeA, nodeB, edgeLabel, 0);
}

void Sketch::loadFromFile(const string& fileName, Graph& graph){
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
        numberOfNodes++;
    }

    DFSCode<int, double> pattern;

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
    addSketch(graph);
}

void Sketch::addSketch(Graph graph){
    int nodeCount = sketch.getNodeCount();
    for(int i=0;i<nodeCount;i++){
        int label = sketch.getNodeLabel(i);
        if(label==-2){
            for(int changeLabel:graph.getSortedFreqLabels()){
                auto tmp=sketch.DeepCopy();
                tmp->changeNodeLabel(i, changeLabel);
                completeSketches.emplace_back(tmp);
            }
        }
    }
}

void Sketch::createMetaPaths(){
    metaPaths.resize(completeSketches.size());
    for(int index=0;index<completeSketches.size();index++){
        vector<int> edgeScore(completeSketches[index]->getEdgeCount(), 0);
        for(int i=0;i<completeSketches[index]->getEdgeCount();i++){
            int nodeA = completeSketches[index]->getNodeA(i);
            int nodeB = completeSketches[index]->getNodeB(i);
            edgeScore[i] = completeSketches[index]->getDegree(nodeA)+completeSketches[index]->getDegree(nodeB)-2;
        }
        while(1){
            int minEdge = -1;
            int minScore = INT32_MAX;
            for(int i=0;i<completeSketches[index]->getEdgeCount();i++){
                if(edgeScore[i]>0 && edgeScore[i]<minScore){
                    minScore = edgeScore[i];
                    minEdge = i;
                }
                else if(edgeScore[i]>0&&edgeScore[i]==minScore){
                    if(min(completeSketches[index]->getDegree(completeSketches[index]->getNodeA(i)), completeSketches[index]->getDegree(completeSketches[index]->getNodeB(i)))<min(completeSketches[index]->getDegree(completeSketches[index]->getNodeA(minEdge)), completeSketches[index]->getDegree(completeSketches[index]->getNodeB(minEdge)))){
                        minEdge = i;
                    }
                }
            }
            if(minEdge==-1){
                break;
            }
            int minNode = completeSketches[index]->getDegree(completeSketches[index]->getNodeA(minEdge))<completeSketches[index]->getDegree(completeSketches[index]->getNodeB(minEdge))?completeSketches[index]->getNodeA(minEdge):completeSketches[index]->getNodeB(minEdge);
            string metaPath = to_string(completeSketches[index]->getNodeLabel(minNode));
            unordered_set<int> visitedNodes;
            visitedNodes.insert(minNode);
            if(index==0){
                vector<int> copyEdgeScore = edgeScore;
                unordered_set<int> visitedNodes2;
                visitedNodes2.insert(minNode);
                string metaIDPath = to_string(minNode);
                string line;
                line=(findMetaIDPath(minNode, metaIDPath, copyEdgeScore, visitedNodes2,-1,completeSketches[index]));
                stringstream IDPath(line);
                string nodeLabel;
                vector<int> IDs;
                while(getline(IDPath,nodeLabel,'_')){
                    IDs.emplace_back(stoi(nodeLabel));
                }
                metaIDPaths.emplace_back(IDs);
            }
            metaPaths[index].emplace_back(findMetaPath(minNode, metaPath, edgeScore, visitedNodes,-1,completeSketches[index]));
        }
    }
    for(int i=0;i<completeSketches.size();i++){
        for(string metaPath:metaPaths[i]){
            cout<<metaPath<<endl;
        }
    }
}

string Sketch::findMetaPath(int node, string metaPath, vector<int> &edgeScore, unordered_set<int> &visitedNodes,int lastEdge,shared_ptr<HPListGraph<int, double>> completeSketch){
    vector<int> edgeIndices = completeSketch->getEdgeIndices(node);
    int maxScore = 0;
    int maxScoreNode = -1;
    int maxScoreEdge = -1;
    for(int pos=FIRSTEDGE;pos<edgeIndices[DEGREE]+FIRSTEDGE;pos++){
        int edgeIndex = edgeIndices[pos];
        int otherNode = completeSketch->getOtherNode(edgeIndex, node);
        if(edgeScore[edgeIndex]>0 && edgeScore[edgeIndex]>maxScore && visitedNodes.find(otherNode)==visitedNodes.end()){
            maxScore = edgeScore[edgeIndex];
            maxScoreNode = otherNode;
            maxScoreEdge = edgeIndex;
        }
    }
    if(maxScoreNode==-1){
        return metaPath;
    }
    metaPath += "_";
    metaPath += to_string(completeSketch->getNodeLabel(maxScoreNode));
    if(lastEdge==-1){
        lastEdge = maxScoreEdge;
    }
    else {
        edgeScore[lastEdge]--;
        edgeScore[maxScoreEdge]--;
        lastEdge = maxScoreEdge;
    }
    visitedNodes.insert(maxScoreNode);
    return findMetaPath(maxScoreNode, metaPath, edgeScore, visitedNodes,lastEdge,completeSketch);
}

string Sketch::findMetaIDPath(int node, string metaIDPath, vector<int> &edgeScore, unordered_set<int> &visitedNodes,int lastEdge,shared_ptr<HPListGraph<int, double>> completeSketch){
    vector<int> edgeIndices = completeSketch->getEdgeIndices(node);
    int maxScore = 0;
    int maxScoreNode = -1;
    int maxScoreEdge = -1;
    for(int pos=FIRSTEDGE;pos<edgeIndices[DEGREE]+FIRSTEDGE;pos++){
        int edgeIndex = edgeIndices[pos];
        int otherNode = completeSketch->getOtherNode(edgeIndex, node);
        if(edgeScore[edgeIndex]>0 && edgeScore[edgeIndex]>maxScore && visitedNodes.find(otherNode)==visitedNodes.end()){
            maxScore = edgeScore[edgeIndex];
            maxScoreNode = otherNode;
            maxScoreEdge = edgeIndex;
        }
    }
    if(maxScoreNode==-1){
        return metaIDPath;
    }
    metaIDPath += "_";
    metaIDPath += to_string(maxScoreNode);
    if(lastEdge==-1){
        lastEdge = maxScoreEdge;
    }
    else {
        edgeScore[lastEdge]--;
        edgeScore[maxScoreEdge]--;
        lastEdge = maxScoreEdge;
    }
    visitedNodes.insert(maxScoreNode);
    return findMetaIDPath(maxScoreNode, metaIDPath, edgeScore, visitedNodes,lastEdge,completeSketch);
}


void Sketch::createMetaPaths2(){
    metaPaths.resize(completeSketches.size());
    for(int index=0;index<completeSketches.size();index++){
        vector<int> edgeScore(completeSketches[index]->getEdgeCount(), 0);
        for(int i=0;i<completeSketches[index]->getEdgeCount();i++){
            int nodeA = completeSketches[index]->getNodeA(i);
            int nodeB = completeSketches[index]->getNodeB(i);
            edgeScore[i] = completeSketches[index]->getDegree(nodeA)+completeSketches[index]->getDegree(nodeB)-2;
        }
        while(1){
            int minEdge = -1;
            int minScore = INT32_MAX;
            for(int i=0;i<completeSketches[index]->getEdgeCount();i++){
                if(edgeScore[i]>0 && edgeScore[i]<minScore){
                    minScore = edgeScore[i];
                    minEdge = i;
                }
                else if(edgeScore[i]>0&&edgeScore[i]==minScore){
                    if(min(completeSketches[index]->getDegree(completeSketches[index]->getNodeA(i)), completeSketches[index]->getDegree(completeSketches[index]->getNodeB(i)))<min(completeSketches[index]->getDegree(completeSketches[index]->getNodeA(minEdge)), completeSketches[index]->getDegree(completeSketches[index]->getNodeB(minEdge)))){
                        minEdge = i;
                    }
                }
            }
            if(minEdge==-1){
                break;
            }
            int minNode = completeSketches[index]->getDegree(completeSketches[index]->getNodeA(minEdge))<=completeSketches[index]->getDegree(completeSketches[index]->getNodeB(minEdge))?completeSketches[index]->getNodeA(minEdge):completeSketches[index]->getNodeB(minEdge);
            string metaPath = to_string(completeSketches[index]->getNodeLabel(minNode));
            unordered_set<int> visitedNodes;
            visitedNodes.insert(minNode);
            if(index==0){
                vector<int> copyEdgeScore = edgeScore;
                unordered_set<int> visitedNodes2;
                visitedNodes2.insert(minNode);
                string metaIDPath = to_string(minNode);
                string line;
                line=(findMetaIDPath(minNode, metaIDPath, copyEdgeScore, visitedNodes2,-1,completeSketches[index],0));
                stringstream IDPath(line);
                string nodeLabel;
                vector<int> IDs;
                while(getline(IDPath,nodeLabel,'_')){
                    IDs.emplace_back(stoi(nodeLabel));
                }
                metaIDPaths.emplace_back(IDs);
            }
            metaPaths[index].emplace_back(findMetaPath(minNode, metaPath, edgeScore, visitedNodes,-1,completeSketches[index],0));
        }
    }
    for(int i=0;i<completeSketches.size();i++){
        for(string metaPath:metaPaths[i]){
            cout<<metaPath<<endl;
        }
    }
}

string Sketch::findMetaPath(int node, string metaPath, vector<int> &edgeScore, unordered_set<int> &visitedNodes,int lastEdge,shared_ptr<HPListGraph<int, double>> completeSketch,int count){
    if(count==2) return metaPath;
    vector<int> edgeIndices = completeSketch->getEdgeIndices(node);
    int maxScore = 0;
    int maxScoreNode = -1;
    int maxScoreEdge = -1;
    for(int pos=FIRSTEDGE;pos<edgeIndices[DEGREE]+FIRSTEDGE;pos++){
        int edgeIndex = edgeIndices[pos];
        int otherNode = completeSketch->getOtherNode(edgeIndex, node);
        if(edgeScore[edgeIndex]>0 && edgeScore[edgeIndex]>maxScore && visitedNodes.find(otherNode)==visitedNodes.end()){
            maxScore = edgeScore[edgeIndex];
            maxScoreNode = otherNode;
            maxScoreEdge = edgeIndex;
        }
    }
    if(maxScoreNode==-1){
        return metaPath;
    }
    metaPath += "_";
    metaPath += to_string(completeSketch->getNodeLabel(maxScoreNode));
    count++;
    if(lastEdge==-1){
        lastEdge = maxScoreEdge;
    }
    else {
        edgeScore[lastEdge]--;
        edgeScore[maxScoreEdge]--;
        lastEdge = maxScoreEdge;
    }
    visitedNodes.insert(maxScoreNode);
    return findMetaPath(maxScoreNode, metaPath, edgeScore, visitedNodes,lastEdge,completeSketch,count);
}

string Sketch::findMetaIDPath(int node, string metaIDPath, vector<int> &edgeScore, unordered_set<int> &visitedNodes,int lastEdge,shared_ptr<HPListGraph<int, double>> completeSketch,int count){
    if(count==2) return metaIDPath;
    vector<int> edgeIndices = completeSketch->getEdgeIndices(node);
    int maxScore = 0;
    int maxScoreNode = -1;
    int maxScoreEdge = -1;
    for(int pos=FIRSTEDGE;pos<edgeIndices[DEGREE]+FIRSTEDGE;pos++){
        int edgeIndex = edgeIndices[pos];
        int otherNode = completeSketch->getOtherNode(edgeIndex, node);
        if(edgeScore[edgeIndex]>0 && edgeScore[edgeIndex]>maxScore && visitedNodes.find(otherNode)==visitedNodes.end()){
            maxScore = edgeScore[edgeIndex];
            maxScoreNode = otherNode;
            maxScoreEdge = edgeIndex;
        }
    }
    if(maxScoreNode==-1){
        return metaIDPath;
    }
    metaIDPath += "_";
    metaIDPath += to_string(maxScoreNode);
    count++;
    if(lastEdge==-1){
        lastEdge = maxScoreEdge;
    }
    else {
        edgeScore[lastEdge]--;
        edgeScore[maxScoreEdge]--;
        lastEdge = maxScoreEdge;
    }
    visitedNodes.insert(maxScoreNode);
    return findMetaIDPath(maxScoreNode, metaIDPath, edgeScore, visitedNodes,lastEdge,completeSketch,count);
}

void Sketch::createMetaPaths3(){
        metaPaths.resize(completeSketches.size());
        metaIDPaths.clear();  // 存储所有节点ID路径（如"0_1_2"）

        for (int idx = 0; idx < completeSketches.size(); ++idx) {
            auto& sketch = completeSketches[idx];
            int nodeCount = sketch->getNodeCount();

            // 遍历每个节点作为起点
            for (int nodeID = 0; nodeID < nodeCount; ++nodeID) {
                vector<int> path = {completeSketches[idx]->getNodeLabel(nodeID)};
                vector<int> idPath= {nodeID};
                unordered_set<int> visited;
                visited.insert(nodeID);
                dfs(idx, nodeID, path, idPath, visited, sketch);
            }

            for(auto metapath:metaPaths[idx]){
                cout<<metapath<<endl;
            }
        }

}

void Sketch::dfs(int sketchIdx, int curNode, vector<int>& curPath, vector<int>&curIdPath, unordered_set<int>& visited, shared_ptr<HPListGraph<int, double>> sketch) {
    
    bool hasUnvisitedNeighbor = false; // 标记是否存在未访问邻居


    // 遍历邻接节点（保持不重复访问）
    vector<int> edgeIndices = sketch->getEdgeIndices(curNode);
    for(int pos=FIRSTEDGE;pos<edgeIndices[DEGREE]+FIRSTEDGE;pos++){
        int edgeIndex = edgeIndices[pos];
        int neighbor = sketch->getOtherNode(edgeIndex, curNode);
        if (!visited.count(neighbor)) {
            hasUnvisitedNeighbor=true;
            visited.insert(neighbor);
            curPath.push_back(completeSketches[sketchIdx]->getNodeLabel(neighbor));
            curIdPath.push_back(neighbor);
            dfs(sketchIdx, neighbor, curPath, curIdPath, visited, sketch);
            curPath.pop_back();
            curIdPath.pop_back();
            visited.erase(neighbor);
        }
    }

        // 关键修改1：仅记录长度≥3的路径
    if (!hasUnvisitedNeighbor && curPath.size() >= 3) {
        // 生成节点ID路径字符串（如"0_1_2"）
        string path;

        for (size_t i = 0; i < curPath.size(); ++i) {
            path += (i == 0 ? "" : "_") + to_string(curPath[i]);
        }
        
        // 直接存储元路径和ID路径
        metaPaths[sketchIdx].push_back(path);  // 存储路径结构
        if(sketchIdx==0)    metaIDPaths.push_back(curIdPath);          // 存储所有实例
    }
}


void Sketch::setPseudoEdges(Graph graph){
    if(ifLoad==true){
        ifstream file("./pseudo.txt");
        if (!file.is_open()) {
            throw runtime_error("Cannot open file: pseudo.txt");
        }
        string line;
        while(getline(file,line)){
            istringstream iss(line);
            int nodeA,nodeB;
            string path;
            int freq;
            iss>>nodeA>>nodeB>>path>>freq;
            pseudoEdges[make_pair(nodeA,nodeB)][path]=freq;
        }
        return;
    }
    int deletecount=0;
    auto sortedFreqLabels=graph.getSortedFreqLabels();
    queue<shared_ptr<HPListGraph<int,double>>> candidatesPaths;
    set<pair<int,int>> freqedges;
    for(auto label:sortedFreqLabels){
        shared_ptr<HPListGraph<int, double>> PathGraph = make_shared<HPListGraph<int, double>>();
        PathGraph->addNodeIndex(label);
        candidatesPaths.push(PathGraph->DeepCopy());
    }
    for(int i=0;i<distance;i++){
        int size=candidatesPaths.size();
        for(int j=0;j<size;j++){
            auto PathGraph=candidatesPaths.front();
            candidatesPaths.pop();
            for(auto label:sortedFreqLabels){
                auto tmp=PathGraph->DeepCopy();
                tmp->addNodeIndex(label);
                tmp->addEdgeIndex(i,i+1,0,0);
                if(i!=0&&freqedges.count(make_pair(tmp->getNodeLabel(tmp->getNodeA(i)),tmp->getNodeLabel(tmp->getNodeB(i))))==0) continue;
                DFSCode<int, double> tmpCode(sortedFreqLabels, make_shared<Graph>(graph), unordered_map<int, unordered_set<int>>(), tmp);
                deletecount++;
                if(int fq=tmpCode.frequency();fq>=freqThreshold){
                    if(i==0){
                        freqedges.emplace(make_pair(tmp->getNodeLabel(tmp->getNodeA(0)),tmp->getNodeLabel(tmp->getNodeB(0))));
                    }
                    string pathString;
                    for(int index=0;index<tmp->getNodeCount();index++){
                        pathString+=to_string(tmp->getNodeLabel(index));
                        if(index!=tmp->getNodeCount()-1) pathString+='-';
                    }
                    pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))][pathString]=fq;
                    candidatesPaths.push(tmp->DeepCopy());
                }
            }
        }
    }
    int edgecount=0;
    ofstream of;
    of.open("pseudo.txt");
    for(auto it=pseudoEdges.begin();it!=pseudoEdges.end();it++){
        auto iter=it->second.begin();
        while(iter!=it->second.end()){
            of<<it->first.first<<" "<<it->first.second<<" "<<iter->first<<" "<<iter->second<<endl;
            iter++;
            edgecount++;
        }
    }
    of<<"deletecount: "<<deletecount<<endl;
    of<<"edgecount: "<<edgecount<<endl<<endl;
    of.close();
}

set<pair<int,int>> randomedge;

void Sketch::setPaths(Graph graph){
    randomedge.clear();
    srand((ith+1)*4);
    //vector<pair<int,int>> randomseed={make_pair(0,1),make_pair(1,2),make_pair(1,2),make_pair(2,3),make_pair(2,3),make_pair(1,4),make_pair(0,1),make_pair(1,4),make_pair(1,2),make_pair(1,4)};

    
    while(randomedge.size()<extendedge){
        int edgeindex=(rand() % (completeSketches[0]->getEdgeCount()));
        randomedge.emplace(completeSketches[0]->getNodeA(edgeindex),completeSketches[0]->getNodeB(edgeindex));
        //randomedge.emplace(randomseed[2*ith]);
        //randomedge.emplace(randomseed[2*ith+1]);
    }
    int deletecount=0;
    auto sortedFreqLabels=graph.getSortedFreqLabels();
    queue<shared_ptr<HPListGraph<int,double>>> candidatesPaths;
    map<pair<int,int>,int> freqedges;
    shared_ptr<HPListGraph<int,double>> hpgraph=graph.getListGraph();
    vector<int> edgeNodesAndDirection=hpgraph->getEdgeNodesAndDirection();
    for(int j=0;j<hpgraph->getEdgeCount();j++){
        int nodeA =edgeNodesAndDirection[j*3+NODEA];
        int nodeB =edgeNodesAndDirection[j*3+NODEB];
        freqedges[make_pair(hpgraph->getNodeLabel(nodeA),hpgraph->getNodeLabel(nodeB))]++;
        freqedges[make_pair(hpgraph->getNodeLabel(nodeB),hpgraph->getNodeLabel(nodeA))]++;
    }
    auto iter=freqedges.begin();
    while(iter!=freqedges.end()){
        if(iter->second<freqThreshold){
            iter=freqedges.erase(iter);
            continue;
        }
        iter++;
    }
    set<pair<int,int>> candedges;
    for(auto completeSketch:completeSketches){
        for(auto edgepair:randomedge){
            candedges.insert(make_pair(completeSketch->getNodeLabel(edgepair.first),completeSketch->getNodeLabel(edgepair.second)));
        }
    }
    for(auto candedge:candedges){
        int source=candedge.first;
        int des=candedge.second;
        while(!candidatesPaths.empty()) candidatesPaths.pop();
        shared_ptr<HPListGraph<int, double>> PathGraph = make_shared<HPListGraph<int, double>>();
        PathGraph->addNodeIndex(source);
        candidatesPaths.push(PathGraph->DeepCopy());
        for(int i=0;i<distance-1;i++){
            int size=candidatesPaths.size();
            for(int j=0;j<size;j++){
                auto PathGraph=candidatesPaths.front();
                candidatesPaths.pop();
                for(auto label:sortedFreqLabels){
                    auto tmp=PathGraph->DeepCopy();
                    tmp->addNodeIndex(label);
                    tmp->addEdgeIndex(i,i+1,0,0);
                    if(freqedges.find(make_pair(tmp->getNodeLabel(tmp->getNodeA(i)),tmp->getNodeLabel(tmp->getNodeB(i))))==freqedges.end()) 
                    {
                        deletecount++;
                        continue;//不存在这种边
                    }
                    DFSCode<int, double> tmpCode(sortedFreqLabels, make_shared<Graph>(graph), unordered_map<int, unordered_set<int>>(), tmp);
                    string pathString;
                    for(int index=0;index<tmp->getNodeCount();index++){
                        pathString+=to_string(tmp->getNodeLabel(index));
                        if(index!=tmp->getNodeCount()-1) pathString+='-';
                    }
                    string reversePath;
                    for(int index=tmp->getNodeCount()-1;index>=0;index--){
                        reversePath+=to_string(tmp->getNodeLabel(index));
                        if(index!=0) reversePath+='-';
                    }
                    if(pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))].find(pathString)!=pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))].end()){//如果已经存在不需要再次计算
                        deletecount++;
                        continue;
                    }
                    if(int fq=tmpCode.frequency();fq>=freqThreshold){
                        pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))][pathString]=fq;
                        pseudoEdges[make_pair(tmp->getNodeLabel(tmp->getNodeCount()-1),tmp->getNodeLabel(0))][reversePath]=fq;
                        candidatesPaths.push(tmp->DeepCopy());
                    }
                }
            }
        }
        int size=candidatesPaths.size();
        for(int i=0;i<size;i++){
            auto PathGraph=candidatesPaths.front();
            candidatesPaths.pop();
            auto tmp=PathGraph->DeepCopy();
            tmp->addNodeIndex(des);
            tmp->addEdgeIndex(distance-1,distance,0,0);
            if(freqedges.find(make_pair(tmp->getNodeLabel(tmp->getNodeA(distance-1)),tmp->getNodeLabel(tmp->getNodeB(distance-1))))==freqedges.end()) 
            {
                deletecount++;
                continue;//不存在这种边
            }
            DFSCode<int, double> tmpCode(sortedFreqLabels, make_shared<Graph>(graph), unordered_map<int, unordered_set<int>>(), tmp);
            string pathString;
            for(int index=0;index<tmp->getNodeCount();index++){
                pathString+=to_string(tmp->getNodeLabel(index));
                if(index!=tmp->getNodeCount()-1) pathString+='-';
            }
            string reversePath;
            for(int index=tmp->getNodeCount()-1;index>=0;index--){
                reversePath+=to_string(tmp->getNodeLabel(index));
                if(index!=0) reversePath+='-';
            }
            if(pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))].find(pathString)!=pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))].end()){//如果已经存在不需要再次计算
                deletecount++;
                continue;
            }
            if(int fq=tmpCode.frequency();fq>=freqThreshold){
                pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))][pathString]=fq;
                pseudoEdges[make_pair(tmp->getNodeLabel(tmp->getNodeCount()-1),tmp->getNodeLabel(0))][reversePath]=fq;
                candidatesPaths.push(tmp->DeepCopy());
            }
        }
    }
    int edgecount=0;
    ofstream of;
    of.open("pseudo.txt",ios::app);
    for(auto it=pseudoEdges.begin();it!=pseudoEdges.end();it++){
        auto iter=it->second.begin();
        while(iter!=it->second.end()){
            of<<it->first.first<<" "<<it->first.second<<" "<<iter->first<<" "<<iter->second<<endl;
            iter++;
            edgecount++;
        }
    }
    of<<"deletecount: "<<deletecount<<endl;
    of<<"edgecount: "<<edgecount<<endl<<endl;
    of.close();
}

void Sketch::setPathsBatch(Graph graph){
    randomedge.clear();
    srand((ith+1)*4);
    
    while(randomedge.size()<extendedge){
        int edgeindex=(rand() % (completeSketches[0]->getEdgeCount()));
        randomedge.emplace(completeSketches[0]->getNodeA(edgeindex),completeSketches[0]->getNodeB(edgeindex));
    }
    
    int deletecount=0;
    auto sortedFreqLabels=graph.getSortedFreqLabels();
    map<pair<int,int>,int> freqedges;
    shared_ptr<HPListGraph<int,double>> hpgraph=graph.getListGraph();
    vector<int> edgeNodesAndDirection=hpgraph->getEdgeNodesAndDirection();
    
    // 构建频繁边映射
    for(int j=0;j<hpgraph->getEdgeCount();j++){
        int nodeA =edgeNodesAndDirection[j*3+NODEA];
        int nodeB =edgeNodesAndDirection[j*3+NODEB];
        freqedges[make_pair(hpgraph->getNodeLabel(nodeA),hpgraph->getNodeLabel(nodeB))]++;
        freqedges[make_pair(hpgraph->getNodeLabel(nodeB),hpgraph->getNodeLabel(nodeA))]++;
    }
    
    auto iter=freqedges.begin();
    while(iter!=freqedges.end()){
        if(iter->second<freqThreshold){
            iter=freqedges.erase(iter);
            continue;
        }
        iter++;
    }
    
    // 按起点分组候选边
    map<int, vector<int>> sourceGroups; // source -> vector of destinations
    set<pair<int,int>> candedges;
    for(auto completeSketch:completeSketches){
        for(auto edgepair:randomedge){
            int source = completeSketch->getNodeLabel(edgepair.first);
            int des = completeSketch->getNodeLabel(edgepair.second);
            candedges.insert(make_pair(source, des));
            sourceGroups[source].push_back(des);
        }
    }
    
    // 批量处理每个起点组
    for(auto& sourceGroup : sourceGroups){
        int source = sourceGroup.first;
        vector<int>& destinations = sourceGroup.second;
        
        // 为当前起点初始化候选路径队列
        queue<shared_ptr<HPListGraph<int,double>>> candidatesPaths;
        shared_ptr<HPListGraph<int, double>> PathGraph = make_shared<HPListGraph<int, double>>();
        PathGraph->addNodeIndex(source);
        candidatesPaths.push(PathGraph->DeepCopy());
        
        // 生成中间路径(distance-1层)
        for(int i=0;i<distance-1;i++){
            int size=candidatesPaths.size();
            for(int j=0;j<size;j++){
                auto PathGraph=candidatesPaths.front();
                candidatesPaths.pop();
                for(auto label:sortedFreqLabels){
                    auto tmp=PathGraph->DeepCopy();
                    tmp->addNodeIndex(label);
                    tmp->addEdgeIndex(i,i+1,0,0);
                    if(freqedges.find(make_pair(tmp->getNodeLabel(tmp->getNodeA(i)),tmp->getNodeLabel(tmp->getNodeB(i))))==freqedges.end()) {
                        deletecount++;
                        continue;
                    }
                    
                    DFSCode<int, double> tmpCode(sortedFreqLabels, make_shared<Graph>(graph), unordered_map<int, unordered_set<int>>(), tmp);
                    string pathString;
                    for(int index=0;index<tmp->getNodeCount();index++){
                        pathString+=to_string(tmp->getNodeLabel(index));
                        if(index!=tmp->getNodeCount()-1) pathString+='-';
                    }
                    string reversePath;
                    for(int index=tmp->getNodeCount()-1;index>=0;index--){
                        reversePath+=to_string(tmp->getNodeLabel(index));
                        if(index!=0) reversePath+='-';
                    }
                    
                    if(pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))].find(pathString)!=pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))].end()){
                        deletecount++;
                        continue;
                    }
                    
                    if(int fq=tmpCode.frequency();fq>=freqThreshold){
                        pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))][pathString]=fq;
                        pseudoEdges[make_pair(tmp->getNodeLabel(tmp->getNodeCount()-1),tmp->getNodeLabel(0))][reversePath]=fq;
                        candidatesPaths.push(tmp->DeepCopy());
                    }
                }
            }
        }
        
        // 为当前起点的所有目标终点完成路径
        int size=candidatesPaths.size();
        for(int i=0;i<size;i++){
            auto PathGraph=candidatesPaths.front();
            candidatesPaths.pop();
            
            // 对每个目标终点尝试连接
            for(int des : destinations){
                auto tmp=PathGraph->DeepCopy();
                tmp->addNodeIndex(des);
                tmp->addEdgeIndex(distance-1,distance,0,0);
                
                if(freqedges.find(make_pair(tmp->getNodeLabel(tmp->getNodeA(distance-1)),tmp->getNodeLabel(tmp->getNodeB(distance-1))))==freqedges.end()) {
                    deletecount++;
                    continue;
                }
                
                DFSCode<int, double> tmpCode(sortedFreqLabels, make_shared<Graph>(graph), unordered_map<int, unordered_set<int>>(), tmp);
                string pathString;
                for(int index=0;index<tmp->getNodeCount();index++){
                    pathString+=to_string(tmp->getNodeLabel(index));
                    if(index!=tmp->getNodeCount()-1) pathString+='-';
                }
                string reversePath;
                for(int index=tmp->getNodeCount()-1;index>=0;index--){
                    reversePath+=to_string(tmp->getNodeLabel(index));
                    if(index!=0) reversePath+='-';
                }
                
                if(pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))].find(pathString)!=pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))].end()){
                    deletecount++;
                    continue;
                }
                
                if(int fq=tmpCode.frequency();fq>=freqThreshold){
                    pseudoEdges[make_pair(tmp->getNodeLabel(0),tmp->getNodeLabel(tmp->getNodeCount()-1))][pathString]=fq;
                    pseudoEdges[make_pair(tmp->getNodeLabel(tmp->getNodeCount()-1),tmp->getNodeLabel(0))][reversePath]=fq;
                }
            }
        }
    }
    
    // 保存结果
    int edgecount=0;
    ofstream of;
    of.open("pseudo.txt",ios::app);
    for(auto it=pseudoEdges.begin();it!=pseudoEdges.end();it++){
        auto iter=it->second.begin();
        while(iter!=it->second.end()){
            of<<it->first.first<<" "<<it->first.second<<" "<<iter->first<<" "<<iter->second<<endl;
            iter++;
            edgecount++;
        }
    }
    of<<"deletecount: "<<deletecount<<endl;
    of<<"edgecount: "<<edgecount<<endl<<endl;
    of.close();
}


void Sketch::createNodeSignatures(Graph graph){
    
    int totalprunodecount=0;
    int pruedgecount=0;
    int maxprunodecount=0;
    pathTable.resize(completeSketches.size());
    
    for(int i=0;i<completeSketches.size();i++){
        int prunodecount=0;
        unordered_map<int,int> nodeLabelsCount;
        for(auto metaPath:metaPaths[i]){
            stringstream ss(metaPath);
            string nodeLabel;
            while(getline(ss, nodeLabel, '_')){
                nodeLabelsCount[stoi(nodeLabel)]++;
            }
        }
        auto iter = nodeLabelsCount.begin();
        int maxCount =0,maxNodeLabel = -1;
        while(iter!=nodeLabelsCount.end()){
            if(iter->second>maxCount){
                maxCount = iter->second;
                maxNodeLabel = iter->first;
            }
            iter++;
        }

        //initialize nodeSignatures
        nodeSignatures.clear();
        nodeSignatures.resize(graph.getNumberOfNodes(),false);
        nodeSignaturesWithPath.resize(graph.getNumberOfNodes());
        for(int j=0;j<graph.getNumberOfNodes();j++){
            if(graph.getNode(j)->getLabel()[0]!=maxNodeLabel){
                nodeSignatures[j]=true;
            }
        }
        

        for(int metaPathIndex=0;metaPathIndex<metaPaths[i].size();metaPathIndex++){
            string metaPath=metaPaths[i][metaPathIndex];
            stringstream ss(metaPath);
            string nodeLabel;
            vector<int> nodeLabels;
            while(getline(ss, nodeLabel, '_')){
                nodeLabels.emplace_back(stoi(nodeLabel));
            }
            shared_ptr<HPListGraph<int, double>> metaPathGraph = make_shared<HPListGraph<int, double>>();
            for(int j=0;j<nodeLabels.size();j++){
                metaPathGraph->addNodeIndex(nodeLabels[j]);
            }
            for(int j=0;j<nodeLabels.size()-1;j++){
                metaPathGraph->addEdgeIndex(j,j+1,0,0);
            }
            DFSCode<int, double> tmpCode(graph.getSortedFreqLabels(), make_shared<Graph>(graph), unordered_map<int, unordered_set<int>>(), metaPathGraph);
            string tmpPathstr;
            string reverseTmpPathstr;
            for(int tmpNodeindex=0;tmpNodeindex<metaPathGraph->getNodeCount();tmpNodeindex++){
                tmpPathstr+=to_string(metaPathGraph->getNodeLabel(tmpNodeindex));
                if(tmpNodeindex!=metaPathGraph->getNodeCount()-1) tmpPathstr+='-';
            }
            for(int tmpNodeindex=metaPathGraph->getNodeCount()-1;tmpNodeindex>=0;tmpNodeindex--){
                reverseTmpPathstr+=to_string(metaPathGraph->getNodeLabel(tmpNodeindex));
                if(tmpNodeindex!=0) reverseTmpPathstr+='-';
            }

            int freq;
            if(patternIso.find(tmpPathstr)!=patternIso.end()) freq=patternIso[tmpPathstr];
            else freq=tmpCode.frequency(nodeInstances,nodeSignatures,maxNodeLabel);
            patternIso[tmpPathstr]=freq;
            patternIso[reverseTmpPathstr]=freq;
            if(freq>=freqThreshold){
                for(int edgeIndex=0;edgeIndex<metaPathGraph->getEdgeCount();edgeIndex++){
                    int nodeA = metaPathGraph->getNodeA(edgeIndex);
                    int nodeB = metaPathGraph->getNodeB(edgeIndex);
                    if(metaIDPaths[metaPathIndex][nodeA]>metaIDPaths[metaPathIndex][nodeB]){
                        swap(nodeA,nodeB);
                    }
                    int labelA = metaPathGraph->getNodeLabel(nodeA);
                    int labelB = metaPathGraph->getNodeLabel(nodeB);
                    string Path=to_string(labelA)+"-"+to_string(labelB);
                    if(metaIDPaths[metaPathIndex][nodeA]>metaIDPaths[metaPathIndex][nodeB]) {
                        swap(nodeA,nodeB);
                        swap(labelA,labelB);
                        stringstream tmpss(Path);
                        vector<int> tmplabels;
                        string tmp_node_label_str;
                        while(getline(tmpss,tmp_node_label_str,'-')){
                            tmplabels.emplace_back(stoi(tmp_node_label_str));
                        }
                        string reversedpath;
                        for(int k=tmplabels.size()-1;k>=0;k--){
                            reversedpath+=to_string(tmplabels[k]);
                            if(k!=0){
                                reversedpath+="-";
                            }
                        }
                        if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].find(reversedpath)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].end()){
                            pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].first=freq;
                            pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].second.emplace(metaPath);
                        }
                        else{
                            pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].first=min(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].first);
                            pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].second.emplace(metaPath);
                        }
                        swap(nodeA,nodeB);
                        swap(labelA,labelB);
                    }
                    else{
                        if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].find(Path)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].end()){
                            pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][Path].first=freq;
                            pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][Path].second.emplace(metaPath);
                            for(auto nodeID:nodeInstances){
                                nodeSignaturesWithPath[nodeID][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].emplace_back(Path);
                            }
                        }
                        else{
                            pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][Path].first=min(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][Path].first);
                            pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][Path].second.emplace(metaPath);
                            for(auto nodeID:nodeInstances){
                                nodeSignaturesWithPath[nodeID][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].emplace_back(Path);
                            }
                        }
                    }

                }
                nodeInstances.clear();
            }
            vector<int> edgeNodesAndDirection=metaPathGraph->getEdgeNodesAndDirection();
            vector<int> visited(metaPathGraph->getEdgeCount(),0);
            for(int j=0;j<metaPathGraph->getEdgeCount();j++){
                int nodeA =edgeNodesAndDirection[j*3+NODEA];
                int nodeB =edgeNodesAndDirection[j*3+NODEB];
                int CSnodeA=metaIDPaths[metaPathIndex][nodeA];
                int CSnodeB=metaIDPaths[metaPathIndex][nodeB];
                if(CSnodeA>CSnodeB) swap(CSnodeA,CSnodeB);
                if(randomedge.count(make_pair(CSnodeA,CSnodeB))==0) visited[j]=-1;
            }
            for(int j=0;j<metaPathGraph->getEdgeCount();j++){
                int nodeA =edgeNodesAndDirection[j*3+NODEA];
                int nodeB =edgeNodesAndDirection[j*3+NODEB];
                int labelA=metaPathGraph->getNodeLabel(nodeA);
                int labelB=metaPathGraph->getNodeLabel(nodeB);
                int CSnodeA=metaIDPaths[metaPathIndex][nodeA];
                int CSnodeB=metaIDPaths[metaPathIndex][nodeB];
                if(CSnodeA>CSnodeB) swap(CSnodeA,CSnodeB);
                if(randomedge.count(make_pair(CSnodeA,CSnodeB))==0) continue;
                visited[j]=-1;
                for(auto pathwithCount:pseudoEdges[make_pair(labelA,labelB)]){
                    string path=pathwithCount.first;
                    stringstream ss(path);
                    vector<int> labels;
                    string node_label_str;
                    if(nodeB==0)
                    {
                        cout<<path<<endl;
                    }
                    while(getline(ss,node_label_str,'-')){
                        labels.emplace_back(stoi(node_label_str));
                    }
                    if(labels.size()==2){
                        continue;
                    }
                    shared_ptr<HPListGraph<int, double>> tmp=make_shared<HPListGraph<int, double>>();
                    for(int k=0;k<metaPathGraph->getNodeCount()+labels.size()-2;k++){
                    //reconstruct path
                        if(k<nodeB){
                            tmp->addNodeIndex(metaPathGraph->getNodeLabel(k));
                        }
                        else if(k==nodeB){
                            k--;
                            for(int i=1;i<labels.size()-1;i++){//remove the first and last node label
                                tmp->addNodeIndex(labels[i]);
                                k++;
                            }
                        }
                        else{
                            tmp->addNodeIndex(metaPathGraph->getNodeLabel(k-(labels.size()-2)));
                        }
                    }
                    for(int k=0;k<metaPathGraph->getEdgeCount();k++){
                        int a,b;
                        a=edgeNodesAndDirection[k*3+NODEA];
                        b=edgeNodesAndDirection[k*3+NODEB];
                        if(a==nodeA&&b==nodeB){
                            tmp->addEdgeIndex(a,b,0,0);
                            for(int k=0;k<labels.size()-2;k++){
                                tmp->addEdgeIndex(b+k,b+k+1,0,0);
                            }
                        }
                        else{
                            a=a<nodeB?a:a+labels.size()-2;
                            b=b<nodeB?b:b+labels.size()-2;
                            tmp->addEdgeIndex(a,b,0,0);
                        }
                    }

                    DFSCode<int, double> tmpCode(graph.getSortedFreqLabels(), make_shared<Graph>(graph), unordered_map<int, unordered_set<int>>(), tmp);
                    
                    visited[j]=tmp->getNodeCount()-metaPathGraph->getNodeCount();
                    string tmpPathstr;
                    string reverseTmpPathstr;
                    for(int tmpNodeindex=0;tmpNodeindex<tmp->getNodeCount();tmpNodeindex++){
                        tmpPathstr+=to_string(tmp->getNodeLabel(tmpNodeindex));
                        if(tmpNodeindex!=tmp->getNodeCount()-1) tmpPathstr+='-';
                    }
                    for(int tmpNodeindex=tmp->getNodeCount()-1;tmpNodeindex>=0;tmpNodeindex--){
                        reverseTmpPathstr+=to_string(tmp->getNodeLabel(tmpNodeindex));
                        if(tmpNodeindex!=0) reverseTmpPathstr+='-';
                    }

                    int freq;
                    if(patternIso.find(tmpPathstr)!=patternIso.end()) freq=patternIso[tmpPathstr];
                    else freq=tmpCode.frequency(nodeInstances,nodeSignatures,maxNodeLabel);
                    patternIso[tmpPathstr]=freq;
                    patternIso[reverseTmpPathstr]=freq;
                    if(freq>=freqThreshold){
                        if(metaIDPaths[metaPathIndex][nodeA]>metaIDPaths[metaPathIndex][nodeB]) 
                        {
                            swap(nodeA,nodeB);
                            swap(labelA,labelB);
                            string reversedpath;
                            for(int k=labels.size()-1;k>=0;k--){
                                reversedpath+=to_string(labels[k]);
                                if(k!=0){
                                    reversedpath+="-";
                                }
                            }
                            if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].find(reversedpath)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].end()){
                                pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].first=freq;
                                pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].second.emplace(metaPath);
                            }
                            else{
                                pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].first=min(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].first);
                                pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][reversedpath].second.emplace(metaPath);
                            }
                            swap(nodeA,nodeB);
                            swap(labelA,labelB);
                        }
                        else{
                            if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].find(path)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])].end()){
                                pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][path].first=freq;
                                pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][path].second.emplace(metaPath);
                            }
                            else{
                                pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][path].first=min(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][path].first);
                                pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][nodeA],metaIDPaths[metaPathIndex][nodeB])][path].second.emplace(metaPath);
                            }                            
                        }
                        for(int tmpedgeIndex=0;tmpedgeIndex<metaPathGraph->getEdgeCount();tmpedgeIndex++){
                            int tmpnodeA = metaPathGraph->getNodeA(tmpedgeIndex);
                            int tmpnodeB = metaPathGraph->getNodeB(tmpedgeIndex);
                            int tmplabelA = metaPathGraph->getNodeLabel(tmpnodeA);
                            int tmplabelB = metaPathGraph->getNodeLabel(tmpnodeB);

                            if(tmpnodeA==nodeA&&tmpnodeB==nodeB){
                                continue;
                            }

                            if(metaIDPaths[metaPathIndex][tmpnodeA]>metaIDPaths[metaPathIndex][tmpnodeB]) 
                            {
                                swap(tmpnodeA,tmpnodeB);
                                swap(tmplabelA,tmplabelB);
                                string reversedpath;
                                reversedpath+=to_string(tmplabelA)+"-"+to_string(tmplabelB);
                                if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])].find(reversedpath)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])].end()){
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][reversedpath].first=freq;
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][reversedpath].second.emplace(metaPath);
                                    for(auto nodeID:nodeInstances){
                                        nodeSignaturesWithPath[nodeID][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])].emplace_back(reversedpath);
                                    }
                                }
                                else{
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][reversedpath].first=min(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][reversedpath].first);
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][reversedpath].second.emplace(metaPath);
                                    for(auto nodeID:nodeInstances){
                                        nodeSignaturesWithPath[nodeID][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])].emplace_back(reversedpath);
                                    }
                                }
                                swap(tmpnodeA,tmpnodeB);
                                swap(tmplabelA,tmplabelB);
                            }
                            else{
                                string tmpPath;
                                tmpPath+=to_string(tmplabelA)+"-"+to_string(tmplabelB);
                                if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])].find(tmpPath)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])].end()){
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][tmpPath].first=freq;
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][tmpPath].second.emplace(metaPath);
                                }
                                else{
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][tmpPath].first=min(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][tmpPath].first);
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tmpnodeA],metaIDPaths[metaPathIndex][tmpnodeB])][tmpPath].second.emplace(metaPath);
                                }                            
                            }
                        }
                        nodeInstances.clear();
                    }
                    
                    candidates.emplace(tmp,visited);
                    visited[j]=0;
                }
            }
            while(!candidates.empty()){
                cout<<"candidates size ======"<<candidates.size()<<endl;
                auto current=candidates.front();
                candidates.pop();
                int count=0;
                auto pattern=current.first;
                for(int index=0;index<metaPathGraph->getEdgeCount();index++){
                    if(current.second[index]==-1){
                        continue;
                    }
                    if(current.second[index]!=0&&current.second[index]!=-1){
                        count+=current.second[index];
                        continue;
                    }
                    int metaNodeA=metaPathGraph->getNodeA(index);
                    int metaNodeB=metaPathGraph->getNodeB(index);
                    int nodeA=pattern->getEdgeNodesAndDirection()[count*3+index*3+NODEA];
                    int nodeB=pattern->getEdgeNodesAndDirection()[count*3+index*3+NODEB];
                    
                    int labelA=pattern->getNodeLabel(nodeA);
                    int labelB=pattern->getNodeLabel(nodeB);
                    current.second[index]=-1;
                    for(auto pathwithCount:pseudoEdges[make_pair(labelA,labelB)]){
                        string path=pathwithCount.first;
                        stringstream ss(path);
                        vector<int> labels;
                        string node_label_str;
                        while(getline(ss,node_label_str,'-')){
                            labels.emplace_back(stoi(node_label_str));
                        }
                        if(labels.size()==2){
                            continue;
                        }
                        shared_ptr<HPListGraph<int, double>> tmp=make_shared<HPListGraph<int, double>>();
                        for(int k=0;k<pattern->getNodeCount()+labels.size()-2;k++){
                        //reconstruct path
                            if(k<nodeB){
                                tmp->addNodeIndex(pattern->getNodeLabel(k));
                            }
                            else if(k==nodeB){
                                k--;
                                for(int i=1;i<labels.size()-1;i++){//remove the first and last node label
                                    tmp->addNodeIndex(labels[i]);
                                    k++;
                                }
                            }
                            else{
                                tmp->addNodeIndex(pattern->getNodeLabel(k-(labels.size()-2)));
                            }
                        }
                        for(int k=0;k<pattern->getEdgeCount();k++){
                            int a,b;
                            a=pattern->getEdgeNodesAndDirection()[k*3+NODEA];
                            b=pattern->getEdgeNodesAndDirection()[k*3+NODEB];
                            if(a==nodeA&&b==nodeB){
                                tmp->addEdgeIndex(a,b,0,0);
                                for(int k=0;k<labels.size()-2;k++){
                                    tmp->addEdgeIndex(b+k,b+k+1,0,0);
                                }
                            }
                            else{
                                a=a<nodeB?a:a+labels.size()-2;
                                b=b<nodeB?b:b+labels.size()-2;
                                tmp->addEdgeIndex(a,b,0,0);
                            }
                        }
                        DFSCode<int, double> tmpCode(graph.getSortedFreqLabels(), make_shared<Graph>(graph), unordered_map<int, unordered_set<int>>(), tmp);
                        
                        string tmpPathstr;
                        string reverseTmpPathstr;
                        for(int tmpNodeindex=0;tmpNodeindex<tmp->getNodeCount();tmpNodeindex++){
                            tmpPathstr+=to_string(tmp->getNodeLabel(tmpNodeindex));
                            if(tmpNodeindex!=tmp->getNodeCount()-1) tmpPathstr+='-';
                        }
                        for(int tmpNodeindex=tmp->getNodeCount()-1;tmpNodeindex>=0;tmpNodeindex--){
                            reverseTmpPathstr+=to_string(tmp->getNodeLabel(tmpNodeindex));
                            if(tmpNodeindex!=0) reverseTmpPathstr+='-';
                        }

                        int freq;
                        if(patternIso.find(tmpPathstr)!=patternIso.end()) freq=patternIso[tmpPathstr];
                        else freq=tmpCode.frequency(nodeInstances,nodeSignatures,maxNodeLabel);
                        patternIso[tmpPathstr]=freq;
                        patternIso[reverseTmpPathstr]=freq;
                        if(freq>=freqThreshold){
                            if(metaIDPaths[metaPathIndex][metaNodeA]>metaIDPaths[metaPathIndex][metaNodeB]) 
                            {
                                swap(metaNodeA,metaNodeB);
                                swap(labelA,labelB);
                                string reversedpath;
                                for(int k=labels.size()-1;k>=0;k--){
                                    reversedpath+=to_string(labels[k]);
                                    if(k!=0){
                                        reversedpath+="-";
                                    }
                                }
                                if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])].find(reversedpath)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])].end()){
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][reversedpath].first=freq;
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][reversedpath].second.emplace(metaPath);
                                }
                                else{
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][reversedpath].first=max(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][reversedpath].first);
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][reversedpath].second.emplace(metaPath);
                                }
                                swap(metaNodeA,metaNodeB);
                                swap(labelA,labelB);
                            }
                            else{
                                if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])].find(path)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])].end()){
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][path].first=freq;
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][path].second.emplace(metaPath);
                                }
                                else{
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][path].first=max(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][path].first);
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][metaNodeA],metaIDPaths[metaPathIndex][metaNodeB])][path].second.emplace(metaPath);
                                }                            
                            }
                            vector<int> pathCount(metaPathGraph->getNodeCount(),0);
                            int tempCount=0;
                            for(int index=0;index<metaPathGraph->getEdgeCount();index++){
                                int tempnodeA=metaPathGraph->getNodeA(index);
                                int tempnodeB=metaPathGraph->getNodeB(index);
                                if(tempnodeA==metaNodeA&&tempnodeB==metaNodeB){
                                    if(tempnodeA!=metaPathGraph->getNodeCount()-1) pathCount[tempnodeA+1]=pathCount[tempnodeA]+1;
                                    continue;
                                }
                                string tmpPath;
                                if(current.second[index]==-1||current.second[index]==0){
                                    tmpPath+=to_string(metaPathGraph->getNodeLabel(tempnodeA))+"-"+to_string(metaPathGraph->getNodeLabel(tempnodeB));
                                    if(tempnodeA!=0) pathCount[tempnodeA]=pathCount[tempnodeA-1]+1;
                                }
                                else{
                                    tmpPath+=to_string(pattern->getNodeLabel(pathCount[tempnodeA]));
                                    for(int value=0;value<=current.second[index];value++){
                                        tmpPath+="-"+to_string(pattern->getNodeLabel(tempnodeB+tempCount+value));
                                    }
                                    tempCount+=current.second[index];
                                    pathCount[tempnodeB]=tempCount+tempnodeB;
                                    
                                    if(metaIDPaths[metaPathIndex][tempnodeA]>metaIDPaths[metaPathIndex][tempnodeB]){
                                        stringstream tmpss(tmpPath);
                                        vector<int> tmplabels;
                                        string tmp_node_label_str;
                                        while(getline(tmpss,tmp_node_label_str,'-')){
                                            tmplabels.emplace_back(stoi(tmp_node_label_str));
                                        }
                                        string reversedpath;
                                        for(int k=tmplabels.size()-1;k>=0;k--){
                                            reversedpath+=to_string(tmplabels[k]);
                                            if(k!=0){
                                                reversedpath+="-";
                                            }
                                        }
                                        tmpPath=reversedpath;
                                        swap(tempnodeA,tempnodeB);
                                    }
                                }
                                if(pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tempnodeA],metaIDPaths[metaPathIndex][tempnodeB])].find(tmpPath)==pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tempnodeA],metaIDPaths[metaPathIndex][tempnodeB])].end()){
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tempnodeA],metaIDPaths[metaPathIndex][tempnodeB])][tmpPath].first=freq;
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tempnodeA],metaIDPaths[metaPathIndex][tempnodeB])][tmpPath].second.emplace(metaPath);
                                }
                                else{
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tempnodeA],metaIDPaths[metaPathIndex][tempnodeB])][tmpPath].first=max(freq,pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tempnodeA],metaIDPaths[metaPathIndex][tempnodeB])][tmpPath].first);
                                    pathTable[i][completeSketches[i]->getEdge(metaIDPaths[metaPathIndex][tempnodeA],metaIDPaths[metaPathIndex][tempnodeB])][tmpPath].second.emplace(metaPath);
                                }
                            }
                            nodeInstances.clear();
                        }
                        
                        current.second[index]=tmp->getNodeCount()-pattern->getNodeCount();
                        candidates.emplace(tmp,current.second);
                        current.second[index]=0;
                    }
                }
                
            }
        }
        auto newGraph=graph;
        for(int nodeIndex=0;nodeIndex<nodeSignatures.size();nodeIndex++){
            if(nodeSignatures[nodeIndex]==false){
                newGraph.deleteNode(nodeIndex,maxNodeLabel);//delete node
                totalprunodecount++;
                prunodecount++;
            }
            if(nodeSignatures[nodeIndex]==false){
                auto iter=nodeSignaturesWithPath[nodeIndex].begin();
                while(iter!=nodeSignaturesWithPath[nodeIndex].end()){//remove path from pathTable
                    if(iter->second.size()!=0){
                        for(auto path:iter->second){                            
                            stringstream ss(path);
                            vector<int> labels;
                            string node_label_str;
                            while(getline(ss,node_label_str,'-')){
                                labels.emplace_back(stoi(node_label_str));
                            }
                            //pseudoEdges[make_pair(labels[0],labels[labels.size()-1])][path]--;
                            if(pseudoEdges[make_pair(labels[0],labels[labels.size()-1])][path]<freqThreshold){
                                //pathTable[i][iter->first].erase(path);
                                pruedgecount++;
                            }
                        }
                    }
                    iter++;
                }
            }
        }
        if(prunodecount>maxprunodecount) maxprunodecount=prunodecount;
        if(pruedgecount!=0)
            newGraph.setShortestPaths_1hop();
        deletedGraphs.emplace_back(newGraph);
        ofstream of;
        of.open("node.txt",ios::app);
        of<<"[ node purning: "<<prunodecount<<" "<<"total node number: "<<graph.getnodeLabelCount(maxNodeLabel)<<"] , ";
        of.close();
    }
    ofstream of;
    of.open("node.txt",ios::app);
    of<<endl<<"node purning: "<<totalprunodecount<<endl;
    of<<"max node purning: "<<maxprunodecount<<endl;
    of<<"edge purning: "<<pruedgecount<<endl<<endl;
    of.close();
}


void Sketch::makePattern(){
    maxrow=0;
    deeptable=0;
    for(int i=0;i<completeSketches.size();i++){
        partialPatterns.clear();
        if(pathTable[i].size()!=completeSketches[i]->getEdgeCount()) continue;
        vector<pair<int,vector<pair<string,pair<int,set<string>>>>>> sortedPathTables;
        for(auto it=pathTable[i].begin();it!=pathTable[i].end();it++){
            deeptable=max(deeptable,(int)it->second.size());
            vector<pair<string,pair<int,set<string>>>> tmp(it->second.begin(),it->second.end());
            if(tmp.size()>1){
                sort(tmp.begin(),tmp.end(),tableCompare());
            }
            sortedPathTables.emplace_back(make_pair(it->first,tmp));
        }

        for(auto it=sortedPathTables.begin();it!=sortedPathTables.end();it++){
            for(auto it2=it->second.begin();it2!=it->second.end();it2++){
                cout<<it2->first<<" "<<it2->second.first<<" ";
                for(auto it3:it2->second.second){
                    cout<<it3<<" ";
                }
            }
            cout<<endl;
        }

        vector<int> isVisited(sortedPathTables.size(),-1);
        int row=0;
        while(!isEnd){
            bool belowRange=false;
            int col=0;
            for(auto sortedPathTable=sortedPathTables.begin();sortedPathTable!=sortedPathTables.end();sortedPathTable++){
                //sortedPathTable: (metaPathId,vector<pair<string,pair<int,set<string>>>>)
                //sortedPathTable->second[row]: (path,pair<freq,metaPathId set>)
                if(sortedPathTable->second.size()==0) break;
                if(row<sortedPathTable->second.size()){
                    belowRange=true;
                }
                else{
                    col++;
                    continue;
                }
                for(auto partialPattern=partialPatterns.begin();partialPattern!=partialPatterns.end();partialPattern++){
                    //partialPattern: (minFreq,pair<set<string>,vector<int>>)
                    cout<<"size:"<<partialPatterns.size()<<endl;
                    if(partialPattern->second.second[col]!=-1){
                        continue;
                    }
                    bool intersect=false;
                    for(auto Id:partialPattern->second.first){
                        if(sortedPathTable->second[row].second.second.find(Id)!=sortedPathTable->second[row].second.second.end()){//metaPathId has intersection with partialPattern or not
                            intersect=true;
                            break;
                        }
                    }
                    if(intersect){//merge
                        pair<int, pair<set<string>, vector<int>>> mergedPattern = *partialPattern;
                        const_cast<int&>(mergedPattern.first)=min(mergedPattern.first,sortedPathTable->second[row].second.first); //freq = min freq of the intersection
                        const_cast<vector<int>&>(mergedPattern.second.second)[col]=row; //visited[col] = row
                        set_union(mergedPattern.second.first.begin(), mergedPattern.second.first.end(),sortedPathTable->second[row].second.second.begin(), sortedPathTable->second[row].second.second.end(),inserter(const_cast<set<string>&>(mergedPattern.second.first), mergedPattern.second.first.begin())); //metaPathId set = union of metaPathId set of the intersection and partialPattern
                        //check new partialPattern can merge with previous partialPattern
                        MergePartialPattern(partialPatterns,mergedPattern,i,sortedPathTables);
                        if(!isCompleted(mergedPattern,i,sortedPathTables)){
                            partialPatterns.emplace(make_pair(mergedPattern.first, make_pair(mergedPattern.second.first, mergedPattern.second.second)));
                        }
                        if(isEnd){
                            break;
                        }
                    }
                }
                if(isEnd){
                    break;
                }
                vector<int> isVisited(sortedPathTables.size(),-1);
                isVisited[col]=row;
                partialPatterns.emplace(sortedPathTable->second[row].second.first,make_pair(sortedPathTable->second[row].second.second,isVisited));
                col++;
                cout<<sortedPathTable->second[row].first<<" "<<sortedPathTable->second[row].second.first<<endl;
                
            }
            if(!belowRange) break;
            row++;
        }
        maxrow=max(row,maxrow);
    }
}

void Sketch::MergePartialPattern(multiset<pair<int,pair<set<string>,vector<int>>>,cmp>& partialPatterns,pair<int,pair<set<string>,vector<int>>> mergedPattern,int i,vector<pair<int,vector<pair<string,pair<int,set<string>>>>>>& sortedPathTables){
    for(auto partialPattern=partialPatterns.begin();partialPattern!=partialPatterns.end();partialPattern++){
        if(isEnd) break;
        bool intersect=true;
        for(int col=0;col<mergedPattern.second.second.size();col++){
            if(mergedPattern.second.second[col]!=-1&&partialPattern->second.second[col]!=-1){
                intersect=false;
                break;
            }
        }
        set<string> intersection;
        set_intersection(partialPattern->second.first.begin(), partialPattern->second.first.end(),mergedPattern.second.first.begin(), mergedPattern.second.first.end(),inserter(intersection, intersection.begin()));
        if(intersection.size()==0){
            intersect=false;
        }
        if(intersect){
            pair<int, pair<set<string>, vector<int>>> pattern = *partialPattern;
            const_cast<int&>(pattern.first)=min(pattern.first,mergedPattern.first);
            for(int col=0;col<pattern.second.second.size();col++){
                if(pattern.second.second[col]==-1&&mergedPattern.second.second[col]!=-1){
                    pattern.second.second[col]=mergedPattern.second.second[col];
                }
            }
            set_union(pattern.second.first.begin(), pattern.second.first.end(),mergedPattern.second.first.begin(), mergedPattern.second.first.end(),inserter(const_cast<set<string>&>(pattern.second.first), pattern.second.first.begin()));
            MergePartialPattern(partialPatterns,pattern,i,sortedPathTables);
            if(!isCompleted(pattern,i,sortedPathTables)){
                partialPatterns.emplace(pattern);
            }
        }
        
    }
}

bool Sketch::isCompleted(pair<int,pair<set<string>,vector<int>>> mergedPattern,int i,vector<pair<int,vector<pair<string,pair<int,set<string>>>>>>& sortedPathTables){
    cout<<mergedPattern.first;
    for(auto it:mergedPattern.second.first){
        cout<<" "<<it;
    }
    cout<<endl;
    bool isCompleted=true;
    for(auto it:mergedPattern.second.second){
        if(it==-1) isCompleted=false;
        cout<<it<<" ";
    }
    cout<<endl;
    if(isCompleted){
        auto pattern=completeSketches[i]->DeepCopy();
        int count=0;
        for(int tableindex=0;tableindex<mergedPattern.second.second.size();tableindex++){
            
            if(mergedPattern.first<=lowerBound){
                isEnd=true;
                return true;
            }
            int nodeA=pattern->getEdgeNodesAndDirection()[count*3+tableindex*3+NODEA];
            int nodeB=pattern->getEdgeNodesAndDirection()[count*3+tableindex*3+NODEB];
            if(sortedPathTables[tableindex].second.size()<=mergedPattern.second.second[tableindex]) return false;
            string path=sortedPathTables[tableindex].second[mergedPattern.second.second[tableindex]].first;
            stringstream ss(path);
            vector<int> labels;
            string node_label_str;
            while(getline(ss,node_label_str,'-')){
                labels.emplace_back(stoi(node_label_str));
            }
            if(labels.size()==2){
                continue;
            }
            shared_ptr<HPListGraph<int, double>> tmp=make_shared<HPListGraph<int, double>>();
            for(int k=0;k<pattern->getNodeCount()+labels.size()-2;k++){
            //reconstruct path
                if(k<nodeB){
                    tmp->addNodeIndex(pattern->getNodeLabel(k));
                }
                else if(k==nodeB){
                    k--;
                    for(int j=1;j<labels.size()-1;j++){//remove the first and last node label
                        tmp->addNodeIndex(labels[j]);
                        k++;
                    }
                }
                else{
                    tmp->addNodeIndex(pattern->getNodeLabel(k-(labels.size()-2)));
                }
            }
            for(int k=0;k<pattern->getEdgeCount();k++){
                int a,b;
                a=pattern->getEdgeNodesAndDirection()[k*3+NODEA];
                b=pattern->getEdgeNodesAndDirection()[k*3+NODEB];
                if(a==nodeA&&b==nodeB){
                    tmp->addEdgeIndex(a,b,0,0);
                    for(int k=0;k<labels.size()-2;k++){
                        tmp->addEdgeIndex(b+k,b+k+1,0,0);
                    }
                }
                else{
                    a=a<nodeB?a:a+labels.size()-2;
                    b=b<nodeB?b:b+labels.size()-2;
                    tmp->addEdgeIndex(a,b,0,0);
                }
            }
            count+=tmp->getNodeCount()-pattern->getNodeCount();
            //cout<<tmp->toString();
            pattern=tmp->DeepCopy();
        }
        //cout<<pattern->toString();
        bool isIso=true;
        if(partialIso.find(pattern->toString())!=partialIso.end()) isIso=false;
        if(isIso){
            partialIso.insert(pattern->toString());
            DFSCode<int, double> tmpCode(deletedGraphs[i].getSortedFreqLabels(), make_shared<Graph>(deletedGraphs[i]), unordered_map<int, unordered_set<int>>(), pattern);
            if(int freq=tmpCode.frequency();freq>=freqThreshold){
                result.emplace(freq,pattern);
                if(result.size()==knums)
                lowerBound=result.top().first;
                if(result.size()>knums){
                    result.pop();
                    lowerBound=result.top().first;
                }
            }
        }
        return true;
    }
    return false;
}

void Sketch::printResult(){
    ofstream of;
    of.open("sketch.txt",ios::app);
    int i=0;
    while(!result.empty()){
        of<<++i<<":"<<endl;
        of<<result.top().second->toString();
        result.pop();
    }
    for(auto edge:randomedge){
        of<<"nodeA: "<<edge.first<<" nodeB: "<<edge.second<<endl;
    }
    of<<"maxrow: "<<maxrow<<" max table rows: "<<deeptable<<endl<<endl;
    of.close();
}