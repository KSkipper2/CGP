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
    if (thresholdMode == AUTO) {
        // TODO implement, analyze distribution of each attribute and decide between QUANTIZATION and QUANTILES
        cout << "ERROR: AUTO threshold mode is not implemented yet" << endl;
        return false;
    } else if (thresholdMode == QUANTIZATION) {
        for (int i; i < dataset.attribs.size() - 1; i++) { // excluding output attribute
            Attribute attrib = dataset.attribs[i];
            threshold thresh;

            if (attrib.type == NUMERIC || attrib.type == REAL) {
                int threshCnt = (1 << MAX_BITS_PER_INPUT) - 1;
                double step = (attrib.maxValue - attrib.minValue) / (threshCnt + 1);

                for (int t = 1; t <= threshCnt; t++) {
                    thresh.values.push_back(attrib.minValue + t * step);
                }
                attributeThresholds.push_back(thresh);
            } else if (attrib.type == INTEGER) {
                int valCnt = static_cast<int>(attrib.maxValue - attrib.minValue + 1);
                int threshCnt = (1 << MAX_BITS_PER_INPUT) - 1;
                while (threshCnt > 0 && threshCnt < valCnt) {
                    threshCnt >> 1;
                }

                if (threshCnt == 0) {
                    // attribute has only one value
                    attributeThresholds.push_back(thresh);
                    continue;
                }

                double step = (attrib.maxValue - attrib.minValue) / (threshCnt + 1);

                for (int t = 1; t <= threshCnt; t++) {
                    thresh.values.push_back(attrib.minValue + t * step);
                }
                attributeThresholds.push_back(thresh);
            } else {
                // NOMINAL
                // no thresholds needed
                continue;
            }
        }
    } else {
        // QUANTILES
        // TODO implement
        cout << "ERROR: QUANTILES threshold mode is not implemented yet" << endl;
        return false;
    }

    return true;
}

bool convertOutputs(const DatasetCharacteristics& dataset, EncodingMode encodingMode) {
    Attribute output = dataset.attribs.back();

    switch (output.type) {
        case NOMINAL: {
            int valueCnt = output.nominalValues.size(); // NOTE: it is not necesary to check if valueCnt == 0, already checked during dataset parsing 
            int bitsNeeded = 0;

            if (encodingMode == ONE_HOT) {
                if (valueCnt > MAX_BITS_PER_INPUT) {
                    cout << "ERROR: Number of nominal output values (" << valueCnt << ") exceeds maximum number of bits per input for ONE_HOT encoding (" << MAX_BITS_PER_INPUT << ")" << endl;
                    return false;
                }
                bitsNeeded = valueCnt;
            } else {
                while ((1 << bitsNeeded) < valueCnt) {
                    bitsNeeded++;
                }
                if (bitsNeeded > MAX_BITS_PER_INPUT) {
                    cout << "ERROR: Number of nominal output values (" << valueCnt << ") exceeds maximum number of bits per input for selected encoding (" << MAX_BITS_PER_INPUT << ")" << endl;
                    return false;
                }
            }

            break;
        }
        // TODO implement other output attribute types
        default:
            cout << "ERROR: Output conversion for this attribute type is not implemented yet" << endl;
            return false;
    }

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