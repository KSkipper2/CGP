/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 21.11.2025
 */

#include "cgp.hpp"

using namespace std;


CGP::CGP() {
    for (int i = 0; i < 1 + LAMBDA; i++) {
        genotype[i] = generateInitialGenotype();
    }

    selectFittest();
}

void CGP::run() {
    // 1 + λ evolutionary algorithm
    long generation = 0;
    bool solutionFound = false;

    while (!solutionFound && generation < MAX_GENERATIONS) {
        for (int i = 0; i < LAMBDA; i++) {
            genotype[i + 1] = generateOffspring(genotype[0]);
        }

        solutionFound = selectFittest();

        generation++;
    }
}

unsigned long CGP::getResult() {
    return genotype[0];
}