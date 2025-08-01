#pragma once

#include <unordered_map>
#include <set>
#include <unordered_set>
#include <limits>
#include <memory>
#include "DenseRoutesMap.h"
using namespace std;


class DijkstraEngine {
public:
    static const double INFINITE_DISTANCE;

    DijkstraEngine(shared_ptr<DenseRoutesMap> map, int distanceThreshold);

    void execute(int start, int destination);
    double getShortestDistance(int node) const;

    struct ShortestDistanceComparator {
        const DijkstraEngine* engine;
        
        explicit ShortestDistanceComparator(const DijkstraEngine* e) : engine(e) {}
        
        bool operator()(int left, int right) const {
            // note that this trick doesn't work for huge distances
            double result = engine->getShortestDistance(left) - engine->getShortestDistance(right);
            return (result == 0) ? left > right : result > 0;
        }
    };

private:
    void init(int start);
    void relaxNeighbors(int u);

    bool isSettled(int v) const;
    void setShortestDistance(int node, double distance);

    shared_ptr<DenseRoutesMap> routesMap;
    set<int,ShortestDistanceComparator> unsettledNodes;
    unordered_set<int> settledNodes;
    unordered_map<int, double> shortestDistances;
    int distanceThreshold;
};