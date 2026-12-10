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

/**
 * @brief Mutation strategies for CGP evolution
 * 
 * Mutation strategy determines how offspring genotype is mutated from parent genotype during evolution, more specifically
 * which genes are mutated and how they are selected.
 * 
 * Mutation rate must be set appropriately for selected mutation strategy, mutation strategies that mutate only active genes require significantly lower mutation rate
 * (observed factor is 1/10), otherwise mutations are too disruptive and evolution resembles random search.
 * 
 * Mutation strategies:
 * 
 * - `ANY`: randomly mutates selected number of genes without any restrictions, can mutate same gene multiple times, mutates both active and inactive genes
 * 
 * - `ANY_NO_DUPLICATE`: randomly mutates selected number of genes without any restrictions, doesn't mutate same gene multiple times, mutates both active and inactive genes
 * 
 * - `UNTIL_ACTIVE_CHANGED`: randomly mutates selected number of genes, mutates both active and inactive genes, but mutation process is repeated until at least one active node is changed
 * 
 * - `ONLY_ACTIVE_STATIC`: randomly mutates selected number of genes, only from active nodes, doesn't mutate same gene multiple times, active genes are not recalculated after each mutation,
 * they are determined once at the beginning of mutation process; if number of genes to mutate is greater than (activeGeneCnt + n_o), rest of mutated genes will be not active, but all active
 * genes will be mutated
 * 
 * - `ONLY_ACTIVE_UPDATING`: randomly mutates selected number of genes, only from active nodes, doesn't mutate same gene multiple times, active genes are recalculated after each connection/output gene mutation
 * (NOTE: this method is not optimized and is very computationally expensive, it is not recommended to use it)
 */
enum MutationStrategy {
    ANY,
    ANY_NO_DUPLICATE,
    UNTIL_ACTIVE_CHANGED,
    ONLY_ACTIVE_STATIC,
    ONLY_ACTIVE_UPDATING
};

/**
 * @brief Fitness function types for CGP evaluation
 * 
 * Fitness function is used for evaluating 'fitness' score of genotypes during evolution.
 * 
 * Fitness functions:
 * 
 * - `WRONG_BITS`: counts number of incorrectly classified bits in test data (0 is best fitness)
 * 
 * - `WRONG_VECTORS`: counts number of incorrectly classified data instances in test data (0 is best fitness)
 * 
 * - `PERCENTAGE_OF_WV`: calculates percentage of incorrectly classified data instances in test data (0 is best fitness)
 */
enum FitnessFunction {
    WRONG_BITS,
    WRONG_VECTORS,
    PERCENTAGE_OF_WV
};

/**
 * @brief Values describe which part of the dataset is ment in current context
 */
enum DatasetScope {
    TRAINING,
    TEST,
    WHOLE
};

struct DataConverterConfig {
    uint32_t cgpBitwidth = DEFAULT_CGP_BITWIDTH;
    uint32_t trainingDataRatio = DEFAULT_TRAINING_DATA_RATIO;
    uint32_t maxBitsPerInput = DEFAULT_MAX_BITS_PER_INPUT;
    uint32_t maxBitsPerOutput = DEFAULT_MAX_BITS_PER_OUTPUT;
    EncodingMode inputEncodMode = DEFAULT_INPUT_ENCODING_MODE;
    ThresholdMode inputThresMode = DEFAULT_INPUT_THRESHOLD_MODE;
    EncodingMode outputEncodMode = DEFAULT_OUTPUT_ENCODING_MODE;
    ThresholdMode outputThresMode = DEFAULT_OUTPUT_THRESHOLD_MODE;
};

// NOTE: default values for colums, rows, levels back are set later based on dataset characteristics
struct CGPConfig {
    uint32_t cgpBitwidth = DEFAULT_CGP_BITWIDTH;
    uint32_t populationCnt = DEFAULT_POPULATION_CNT;
    uint64_t generationCnt = DEFAULT_GENERATION_CNT;
    uint32_t columns = 0;
    uint32_t rows = 0;
    uint32_t levelsBack = 0;
    double mutationRate = DEFAULT_MUTATION_RATE;
    MutationStrategy mutationStrategy = DEFAULT_MUTATION_STRATEGY;
    FitnessFunction fitnessFunction = DEFAULT_FITNESS_FUNCTION;
};

struct RunSettings_s {
    uint32_t seed = 0;
    uint32_t threadCnt = DEFAULT_THREAD_CNT;
    uint32_t cgpBitwidth = DEFAULT_CGP_BITWIDTH;
    uint32_t trainingDataRatio = DEFAULT_TRAINING_DATA_RATIO;
    uint32_t maxBitsPerInput = DEFAULT_MAX_BITS_PER_INPUT;
    uint32_t maxBitsPerOutput = DEFAULT_MAX_BITS_PER_OUTPUT;
    EncodingMode inputEncodMode = DEFAULT_INPUT_ENCODING_MODE;
    ThresholdMode inputThresMode = DEFAULT_INPUT_THRESHOLD_MODE;
    EncodingMode outputEncodMode = DEFAULT_OUTPUT_ENCODING_MODE;
    ThresholdMode outputThresMode = DEFAULT_OUTPUT_THRESHOLD_MODE;
    uint32_t populationCnt = DEFAULT_POPULATION_CNT;
    uint64_t generationCnt = DEFAULT_GENERATION_CNT;
    uint32_t columns = 0;
    uint32_t rows = 0;
    uint32_t levelsBack = 0;
    double mutationRate = DEFAULT_MUTATION_RATE;
    MutationStrategy mutationStrategy = DEFAULT_MUTATION_STRATEGY;
    FitnessFunction fitnessFunction = DEFAULT_FITNESS_FUNCTION;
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
        EncodingMode inputEncodMode = DEFAULT_INPUT_ENCODING_MODE;
        ThresholdMode inputThresMode =  DEFAULT_INPUT_THRESHOLD_MODE;
        EncodingMode outputEncodMode = DEFAULT_OUTPUT_ENCODING_MODE;
        ThresholdMode outputThresMode = DEFAULT_OUTPUT_THRESHOLD_MODE;
        uint32_t populationCnt = DEFAULT_POPULATION_CNT;
        uint64_t generationCnt = DEFAULT_GENERATION_CNT;
        uint32_t columns = 0;
        uint32_t rows = 0;
        uint32_t levelsBack = 0;
        double mutationRate = DEFAULT_MUTATION_RATE;
        MutationStrategy mutationStrategy = DEFAULT_MUTATION_STRATEGY;
        FitnessFunction fitnessFunction = DEFAULT_FITNESS_FUNCTION;
        string datasetFilePath = "";

    public:
        RunSettings() = default;
        ~RunSettings() = default;

        void setSeed(uint32_t s) { seed = s; };
        void setThreadCnt(uint32_t cnt);
        void setExperimentFileName(const string& name);
        void setCGPBitwidth(uint32_t bitwidth);
        void setTrainingDataRatio(uint32_t ratio);
        void setMaxBitsPerInput(uint32_t bits);
        void setMaxBitsPerOutput(uint32_t bits);
        void setInputEncodMode(EncodingMode mode) { inputEncodMode = mode; }
        void setInputThresMode(ThresholdMode mode) { inputThresMode = mode; }
        void setOutputEncodMode(EncodingMode mode) { outputEncodMode = mode; }
        void setOutputThresMode(ThresholdMode mode) { outputThresMode = mode; }
        void setPopulationCnt(uint32_t cnt);
        void setGenerationCnt(uint64_t cnt);
        void setColumns(uint32_t cols);
        void setRows(uint32_t r);
        void setLevelsBack(uint32_t levels);
        void setMutationRate(double rate);
        void setMutationStrategy(MutationStrategy strategy) { mutationStrategy = strategy; }
        void setFitnessFunction(FitnessFunction function) { fitnessFunction = function; }
        void setDatasetFilePath(const string& path);

        uint32_t getSeed() const { return seed; };
        uint32_t getThreadCnt() const { return threadCnt; };
        string getExperimentName() const { return experimentResultFileName; };
        string getDatasetFilePath() const { return datasetFilePath; };
        DataConverterConfig getDataConverterConfig() const;
        CGPConfig getCGPConfig() const;
        RunSettings_s getRunSettings() const;
};

#endif // RUN_SETTINGS_HPP