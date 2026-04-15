/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 13.03.2025
 */

#include <cstdint>
#include <iostream>
#include <string>

#include "runSettings.hpp"
#include "constants.hpp"

using namespace std;


bool RunSettings::setSeed(uint32_t seed) {
    this->seed = seed;
    return true;
}

bool RunSettings::setThreadCnt(uint32_t cnt) {
    if (cnt < 1 || cnt > MAX_THREAD_CNT) {
        cerr << "ERROR: Thread count must be between 1 and " << MAX_THREAD_CNT << endl;
        return false;
    }

    threadCnt = cnt;
    return true;
}

bool RunSettings::setExperimentFileName(const string& name) {
    if (name.empty()) {
        cerr << "ERROR: Experiment result file name cannot be empty" << endl;
        return false;
    }

    experimentResultFileName = name;
    return true;
}

bool RunSettings::setCGPBitwidth(uint32_t bitwidth) {
    if (bitwidth < 1 || bitwidth > MAX_CGP_BITWIDTH) {
        cerr << "ERROR: CGP bitwidth must be between 1 and " << MAX_CGP_BITWIDTH << endl;
        return false;
    }

    cgpBitwidth = bitwidth;
    return true;
}

bool RunSettings::setTrainingDataRatio(uint32_t ratio) {
    if (ratio < 1 || ratio > 99) {
        cerr << "ERROR: Training data ratio must be between 1 and 99" << endl;
        return false;
    }

    trainingDataRatio = ratio;
    return true;
}

bool RunSettings::setMaxBitsPerInput(uint32_t bits) {
    if (bits < 1 || bits > MAX_MAX_BITS_PER_INPUT) {
        cerr << "ERROR: Max bits per input must be between 1 and " << MAX_MAX_BITS_PER_INPUT << endl;
        return false;
    }

    maxBitsPerInput = bits;
    return true;
}

bool RunSettings::setMaxBitsPerOutput(uint32_t bits) {
    if (bits < 1 || bits > MAX_MAX_BITS_PER_OUTPUT) {
        cerr << "ERROR: Max bits per output must be between 1 and " << MAX_MAX_BITS_PER_OUTPUT << endl;
        return false;
    }

    maxBitsPerOutput = bits;
    return true;
}

void RunSettings::setInputEncodMode(EncodingMode mode) {
    inputEncodMode = mode;
}

void RunSettings::setInputThresMode(ThresholdMode mode) {
    inputThresMode = mode;
}

void RunSettings::setOutputEncodMode(EncodingMode mode) {
    outputEncodMode = mode;
}

void RunSettings::setOutputThresMode(ThresholdMode mode) {
    outputThresMode = mode;
}

bool RunSettings::setPopulationCnt(uint32_t cnt) {
    if (cnt < 1) {
        cerr << "ERROR: Population count must be positive" << endl;
        return false;
    }

    populationCnt = cnt;
    return true;
}

bool RunSettings::setGenerationCnt(uint64_t cnt) {
    if (cnt < 1) {
        cerr << "ERROR: Generation count must be positive" << endl;
        return false;
    }

    generationCnt = cnt;
    return true;
}

bool RunSettings::setColumns(uint32_t cols) {
    if (cols < 1) {
        cerr << "ERROR: Number of columns must be positive" << endl;
        return false;
    }

    columns = cols;
    return true;
}

bool RunSettings::setRows(uint32_t r) {
    if (r < 1) {
        cerr << "ERROR: Number of rows must be positive" << endl;
        return false;
    }

    rows = r;
    return true;
}

bool RunSettings::setLevelsBack(uint32_t levels) {
    if (levels < 1) {
        cerr << "ERROR: Levels back must be positive" << endl;
        return false;
    }

    levelsBack = levels;
    return true;
}

bool RunSettings::setMutationRate(double rate) {
    if (rate < 0.0 || rate > 1.0) {
        cerr << "ERROR: Mutation rate must be between 0.0 and 1.0" << endl;
        return false;
    }

    mutationRate = rate;
    return true;
}

bool RunSettings::setDatasetFilePath(const string& path) {
    if (path.empty()) {
        cerr << "ERROR: Dataset file path cannot be empty" << endl;
        return false;
    }

    datasetFilePath = path;
    return true;
}

uint32_t RunSettings::getSeed() const {
    return seed;
}

uint32_t RunSettings::getThreadCnt() const {
    return threadCnt;
}

string RunSettings::getExperimentName() const {
    return experimentResultFileName;
}

string RunSettings::getDatasetFilePath() const {
    return datasetFilePath;
}

DataConverterConfig RunSettings::getDataConverterConfig() const {
    DataConverterConfig config {
        .cgpBitwidth = cgpBitwidth,
        .trainingDataRatio = trainingDataRatio,
        .maxBitsPerInput = maxBitsPerInput,
        .maxBitsPerOutput = maxBitsPerOutput,
        .inputEncodMode = inputEncodMode,
        .inputThresMode = inputThresMode,
        .outputEncodMode = outputEncodMode,
        .outputThresMode = outputThresMode
    };

    return config;
}

CGPConfig RunSettings::getCGPConfig() const {
    CGPConfig config {
        .cgpBitwidth = cgpBitwidth,
        .populationCnt = populationCnt,
        .generationCnt = generationCnt,
        .columns = columns,
        .rows = rows,
        .levelsBack = levelsBack,
        .mutationRate = mutationRate
    };

    return config;
}

RunSettings_s RunSettings::getRunSettings() const {
    RunSettings_s settings {
        .threadCnt = threadCnt,
        .cgpBitwidth = cgpBitwidth,
        .trainingDataRatio = trainingDataRatio,
        .maxBitsPerInput = maxBitsPerInput,
        .maxBitsPerOutput = maxBitsPerOutput,
        .inputEncodMode = inputEncodMode,
        .inputThresMode = inputThresMode,
        .outputEncodMode = outputEncodMode,
        .outputThresMode = outputThresMode,
        .populationCnt = populationCnt,
        .generationCnt = generationCnt,
        .columns = columns,
        .rows = rows,
        .levelsBack = levelsBack,
        .mutationRate = mutationRate,
        .datasetFilePath = datasetFilePath
    };

    return settings;
}