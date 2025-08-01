#include "DijkstraEngine.h"
#include <algorithm>
#include <iostream>
using namespace std;

const double DijkstraEngine::INFINITE_DISTANCE = numeric_limits<double>::max();

DijkstraEngine::DijkstraEngine(shared_ptr<DenseRoutesMap> routesMap, int distanceThreshold)
    : routesMap(routesMap), distanceThreshold(distanceThreshold),unsettledNodes(ShortestDistanceComparator(this)) {}

void DijkstraEngine::init(int start) {
    settledNodes.clear();
    shortestDistances.clear();

    setShortestDistance(start, 0);
    unsettledNodes.emplace(start);
}




void DijkstraEngine::execute(int start, int destination) {
    init(start);

    while (!unsettledNodes.empty()) {
        int u = *(unsettledNodes.begin());
        unsettledNodes.erase(unsettledNodes.begin());

        if (u == destination) break;

        settledNodes.emplace(u);
        relaxNeighbors(u);
    }
}

void DijkstraEngine::relaxNeighbors(int u) {
    for (int v : routesMap->getDestinations(u)) {

        double shortDist = getShortestDistance(u) + routesMap->getDistance(u, v);

        if (shortDist <= distanceThreshold && shortDist < getShortestDistance(v)) {
            setShortestDistance(v, shortDist);
        }
    }
}

bool DijkstraEngine::isSettled(int v) const {
    return settledNodes.find(v) != settledNodes.end();
}

double DijkstraEngine::getShortestDistance(int node) const {
    auto it=shortestDistances.find(node);
    return (it == shortestDistances.end()) ? INFINITE_DISTANCE : it->second;
}

void DijkstraEngine::setShortestDistance(int node, double distance) {
    unsettledNodes.erase(node);
    shortestDistances[node] = distance;
    unsettledNodes.emplace(node);
}