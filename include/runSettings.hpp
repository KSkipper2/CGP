/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 13.03.2025
 */

#ifndef RUN_SETTINGS_HPP
#define RUN_SETTINGS_HPP

#include <cstdint>
#include <string>

#include "constants.hpp"

using namespace std;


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
 * 
 *  - `K_MEANS`: thresholds are selected based on 1D K-means clustering (using dynamic programing and elbow method to select optimal k)
 */
enum ThresholdMode {
    QUANTIZATION,
    QUANTILES,
    K_MEANS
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

struct RunSettings_s {
    uint32_t seed = 0;
    uint32_t threadCnt = DEFAULT_THREAD_CNT;
    uint32_t cgpBitwidth = DEFAULT_CGP_BITWIDTH;
    uint32_t trainingDataRatio = DEFAULT_TRAINING_DATA_RATIO;
    uint32_t maxBitsPerInput = DEFAULT_MAX_BITS_PER_INPUT;
    uint32_t maxBitsPerOutput = DEFAULT_MAX_BITS_PER_OUTPUT;
    EncodingMode inputEncodMode = GRAY_CODE;
    ThresholdMode inputThresMode = QUANTILES;
    EncodingMode outputEncodMode = ONE_HOT;
    ThresholdMode outputThresMode = QUANTILES;
    uint32_t populationCnt = DEFAULT_POPULATION_CNT;
    uint64_t generationCnt = DEFAULT_GENERATION_CNT;
    uint32_t columns = 0;
    uint32_t rows = 0;
    uint32_t levelsBack = 0;
    double mutationRate = DEFAULT_MUTATION_RATE;
    string datasetFilePath = "";
};


/**
 * @brief Class for storing and aggregating all settings and parameters for a single run of the application
 */
class RunSettings {
    private:
        uint32_t seed = 0;
        uint32_t threadCnt = DEFAULT_THREAD_CNT;
        string experimentResultFileName = DEFAULT_EXPERIMENT_RESULTS_FILE_NAME;
        uint32_t cgpBitwidth = DEFAULT_CGP_BITWIDTH;
        uint32_t trainingDataRatio = DEFAULT_TRAINING_DATA_RATIO;
        uint32_t maxBitsPerInput = DEFAULT_MAX_BITS_PER_INPUT;
        uint32_t maxBitsPerOutput = DEFAULT_MAX_BITS_PER_OUTPUT;
        EncodingMode inputEncodMode = GRAY_CODE;
        ThresholdMode inputThresMode = QUANTIZATION;
        EncodingMode outputEncodMode = ONE_HOT;
        ThresholdMode outputThresMode = QUANTIZATION;
        uint32_t populationCnt = DEFAULT_POPULATION_CNT;
        uint64_t generationCnt = DEFAULT_GENERATION_CNT;
        uint32_t columns = 0;
        uint32_t rows = 0;
        uint32_t levelsBack = 0;
        double mutationRate = DEFAULT_MUTATION_RATE;
        string datasetFilePath = "";

    public:
        RunSettings() = default;
        ~RunSettings() = default;

        bool setSeed(uint32_t seed);
        bool setThreadCnt(uint32_t cnt);
        bool setExperimentFileName(const string& name);
        bool setCGPBitwidth(uint32_t bitwidth);
        bool setTrainingDataRatio(uint32_t ratio);
        bool setMaxBitsPerInput(uint32_t bits);
        bool setMaxBitsPerOutput(uint32_t bits);
        void setInputEncodMode(EncodingMode mode);
        void setInputThresMode(ThresholdMode mode);
        void setOutputEncodMode(EncodingMode mode);
        void setOutputThresMode(ThresholdMode mode);
        bool setPopulationCnt(uint32_t cnt);
        bool setGenerationCnt(uint64_t cnt);
        bool setColumns(uint32_t cols);
        bool setRows(uint32_t r);
        bool setLevelsBack(uint32_t levels);
        bool setMutationRate(double rate);
        bool setDatasetFilePath(const string& path);

        uint32_t getSeed() const;
        uint32_t getThreadCnt() const;
        string getExperimentName() const;
        string getDatasetFilePath() const;
        DataConverterConfig getDataConverterConfig() const;
        CGPConfig getCGPConfig() const;
        RunSettings_s getRunSettings() const;
};


#endif // RUN_SETTINGS_HPP