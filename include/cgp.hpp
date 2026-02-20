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

#include "dataset/datasetParser.hpp"

using namespace std;


// TODO config.json

#define LAMBDA 4
#define MAX_GENERATIONS 10000

// μ_r = mutation rate
// μ_g = actual number of genes mutated per generation
// μ_g = μ_r * L_g where L_g = length of genotype
#define MUTATION_RATE 0.03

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

        bool init();

        void run();

        void getResult();
};



#endif // CGP_HPP