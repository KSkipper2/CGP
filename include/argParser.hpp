/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 24.02.2026
 */

#ifndef ARG_PARSER_HPP
#define ARG_PARSER_HPP

#include <cstdint>
#include <string>

#include "dataConverter.hpp"
#include "cgp.hpp"

using namespace std;


enum Action {
    RUN_A,
    HELP_A,
    ERROR_A
};

struct DataConverterConfig {
    uint32_t cgpBitwidth = DEFAULT_CGP_BITWIDTH;
    uint32_t trainingDataRatio = DEFAULT_TRAINING_DATA_RATIO;
    uint32_t maxBitsPerInput = MAX_BITS_PER_INPUT;
    uint32_t maxBitsPerOutput = MAX_BITS_PER_OUTPUT;
    EncodingMode inputEncodMode = GRAY_CODE;
    ThresholdMode inputThresMode = QUANTILES;
    EncodingMode outputEncodMode = ONE_HOT;
    ThresholdMode outputThresMode = QUANTILES;
};

// default values for colums, rows, levels back are set later based on dataset characteristics
struct CGPConfig {
    uint32_t populationCnt = DEFAULT_POPULATION_CNT;
    uint64_t generationCnt = DEFAULT_GENERATION_CNT;
    uint32_t columns = 0;
    uint32_t rows = 0;
    uint32_t levelsBack = 0;
    double mutationRate = DEFAULT_MUTATION_RATE;
};

class ArgParser {
    private:
        // flags
        bool help_f = false;
        bool cgpBitwidth_f = false;
        bool trainingDataRatio_f = false;
        bool maxBitsPerInput_f = false;
        bool maxBitsPerOutput_f = false;
        bool inputEncodMode_f = false;
        bool inputThresMode_f = false;
        bool outputEncodMode_f = false;
        bool outputThresMode_f = false;
        bool populationCnt_f = false;
        bool generationCnt_f = false;
        bool columns_f = false;
        bool rows_f = false;
        bool levelsBack_f = false;
        bool mutationRate_f = false;
        bool datasetFilePath_f = false;

        // arguments
        string datasetFilePath;
        DataConverterConfig dataConverterConfig;
        CGPConfig cgpConfig;

        bool parse(int argc, char** argv);

    public:
        ArgParser() = default;
        ~ArgParser() = default;

        Action parseArgs(int argc, char** argv);
        string getDatasetFilePath();
        DataConverterConfig getDataConverterConfig();
        CGPConfig getCGPConfig();
};

#endif // ARG_PARSER_HPP