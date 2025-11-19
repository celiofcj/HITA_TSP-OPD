//
// Created by celio on 27/10/2025.
//

#include "TSPOPD.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <process.h>
#include <vector>

#include "Define.h"
#include "LazyPropagationSegmentTree.h"
#include "Searcher.h"

void readData(char nameTable[], int &nodesNumber, int &deliveriesNumber)
{
    capacity = 10;
    char name[200] = "../Instances/";
    strcat(name,nameTable);

    FILE *arq;
    arq = fopen(name,"r");

    if (arq == NULL)
    {
        printf("\nERROR: File (%s) not found!\n",name);
        getchar();
        exit(1);
    }

    char line[256];
    int nodesSize = 0, deliveriesSize = 0;

    fgets(line, sizeof(line), arq);
    sscanf(line,"%d %d",&nodesSize, &deliveriesSize);

    nodesNumber = nodesSize;
    deliveriesNumber = deliveriesSize;

    dist.clear();
    dist.resize(nodesSize, std::vector<int>(nodesSize));

    for (int i = 0; i < nodesSize; i++)
    {
        fgets(line, sizeof(line), arq);
        char *p = line;
        int temp = -1;
        int j = 0;
        while (sscanf(p, "%d", &temp) == 1) {
            if (j == nodesSize) break;
            dist[i][j] = temp;
            j++;

            while (*p && *p != ' ') p++;
            p++;
        }
    }

    int idGen = -1;

    TDelivery deliveryTemp;
    for (int i = 0; i < deliveriesSize; i++)
    {
        fgets(line, sizeof(line), arq);
        sscanf(line, "%d %d %d", &deliveryTemp.origin, &deliveryTemp.destination, &deliveryTemp.value);
        deliveryTemp.included = false;
        deliveryTemp.id = ++idGen;
        deliveries.push_back(deliveryTemp);
    }

    fclose(arq);
}

void tspNearestNeighbour(int tour[]){
    const int n = dist.size();

    for(int i=1;i<n;++i) {
        int nearest=i;
        int cost_ins = dist[tour[i-1]][tour[i]];

        for(int j=i+1;j<n;++j) {
            if(dist[tour[i-1]][tour[j]]<cost_ins){
                cost_ins=dist[tour[i-1]][tour[j]];
                nearest = j;
            }
        }
        std::swap(tour[i], tour[nearest]);
    }
}

void tspNearestNeighbourRandomized(int tour[], float randomProbability){
    const int n = dist.size();

    static std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> prob(0.0, 1.0);

    for(int i = 1; i < n; ++i) {
        int nearest=i;
        int cost_ins = dist[tour[i-1]][tour[i]];

        for(int j=i+1;j<n;++j) {
            if(prob(rng) < randomProbability || dist[tour[i-1]][tour[j]]<cost_ins){
                cost_ins=dist[tour[i-1]][tour[j]];
                nearest = j;
            }
        }
        std::swap(tour[i], tour[nearest]);
    }
}

bool sortByIncreasingValue(const TDelivery &lhs, const TDelivery &rhs) { return lhs.value > rhs.value; }

bool withinCapacity(int origin, int destination, int nodesQtd, LazyPropagationSegmentTree &segment_tree) {
    if (destination == 0)
    {
        destination = nodesQtd;
    }

    return segment_tree.query(origin, destination - 1) < capacity;
}

void updateWeight(int origin, int destination, int nodesQtd, int addend, LazyPropagationSegmentTree &segment_tree) {
    if (destination == 0)
    {
        destination = nodesQtd;
    }

    segment_tree.update(origin, destination - 1, addend);
}

int cost(std::vector<int> &nodes, int nodesSize, std::vector<bool> &dl, int deliveriesSize) {
    int value = 0;
    for (int i=0 ; i < nodesSize; i++)
    {
        value += dist[nodes[i%nodesSize]][nodes[(i+1)%nodesSize]];
    }

    for (int i=0; i < deliveriesSize; i++)
    {
        if (dl[i]) {
            value -= deliveries[i].value;
        }
    }

    return value;
}

void ObtainSolution(Solution &out, int nodesSize, int deliveriesSize, int tour[], TDelivery deliveriesResult[], std::vector<int> &nodesSolution, std::vector<bool> &deliveriesSolution) {
    for (int i = 0; i < nodesSize; i++) {
        nodesSolution[i] = tour[i];
    }

    for (int i = 0; i < deliveriesSize; i++) {
        TDelivery delivery = deliveriesResult[i];
        deliveriesSolution[delivery.id] = delivery.included;
    }

    int solutionValue = cost(nodesSolution, nodesSize, deliveriesSolution, deliveriesSize);

    out = {solutionValue, nodesSolution, deliveriesSolution};
}

Searcher GetSearcher(const int route[], long nodesSize) {
    std::vector<int> nodeSols = std::vector<int>(nodesSize);
    for (int i = 0; i < nodesSize; i++)
    {
        nodeSols[i] = route[i];
    }

    return {nodesSize, nodeSols};
}

void SelectDeliveries(int route[], long routeLength, std::vector<TDelivery> &dy) {
    LazyPropagationSegmentTree segment_tree = LazyPropagationSegmentTree(routeLength + 1);
    for (int i = 0; i < dy.size(); i++)
    {
        TDelivery delivery = dy[i];

        // printf("Delivery %ld: id: %d - pos: %d - value: %d - origin: %d - destination: %d\n", i-routeLength, s.vec[i].sol, s.vec[i].sol, delivery.value, delivery.origin, delivery.destination);

        Searcher searcher = GetSearcher(route, routeLength);

        int origin = searcher.search(delivery.origin);
        int destination = searcher.search(delivery.destination);

        // printf("I: %d, Origin: %d, Destination: %d\n", i, origin, destination);

        if ((origin < destination || (destination == 0 && origin <= routeLength - 1)) && withinCapacity(origin, destination, routeLength, segment_tree))
        {
            updateWeight(origin, destination, routeLength, 1, segment_tree);
            dy[i].included = true;
        }
    }

}

void greedyDeliveries(int route[], int routeLength, TDelivery out[]) {
    std::vector<TDelivery> dy(deliveries);
    std::ranges::sort(dy, sortByIncreasingValue);

    SelectDeliveries(route, routeLength, dy);
    std::copy(dy.begin(), dy.end(), out);
}

void greedyRandomizedDeliveries(int route[], int routeLength, TDelivery out[], float randomProbability) {
    float random = randomProbability;
    std::vector<TDelivery> dy(deliveries);

    std::ranges::sort(dy, sortByIncreasingValue);

    static std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    std::uniform_int_distribution<size_t> randIndex(0, dy.size() - 1);

    const double swapRate = randomProbability;

    for (size_t i = 1; i < dy.size(); ++i) {
        if (prob(rng) < swapRate) {
            size_t j = randIndex(rng);
            std::swap(dy[i], dy[j]);
        }
    }

    SelectDeliveries(route, routeLength, dy);

    std::copy(dy.begin(), dy.end(), out);

}

void solve1(Solution &out) {
    int nodesSize = dist.size(), deliveriesSize = deliveries.size();

    int tour[nodesSize];
    for (int i = 0; i < nodesSize; i++)
        tour[i] = i;

    TDelivery deliveriesResult[deliveriesSize];
    tspNearestNeighbour(tour);
    greedyDeliveries(tour, nodesSize, deliveriesResult);

    std::vector<int> nodesSolution(nodesSize);
    std::vector<bool> deliveriesSolution(deliveriesSize, false);

    ObtainSolution(out, nodesSize, deliveriesSize, tour, deliveriesResult, nodesSolution, deliveriesSolution);
}

void tspRandomNeighbour(int route[]) {
    int nodesSize = dist.size();

    for (int i = 0; i < nodesSize; i++) {
        route[i] = i;
    }

    std::mt19937 rng(std::random_device{}());

    std::shuffle(route + 1, route + nodesSize, rng);
}

void randomDeliveries(int route[], int routeLenght, TDelivery out[]) {
    std::vector<TDelivery> dy(deliveries);

    int deliveriesSize = deliveries.size();

    int deliveriesPriorityOrder[deliveriesSize];

    for (int i = 0; i < deliveriesSize; i++) {
        deliveriesPriorityOrder[i] = i;
    }

    std::mt19937 rng(std::random_device{}());

    std::shuffle(deliveriesPriorityOrder, deliveriesPriorityOrder + deliveriesSize, rng);

    SelectDeliveries(route, routeLenght, dy);
    std::copy(dy.begin(), dy.end(), out);
}

void solve2(Solution &out) {
    int nodesSize = dist.size(), deliveriesSize = deliveries.size();

    int tour[nodesSize];
    for (int i = 0; i < nodesSize; i++)
        tour[i] = i;

    TDelivery deliveriesResult[deliveriesSize];

    tspRandomNeighbour(tour);
    randomDeliveries(tour, nodesSize, deliveriesResult);

    std::vector<int> nodesSolution(nodesSize);
    std::vector<bool> deliveriesSolution(deliveriesSize, false);

    ObtainSolution(out, nodesSize, deliveriesSize, tour, deliveriesResult, nodesSolution, deliveriesSolution);
}

void solve3(Solution &out, float randomProbability) {
    int nodesSize = dist.size(), deliveriesSize = deliveries.size();

    int tour[nodesSize];
    for (int i = 0; i < nodesSize; i++)
        tour[i] = i;

    TDelivery deliveriesResult[deliveriesSize];

    tspNearestNeighbourRandomized(tour, randomProbability);
    greedyRandomizedDeliveries(tour, nodesSize, deliveriesResult, randomProbability);

    std::vector<int> nodesSolution(nodesSize);
    std::vector<bool> deliveriesSolution(deliveriesSize, false);

    ObtainSolution(out, nodesSize, deliveriesSize, tour, deliveriesResult, nodesSolution, deliveriesSolution);
}

void solve(Solution &out, int method, float randomProbability) {
    switch (method) {
        case 1:
            solve1(out);
            break;
        case 2:
            solve2(out);
            break;
        case 3:
            solve3(out, randomProbability);
            break;
    }
}


void freeMemoryProblem() {
    dist.clear();
    deliveries.clear();
}
