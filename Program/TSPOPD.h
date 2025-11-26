//
// Created by celio on 27/10/2025.
//

#ifndef HITA_TSP_OPD_TSPOPD_H
#define HITA_TSP_OPD_TSPOPD_H
#include <vector>

struct TDelivery {
    int id;
    int origin;
    int destination;
    int value;
    bool included;
};

struct Solution {
    long value;
    long routeValue;
    long deliveriesValue;
    std::vector<int> nodes;
    std::vector<bool> deliveries;
};

static std::vector <std::vector <int> > dist;
inline std::vector<TDelivery> deliveries;
inline int capacity;

void readData(char nameTable[], int &nodesNumber, int &deliveriesNumber);

void solve(Solution &out, int method, float randomProbability);

void freeMemoryProblem();

#endif //HITA_TSP_OPD_TSPOPD_H