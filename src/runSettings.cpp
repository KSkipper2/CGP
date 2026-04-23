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


/**
 * @brief Sets thread count for CGP run
 * 
 * Thread count must be between 1 and `MAX_THREAD_CNT` (defined in `constants.hpp`)
 * 
 * @param cnt Thread count
 * 
 * @throws `invalid_argument` if thread count is out of allowed range
 */
void RunSettings::setThreadCnt(uint32_t cnt) {
    if (cnt < 1 || cnt > MAX_THREAD_CNT) {
        throw invalid_argument("Thread count must be between 1 and " + to_string(MAX_THREAD_CNT));
    }

    threadCnt = cnt;
}

/**
 * @brief Sets name of experiment result file
 * 
 * Experiment result file is a CSV file where results of each run are saved. The name cannot be empty
 * 
 * @param name Experiment result file name
 * 
 * @throws `invalid_argument` if name is empty
 */
void RunSettings::setExperimentFileName(const string& name) {
    if (name.empty()) {
        throw invalid_argument("Experiment result file name cannot be empty");
    }

    experimentResultFileName = name;
}

/**
 * @brief Sets CGP bitwidth
 * 
 * CGP bitwidth must be between 1 and `MAX_CGP_BITWIDTH` (defined in `constants.hpp`) and must be a divisor of 64
 * 
 * @param bitwidth CGP bitwidth
 * 
 * @throws `invalid_argument` if CGP bitwidth is out of allowed range or is not a divisor of 64
 */
void RunSettings::setCGPBitwidth(uint32_t bitwidth) {
    if (bitwidth < 1 || bitwidth > MAX_CGP_BITWIDTH) {
        throw invalid_argument("CGP bitwidth must be between 1 and " + to_string(MAX_CGP_BITWIDTH));
    } else if (64 % bitwidth != 0) {
        throw invalid_argument("CGP bitwidth must be a divisor of 64");
    }

    cgpBitwidth = bitwidth;
}

/**
 * @brief Sets training data ratio
 * 
 * Training data ratio must be between 1 and 99
 * 
 * @param ratio Training data ratio (percentage of dataset used for training)
 * 
 * @throws `invalid_argument` if training data ratio is out of allowed range
 */
void RunSettings::setTrainingDataRatio(uint32_t ratio) {
    if (ratio < 1 || ratio > 99) {
        throw invalid_argument("Training data ratio must be between 1 and 99");
    }

    trainingDataRatio = ratio;
}

/**
 * @brief Sets max bits per input and output
 * 
 * Max bits per input must be between 1 and `MAX_MAX_BITS_PER_INPUT` (defined in `constants.hpp`)
 * 
 * @param bits Max bits per input
 * 
 * @throws `invalid_argument` if max bits per input is out of allowed range
 */
void RunSettings::setMaxBitsPerInput(uint32_t bits) {
    if (bits < 1 || bits > MAX_MAX_BITS_PER_INPUT) {
        throw invalid_argument("Max bits per input must be between 1 and " + to_string(MAX_MAX_BITS_PER_INPUT));
    }

    maxBitsPerInput = bits;
}

/**
 * @brief Sets max bits per output
 * 
 * Max bits per output must be between 1 and `MAX_MAX_BITS_PER_OUTPUT` (defined in `constants.hpp`)
 * 
 * @param bits Max bits per output
 * 
 * @throws `invalid_argument` if max bits per output is out of allowed range
 */
void RunSettings::setMaxBitsPerOutput(uint32_t bits) {
    if (bits < 1 || bits > MAX_MAX_BITS_PER_OUTPUT) {
        throw invalid_argument("Max bits per output must be between 1 and " + to_string(MAX_MAX_BITS_PER_OUTPUT));
    }

    maxBitsPerOutput = bits;
}

/**
 * @brief Sets population count for CGP run
 * 
 * Population count must be positive integer
 * 
 * @param cnt Population count
 * 
 * @throws `invalid_argument` if population count is not positive integer
 */
void RunSettings::setPopulationCnt(uint32_t cnt) {
    if (cnt < 1) {
        throw invalid_argument("Population count must be positive");
    }

    populationCnt = cnt;
}

/**
 * @brief Sets generation count for CGP run
 * 
 * Generation count must be positive integer
 * 
 * @param cnt Generation count
 * 
 * @throws `invalid_argument` if generation count is not positive integer
 */
void RunSettings::setGenerationCnt(uint64_t cnt) {
    if (cnt < 1) {
        throw invalid_argument("Generation count must be positive");
    }

    generationCnt = cnt;
}

/**
 * @brief Sets number of columns for CGP run
 * 
 * Number of columns must be positive integer
 * 
 * @param cols Number of columns
 * 
 * @throws `invalid_argument` if number of columns is not positive integer
 */
void RunSettings::setColumns(uint32_t cols) {
    if (cols < 1) {
        throw invalid_argument("Number of columns must be positive");
    }

    columns = cols;
}

/**
 * @brief Sets number of rows for CGP run
 * 
 * Number of rows must be positive integer
 * 
 * @param r Number of rows
 * 
 * @throws `invalid_argument` if number of rows is not positive integer
 */
void RunSettings::setRows(uint32_t r) {
    if (r < 1) {
        throw invalid_argument("Number of rows must be positive");
    }

    rows = r;
}

/**
 * @brief Sets levels back for CGP run
 * 
 * Levels back must be positive integer
 * 
 * @param levels Levels back
 * 
 * @throws `invalid_argument` if levels back is not positive integer
 */
void RunSettings::setLevelsBack(uint32_t levels) {
    if (levels < 1) {
        throw invalid_argument("Levels back must be positive");
    }

    levelsBack = levels;
}

/**
 * @brief Sets mutation rate for CGP run
 * 
 * Mutation rate must be between 0.0 and 1.0
 * 
 * @param rate Mutation rate
 * 
 * @throws `invalid_argument` if mutation rate is out of allowed range
 */
void RunSettings::setMutationRate(double rate) {
    if (rate < 0.0 || rate > 1.0) {
        throw invalid_argument("Mutation rate must be between 0.0 and 1.0");
    }

    mutationRate = rate;
}

/**
 * @brief Sets dataset file path for CGP run
 * 
 * Dataset file path cannot be empty
 * 
 * @param path Dataset file path
 * 
 * @throws `invalid_argument` if dataset file path is empty 
 */
void RunSettings::setDatasetFilePath(const string& path) {
    if (path.empty()) {
        throw invalid_argument("Dataset file path cannot be empty");
    }

    datasetFilePath = path;
}

/**
 * @brief Gets data converter configuration based on current run settings
 */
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

/**
 * @brief Gets CGP configuration based on current run settings
 */
CGPConfig RunSettings::getCGPConfig() const {
    CGPConfig config {
        .cgpBitwidth = cgpBitwidth,
        .populationCnt = populationCnt,
        .generationCnt = generationCnt,
        .columns = columns,
        .rows = rows,
        .levelsBack = levelsBack,
        .mutationRate = mutationRate,
        .mutationStrategy = mutationStrategy,
        .fitnessFunction = fitnessFunction
    };

    return config;
}

/**
 * @brief Returns all run settings as a struct
 */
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
        .mutationStrategy = mutationStrategy,
        .fitnessFunction = fitnessFunction,
        .datasetFilePath = datasetFilePath
    };

    return settings;
}