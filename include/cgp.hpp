/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 21.11.2025
 */

#ifndef CGP_HPP
#define CGP_HPP

#include <cstdint>
#include <vector>
#include <random>
#include <functional>
#include <set>

#include "dataset/dataset.hpp"

using namespace std;


// TODO config.json

#define LAMBDA 4
#define MAX_GENERATIONS 10000

#define MUTATION_RATE 0.03

/**
 * @brief Thresholding modes for input conversion
 * 
 * Each dataset attribute is converted to binary representation based on selected thresholding mode.
 * 
 * Threshold modes:
 * 
 *  - `AUTO`: thresholds are determined automatically based on value distribution    
 * 
 *  - `QUANTIZATION`: value range is divided into equal sized intervals    
 * 
 *  - `QUANTILES`: thresholds are selected so that each interval contains approximately same number of values
 */
enum ThresholdMode {
    AUTO,
    QUANTIZATION,
    QUANTILES
};

#define MAX_BITS_PER_INPUT 4
#define MAX_BITS_PER_OUTPUT 4

/**
 * @brief Encoding modes for input (and output) conversion
 * 
 * All data values are converted to binary representation before being processed by CGP based on
 * selected encoding mode. It is recommended to use BINARY or GRAY_CODE encoding for inputs and
 * ONE_HOT encoding for outputs.
 * 
 * The number of bits used for encoding is determined automatically based on number of unique values.
 * Minimum number of bits per input is 1 and maximum is defined by MAX_BITS_PER_INPUT constant. It is 
 * advised to use maximum of 4 bits per input, as it greatly increases computational time.
 * 
 * Encoding modes: self-explanatory
 */
enum EncodingMode {
    BINARY,
    GRAY_CODE,
    ONE_HOT
};

// threshold values for one attribute
struct threshold {
    vector<double> values;
};

/**
 * Semantics: address of first function gene is n_i
 *            every node has n_a inputs, for current implementation n_a = 2, every gate has two inputs
 *            meaning at 0 - (n_c * n_r - 1) are function genes and connection genes
 *            at (n_c * n_r) - (n_c * n_r + n_o - 1) are output genes
 */
#define FIXED_ARITY 2
using genotype_t = vector<uint32_t>;
using func_t = function<uint64_t(uint64_t, uint64_t)>;

class CGP {
    private:
        uint32_t n_i; // number of inputs

        uint32_t n_c; // number of columns
        uint32_t n_r; // number of rows
        uint32_t l;   // levels back

        uint32_t n_o; // number of outputs

        /**
         * This structure represents transformed dataset data
         * 
         * Columns and rows are switched for faster evaluation
         *  - meaning row = `vector<uint64_t>` represents one bit of all data instances for given input/output,
         * higher vector (`vector<row>`) represents all input/output bits
         * 
         * If dataset looks like this:
         * arg_x
         * arg_y
         * arg_z
         * 
         * @data
         * x1,y1,z1
         * x2,y2,z2
         * x3,y3,z3
         * ...
         * 
         * Then transformed data are translated and will look like this:
         * arg_x_bit_0: [x1_bit_0, x2_bit_0, x3_bit_0, ... ]
         * arg_x_bit_1: [x1_bit_1, x2_bit_1, x3_bit_1, ... ]
         * arg_y_bit_0: [y1_bit_0, y2_bit_0, y3_bit_0, ... ]
         * ...
         */
        vector<vector<uint64_t>> data;

        uint64_t n_data_rows; // number of data rows (instances)

        bool convertData(const DatasetCharacteristics& dataset, const vector<threshold>& thresholds, EncodingMode inputEncodMode, EncodingMode outputEncodMode);

        
        genotype_t genotype[1 + LAMBDA]; // genotype[0] = parent, genotype[1..LAMBDA] = offspring
        uint32_t topFitness;

        vector<func_t> lut;
        uint32_t n_f;
        uint32_t μ_g;

        mt19937 rng;
        uniform_int_distribution<uint32_t> dist_f; // distribution for function genes
        uniform_int_distribution<uint32_t> dist_o; // distribution for output genes

        uint32_t getRndFunctionGene();
        uint32_t getRndConnectionGene(uint32_t nodeColumn);
        uint32_t getRndOutputGene();

        genotype_t mutate(const genotype_t& parent);
        void findActiveNodes(const genotype_t& g, set<uint32_t>& activeNodes, uint32_t nodeIndex);
        uint32_t evaluateFitness(const genotype_t& g);

        void generateInitialPopulation();
        void generateOffspring();
        bool selectFittest();

    public:
        CGP(uint32_t columns, uint32_t rows, uint32_t levelsBack);
        ~CGP() = default;

        bool init(const DatasetCharacteristics& dataset, EncodingMode inputEncodMode = BINARY, ThresholdMode inputThresMode = AUTO, EncodingMode outputEncodMode = ONE_HOT, ThresholdMode outputThresMode = AUTO);

        void run();

        void getResult();
};



#endif // CGP_HPP