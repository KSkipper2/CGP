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
#include <map>

#include "dataConverter.hpp"
// TODO implement better
#include "dataset/datasetParser.hpp"
struct DataConverterConfig;
struct CGPConfig;

using namespace std;


// TODO config.json

#define LAMBDA 4
#define MAX_GENERATIONS 10000

// μ_r = mutation rate
// μ_g = actual number of genes mutated per generation
// μ_g = μ_r * L_g where L_g = length of genotype
#define DEFAULT_MUTATION_RATE 0.03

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
    public:
        using fitnessCb_t = uint32_t (CGP::*)(vector<BitSlice>, vector<BitSlice>, uint64_t);

    private:
        uint32_t n_i; // number of inputs

        uint32_t n_c; // number of columns
        uint32_t n_r; // number of rows
        uint32_t l;   // levels back

        uint32_t n_o; // number of outputs

        CGPData& data;

        
        genotype_t genotype[1 + LAMBDA]; // genotype[0] = parent, genotype[1..LAMBDA] = offspring
        uint32_t topFitness;

        vector<func_t> lut;
        uint32_t n_f; // number of functions
        uint32_t μ_g; // number of genes to mutate per generation

        mt19937 rng;
        uniform_int_distribution<uint32_t> dist_f; // distribution for function genes
        uniform_int_distribution<uint32_t> dist_o; // distribution for output genes

        uint32_t getRndFunctionGene();
        uint32_t getRndConnectionGene(uint32_t nodeColumn);
        uint32_t getRndOutputGene();

        uint32_t fitnessWrongBits(vector<BitSlice> outputValues, vector<BitSlice> expectedValues, uint64_t evaluationDataCnt);
        uint32_t fitnessWrongVectors(vector<BitSlice> outputValues, vector<BitSlice> expectedValues, uint64_t evaluationDataCnt);
        uint32_t fitnessPercentageOfWV(vector<BitSlice> outputValues, vector<BitSlice> expectedValues, uint64_t evaluationDataCnt);

        genotype_t mutate(const genotype_t& parent);
        void findActiveNodes(const genotype_t& g, set<uint32_t>& activeNodes, uint32_t nodeIndex);
        uint32_t evaluateFitness(const genotype_t& g, const vector<BitSlice>& evaluationData, uint64_t evaluationDataCnt, fitnessCb_t fitnessFunc);

        void generateInitialPopulation();
        void generateOffspring();
        bool selectFittest();

        double accuracy = 0.0;
        uint32_t incorrectTrainingVectors = 0;

    public:
        CGP(uint32_t columns, uint32_t rows, uint32_t levelsBack, CGPData& cgpData);
        ~CGP() = default;

        bool init(double mutationRate = DEFAULT_MUTATION_RATE);

        void run();
        void assessAccuracy();
        
        void getResult(string saveToFilePath, const Dataset& dataset, const DataConverterConfig& dcConfig, AttributeThresholds& attributeThresholds, const CGPConfig& cgpConfig, double evolutionTime);
        void printGenotype(ostream* outStream);
};



#endif // CGP_HPP