//
// Created by celio on 27/10/2025.
//

#ifndef HITA_TSP_OPD_OUTPUT_H
#define HITA_TSP_OPD_OUTPUT_H
#include <cstdio>
#include <process.h>

#include "TSPOPD.h"

inline void WriteSolutionScreen(
    const Solution& s,
    int method,
    int nodesNumber,
    int deliveriesNumber,
    double timeBest,
    double timeTotal,
    double timeAverage,
    const char* instance
) {
    printf("\n\nInstance: %s", instance);
    printf("\nMethod: %d", method);
    printf("\nSolution (tour): ");

    for (int i = 0; i < nodesNumber; i++) {
        printf("%d ", s.nodes[i]);
    }

    printf("\nDeliveries: ");
    for (int i = 0; i < deliveriesNumber; i++) {
        printf("%d ", static_cast<int>(s.deliveries[i]));
    }

    printf("\nObjective value: %.0f", static_cast<double>(s.value));
    printf("\nBest run time: %.3f s", timeBest);
    printf("\nAverage total time: %.3f s", timeAverage);
    printf("\nTotal time: %.3f s\n", timeTotal);
}


inline void WriteSolution(
    const Solution& s,
    int method,
    int nodesNumber,
    int deliveriesNumber,
    double timeBest,
    double timeTotal,
    double timeAverage,
    const char* instance
) {
    FILE* arq = fopen("../Results/Solutions.txt", "a");
    if (!arq) {
        fprintf(stderr, "ERROR: Could not open ../Results/Solutions.txt for writing.\n");
        exit(1);
    }

    fprintf(arq, "\n\nInstance: %s", instance);
    fprintf(arq, "\nMethod: %d", method);
    fprintf(arq, "\nTour: ");
    for (int i = 0; i < nodesNumber; i++)
        fprintf(arq, "%d ", s.nodes[i]);

    fprintf(arq, "\nDeliveries: ");
    for (int i = 0; i < deliveriesNumber; i++)
        fprintf(arq, "%d ", static_cast<int>(s.deliveries[i]));

    fprintf(arq, "\nObjective value: %.0f", static_cast<double>(s.value));
    fprintf(arq, "\nBest run time: %.3f s", timeBest);
    fprintf(arq, "\nAverage total time: %.3f s", timeAverage);
    fprintf(arq, "\nTotal time: %.3f s\n", timeTotal);

    fclose(arq);
}

#endif //HITA_TSP_OPD_OUTPUT_H