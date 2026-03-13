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

#include "constants.hpp"

using namespace std;


/**
 * @brief Actions returned by ArgParser::parseArgs function
 * 
 * Actions:
 * 
 *  - `RUN_A`: arguments parsed successfully and help flag is not set
 * 
 *  - `HELP_A`: help flag is set
 * 
 *  - `ERROR_A`: error occured during argument parsing
 */
enum Action {
    RUN_A,
    HELP_A,
    ERROR_A
};

/**
 * @brief Thresholding modes for input conversion
 * 
 * Each dataset attribute is converted to binary representation based on selected thresholding mode.
 * 
 * Threshold modes:
 * 
 *  - `QUANTIZATION`: value range is divided into equal sized intervals    
 * 
 *  - `QUANTILES`: thresholds are selected so that each interval contains approximately same number of values
 */
enum ThresholdMode {
    QUANTIZATION,
    QUANTILES
};

/**
 * @brief Encoding modes for input (and output) conversion
 * 
 * All data values are converted selected representation before being processed by CGP based on
 * selected encoding mode. It is recommended to use BINARY or GRAY_CODE encoding for inputs and
 * ONE_HOT encoding for outputs.
 * 
 * The number of bits used for encoding is determined automatically based on number of unique values.
 * Minimum number of bits per input is 1 and maximum is defined by `maxBitsPerInput`/`maxBitsPerOutput` parameter. It is 
 * advised to use maximum of 4 bits per input, as it greatly increases computational time.
 * 
 * Encoding modes: self-explanatory
 */
enum EncodingMode {
    BINARY,
    GRAY_CODE,
    ONE_HOT
};

struct DataConverterConfig {
    uint32_t cgpBitwidth = DEFAULT_CGP_BITWIDTH;
    uint32_t trainingDataRatio = DEFAULT_TRAINING_DATA_RATIO;
    uint32_t maxBitsPerInput = DEFAULT_MAX_BITS_PER_INPUT;
    uint32_t maxBitsPerOutput = DEFAULT_MAX_BITS_PER_OUTPUT;
    EncodingMode inputEncodMode = GRAY_CODE;
    ThresholdMode inputThresMode = QUANTILES;
    EncodingMode outputEncodMode = ONE_HOT;
    ThresholdMode outputThresMode = QUANTILES;
};

// default values for colums, rows, levels back are set later based on dataset characteristics
struct CGPConfig {
    uint32_t cgpBitwidth = DEFAULT_CGP_BITWIDTH;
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
        bool thread_f = false;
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
        uint32_t threadCnt = DEFAULT_THREAD_CNT;
        string datasetFilePath;
        DataConverterConfig dataConverterConfig;
        CGPConfig cgpConfig;

        bool parse(int argc, char** argv);

    public:
        ArgParser() = default;
        ~ArgParser() = default;

        Action parseArgs(int argc, char** argv);
        uint32_t getThreadCnt() const;
        string getDatasetFilePath() const;
        DataConverterConfig getDataConverterConfig() const;
        CGPConfig getCGPConfig() const;
};

#endif // ARG_PARSER_HPP