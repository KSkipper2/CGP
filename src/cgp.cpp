/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 21.11.2025
 */

#include <cstdint>
#include <iostream>
#include <vector>

#include "cgp.hpp"

using namespace std;


CGP::CGP(uint32_t columns, uint32_t rows, uint32_t levelsBack) : n_c(columns), n_r(rows), l(levelsBack) {}


bool convertInputs(const DatasetCharacteristics& dataset, vector<threshold>& attributeThresholds, ThresholdMode thresholdMode) {
    return true;
}

bool convertOutputs(const DatasetCharacteristics& dataset, EncodingMode encodingMode) {
    return true;
}

bool convertData(const DatasetCharacteristics& dataset, vector<threshold>& attributeThresholds) {
    return true;
}

bool CGP::init(const DatasetCharacteristics& dataset, ThresholdMode thresholdMode, EncodingMode inputEncoding, EncodingMode outputEncoding) {
    vector<threshold> attributeThresholds;
    if (!convertInputs(dataset, attributeThresholds, thresholdMode)) {
        return false;
    }
    n_i = dataset.attribs.size() - 1; // excluding output attribute

    if (!convertOutputs(dataset, outputEncoding)) {
        return false;
    }   

    if (!convertData(dataset, attributeThresholds)) {
        return false;
    }

    return true;
}

void CGP::run() {
    // initial population
    for (int i = 0; i < 1 + LAMBDA; i++) {
        genotype[i] = generateInitialGenotype();
    }

    selectFittest();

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



unsigned long CGP::generateInitialGenotype() {
    return 0;
}

unsigned long CGP::generateOffspring(const unsigned long parentGenotype) {
    return parentGenotype;
}

bool CGP::selectFittest() {
    return false;
}