#include "TSPOPD.h"
#include "Main.h"
#include "Output.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

#include "Define.h"

#define INFINITYL 999999999

int main() {
    FILE *arqProblems = fopen("C:\\Users\\celio\\CLionProjects\\HITA_TSP-OPD\\Program\\testScenario.csv", "r");
    if (!arqProblems) {
        std::cerr << "ERROR: File testScenario.csv not found\n";
        return 1;
    }

    char buffer[256];
    if (!fgets(buffer, sizeof(buffer), arqProblems)) {
        std::cerr << "ERROR: Empty or unreadable file\n";
        fclose(arqProblems);
        return 1;
    }

    Solution bestSolution = {INFINITYL, std::vector<int>(), std::vector<bool>()};

    while (!feof(arqProblems)) {
        char nameTable[100];

        int prob = 0;
        if (fscanf(arqProblems, "%99s %d %d %d %d", nameTable, &debug, &method, &maxRuns, &prob) != 5)
            break;

        instance = nameTable;
        float randomProbability = static_cast<float>(prob) / 100;

        int nodesNumber = 0, deliveriesNumber = 0;
        readData(nameTable, nodesNumber, deliveriesNumber);

        double best = INFINITY;
        double average = 0.0;
        double timeBest = 0.0, timeTotal = 0.0, timeAverage = 0.0;

        std::cout << "\n\nInstance: " << instance << "\nRun: ";

        using clock = std::chrono::high_resolution_clock;

        for (int j = 0; j < maxRuns; j++) {
            auto start = clock::now();

            Solution temp;
            solve(temp, method, randomProbability);
            // std::this_thread::sleep_for(std::chrono::milliseconds(5));


            auto end = clock::now();
            double elapsed = std::chrono::duration<double>(end - start).count();

            timeTotal += elapsed;

            if (temp.value < best) {
                bestSolution = temp;
                best = temp.value;
                timeBest = elapsed;
            }

            average += temp.value;
        }

        average /= maxRuns;
        timeBest /= maxRuns;
        timeAverage /= maxRuns;

        if (!debug)
            WriteSolution(bestSolution, method, nodesNumber, deliveriesNumber, timeBest, timeTotal, timeAverage, instance.c_str());
        else
            WriteSolutionScreen(bestSolution, method, nodesNumber, deliveriesNumber, timeBest, timeTotal, timeAverage, instance.c_str());

        freeMemoryProblem();
    }

    fclose(arqProblems);
    return 0;
}
