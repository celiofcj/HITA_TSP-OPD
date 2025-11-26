//
// Created by celio on 27/10/2025.
//

#include "TSPOPD.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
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

int cost(std::vector<int> &nodes, int nodesSize, std::vector<bool> &dl, int deliveriesSize, int &routeCost, int &deliveriesCost) {
    routeCost = 0;
    deliveriesCost = 0;
    for (int i=0 ; i < nodesSize; i++)
    {
        routeCost += dist[nodes[i%nodesSize]][nodes[(i+1)%nodesSize]];
    }

    for (int i=0; i < deliveriesSize; i++)
    {
        if (dl[i]) {
            deliveriesCost += deliveries[i].value;
        }
    }

    return routeCost - deliveriesCost;
}

void ObtainSolution(Solution &out, int nodesSize, int deliveriesSize, int tour[], TDelivery deliveriesResult[], std::vector<int> &nodesSolution, std::vector<bool> &deliveriesSolution) {
    for (int i = 0; i < nodesSize; i++) {
        nodesSolution[i] = tour[i];
    }

    for (int i = 0; i < deliveriesSize; i++) {
        TDelivery delivery = deliveriesResult[i];
        deliveriesSolution[delivery.id] = delivery.included;
    }

    int routeCost = 0;
    int deliveriesCost = 0;

    int solutionValue = cost(nodesSolution, nodesSize, deliveriesSolution, deliveriesSize, routeCost, deliveriesCost);

    out = {solutionValue, routeCost, deliveriesCost, nodesSolution, deliveriesSolution};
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

bool VerifyDeliveryConstrainsRaw(int routeLength, std::vector<int> &del, LazyPropagationSegmentTree &segment_tree, Searcher &searcher, int &it) {
    TDelivery delivery = deliveries[del[it]];

    // printf("Delivery %ld: id: %d - pos: %d - value: %d - origin: %d - destination: %d\n", i-nodesSize, s.vec[i].sol, s.vec[i].sol, delivery.value, delivery.origin, delivery.destination);

    int origin = searcher.search(delivery.origin);
    int destination = searcher.search(delivery.destination);

    // printf("I: %d, Origin: %d, Destination: %d\n", i, origin, destination);

    if ((origin < destination || (destination == 0 && origin <= routeLength - 1)) && withinCapacity(origin, destination, routeLength, segment_tree))
    {
        updateWeight(origin, destination, routeLength, 1, segment_tree);
        return true;

    }

    return false;
}

int EvaluateDeliveries(Solution &s, long routeLength, std::vector<int> del) {
    LazyPropagationSegmentTree segment_tree = LazyPropagationSegmentTree(routeLength + 1);

    int array[s.nodes.size()];

    for (int i = 0; i < s.nodes.size(); i++) {
        array[i] = s.nodes[i];
    }

    Searcher searcher = GetSearcher(array, routeLength);

    int sum = 0;
    for (int i = 0; i < del.size(); i++)
    {
        if (VerifyDeliveryConstrainsRaw(routeLength, del, segment_tree, searcher, i)) {
            sum += deliveries[del[i]].value;
        }
    }

    return sum;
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

void SwitchNodes(Solution &s, const int &i, const int &j) {
    int aux = s.nodes[i];

    s.nodes[i] = s.nodes[j];
    s.nodes[j] = aux;
}

void SelectDeliveries(Solution &s, const std::vector<int> &sortedDeliveryIDs) {
    int routeLength = s.nodes.size();

    // 1. Reseta o estado das entregas na solução
    std::fill(s.deliveries.begin(), s.deliveries.end(), false);
    s.deliveriesValue = 0;

    // 2. Inicializa as estruturas auxiliares para verificação
    LazyPropagationSegmentTree segment_tree(routeLength + 1);

    // O Searcher deve ser criado com base na rota ATUAL (s.nodes)
    // Nota: s.nodes.data() retorna o ponteiro para o array interno do vector
    Searcher searcher = GetSearcher(s.nodes.data(), routeLength);

    // 3. Itera sobre as entregas ordenadas por valor (Greedy)
    for (int id : sortedDeliveryIDs) {
        const TDelivery &d = deliveries[id];

        int origin = searcher.search(d.origin);
        int destination = searcher.search(d.destination);

        // Verifica a restrição de ordem (considerando o ciclo do TSP)
        // A lógica (destination == 0) trata o caso de retorno ao depósito
        bool respectsOrder = (origin < destination || (destination == 0 && origin <= routeLength - 1));

        if (respectsOrder) {
            // Verifica a restrição de capacidade usando a Segment Tree
            if (withinCapacity(origin, destination, routeLength, segment_tree)) {

                // Se viável: Atualiza a carga na árvore
                updateWeight(origin, destination, routeLength, 1, segment_tree);

                // Marca a entrega como aceita na solução e atualiza o valor
                s.deliveries[id] = true;
                s.deliveriesValue += d.value;
            }
        }
    }
}

void LS1(Solution &s, std::vector<int> &sortedDeliveriesByValue) // NodeExchange
{
    int bestI = -1, bestJ = -1;
    double bestFoOptD = 0, bestFoOptR = 0, bestFoOpt = 0;

    int routeLength = dist.size();

    for (int i = 1; i < routeLength - 1; i++)
    {
        for (int j = i + 2; j < routeLength; j++)
        {
            if (j != routeLength - 1) //no exchange edge of the tour
            {
                int vi = s.nodes[i];
                int viP = s.nodes[i+1];
                int viM = s.nodes[i-1];

                int vj = s.nodes[j];
                int vjM = s.nodes[j-1];
                int vjP = 0;
                if (j < routeLength - 1)
                    vjP = s.nodes[j+1];
                else
                    vjP = s.nodes[0];

                double foOptR = - dist[viM][vi]
                                - dist[vi][viP]
                                - dist[vjM][vj]
                                - dist[vj][vjP]
                                + dist[viM][vj]
                                + dist[vj][viP]
                                + dist[vjM][vi]
                                + dist[vi][vjP];

                SwitchNodes(s, i, j);

                double foOptD = s.deliveriesValue - EvaluateDeliveries(s, routeLength, sortedDeliveriesByValue);

                SwitchNodes(s, i, j);

                double foOpt = foOptR + foOptD;

                if (foOpt < bestFoOpt) {
                    bestFoOpt = foOpt;
                    bestFoOptR = foOptR;
                    bestFoOptD = foOptD;
                    bestI = i;
                    bestJ = j;
                }
            }
        }
    }

    double ofv = s.value + bestFoOpt;

    if (bestI != -1 && bestJ != -1 && ofv < s.value)
    {
        SwitchNodes(s, bestI, bestJ);

        SelectDeliveries(s, sortedDeliveriesByValue);

        s.value = ofv;
        s.routeValue += bestFoOptR;
        s.deliveriesValue -= bestFoOptD;

        if (s.deliveriesValue < 1473) {
            printf("");
        }

        // sanityCheck(s);
    }
}


// Solution InsertNode(Solution s, int n, int i, int j) {
//     TVecSol aux;
//
//     aux.sol = s.vec[i].sol;
//     aux.rk = s.vec[i].rk;
//
//     s.vec.insert(s.vec.begin() + (j + 1) % n, aux);
//
//     if (i < (j+1) % n)
//         s.vec.erase(s.vec.begin()+i);
//     else
//         s.vec.erase(s.vec.begin()+(i+1));
//
//     return Solution(s);
// }
//
// void LS2(Solution &s, std::vector<int> &sortedDeliveriesByValue) // NodeInsertion
// {
//     int bestI = -1, bestJ = -1;
//     double bestFoOptD = 0, bestFoOptR = 0, bestFoOpt = 0;
//
//     int routeLength = dist.size();
//
//     for (int i = 1; i < routeLength; i++)
//     {
//         for (int j = (i + 1) % routeLength; j != (i + 1) % routeLength - 1 && j != i; j = (j + 1) % routeLength)
//         {
//             if (j == 0) {
//                 continue;
//             }
//
//             int vi  = s.nodes[i];
//             int viP = s.nodes[(i+1)%routeLength];
//             int viM = 0;
//             if (i == 0)
//                 viM = s.nodes[routeLength-1];
//             else
//                 viM = s.nodes[i-1];
//
//             int vp  = s.nodes[j%routeLength];
//             int vq = s.nodes[(j+1)%routeLength];
//
//             double foOptR = - dist[vp][vq]
//                     - dist[viM][vi]
//                     - dist[vi][viP]
//                     + dist[vp][vi]
//                     + dist[vi][vq]
//                     + dist[viM][viP];
//
//             Solution newSol = InsertNode(s, routeLength, i, j);
//
//             double foOptD = s.deliveriesValue - EvaluateDeliveries(newSol, routeLength, sortedDeliveriesByValue);
//
//             double foOpt = foOptR + foOptD;
//
//             if (foOpt < bestFoOpt) {
//                 bestFoOpt = foOpt;
//                 bestFoOptR = foOptR;
//                 bestFoOptD = foOptD;
//                 bestI = i;
//                 bestJ = j;
//             }
//         }
//     }
//
//     double ofv = s.ofv + bestFoOpt;
//
//     if (bestI != -1 && bestJ != -1 && ofv < s.ofv)
//     {
//         Solution sol = InsertNode(s, routeLength, bestI, bestJ);
//
//         int deliveriesSize = deliveries.size();
//         for (int i = 0; i < deliveriesSize; i++)
//         {
//             sol.vec[i + routeLength].sol = sortedDeliveriesByValue[i];
//         }
//
//         sol.ofv = ofv;
//         sol.ofvR += bestFoOptR;
//         sol.ofvD -= bestFoOptD;
//
//         // sanityCheck(s);
//     }
// }

std::vector<int> ObtainSortedDeliveries() {
    int deliverySize = deliveries.size();
    std::vector<int> indices(deliverySize);

    for (int i = 0; i < deliverySize; i++) {
        indices[i] = i;
    }

    std::sort(indices.begin(), indices.end(), [](int a, int b) {
        return deliveries[a].value > deliveries[b].value;
    });

    return indices;
}

void LocalSearch(Solution &s)
{

    int nLS = 2;
    // ***** we use a Random Variable Neighborhood Descent (RVND) as local search ****

    std::vector<int> sortedDeliveriesByValue = ObtainSortedDeliveries();

    int k = 1;
    std::vector <int> NSL;
    std::vector <int> NSLAux;

    for (int i=1; i<=nLS; i++)
    {
        NSL.push_back(i);
        NSLAux.push_back(i);
    }

    while (!NSL.empty())
    {
        // current objective function
        double foCurrent = s.value;

        // randomly choose a neighborhood
        int pos = rand() % NSL.size();
        k = NSL[pos];

        switch (k)
        {
            case 1:
                LS1(s, sortedDeliveriesByValue);
                break;
                //
            case 2:
                // LS2(s, n, sortedDeliveriesByValue);
                // break;
            default:
                break;
        }

        if (s.value < foCurrent)
        {
            // refresh NSL
            NSL.clear();
            NSL = NSLAux;
        }
        else
        {
            // Remove N(n) from NSL
            NSL.erase(NSL.begin()+pos);
        }
    } //end while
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

    LocalSearch(out);
}


void freeMemoryProblem() {
    dist.clear();
    deliveries.clear();
}
