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

#include "logicGate.hpp"
#include "datasetParser.hpp"
#include "dataConverter.hpp"
#include "runSettings.hpp"
#include "constants.hpp"
#include "metrics.hpp"
#include "cgpRunner.hpp"

using namespace std;


// μ_r = mutation rate
// μ_g = actual number of genes mutated per generation
// μ_g = μ_r * L_g where L_g = length of genotype


#define FIXED_ARITY 2

/**
 * Semantics:
 * 
 *  - every node has n_a inputs, for current implementation n_a = 2
 *  - function genes and connection genes are at indices 0 -- (n_r * n_c * n_a - 1),
 *    where `n_r` is the number of rows, `n_c` is the number of columns and n_a is the arity of functions (number of inputs)
 *  - Function gene and corresponding connection genes are ordered as follows: ..., func, conn1, conn2, ...
 *  - the address (the value that connection gene have) of first function gene is `n_i`, where `n_i` is the number of input bits
 *  - output genes are at indiced (n_r * n_c * n_a) -- (n_r * n_c * n_a + n_o - 1), where `n_o` is the number of output bits
 */
using genotype_t = vector<uint32_t>;

struct outputEvaluations_s {
    vector<bitSlice_s> predictedValues;
    vector<bitSlice_s> expectedValues; // i.e. the correct values
};


/**
 * @brief Class representing Cartesian Genetic Programming (CGP) algorithm
 */
class CGP {
    public:
        using mutationCb_t = genotype_t (CGP::*)();
        using fitnessCb_t = uint32_t (CGP::*)(vector<bitSlice_s>, vector<bitSlice_s>, uint64_t);
    
    private:
        // configuration
        uint32_t cgpBitwidth;
        uint32_t populationCnt;
        uint64_t generationCnt;
        uint32_t columns;
        uint32_t rows;
        uint32_t levelsBack;
        mutationCb_t mutationStrategy;
        fitnessCb_t fitnessFunction;

        vector<LogicGate *> lut;
        uint32_t funcCnt;
        uint32_t μ_g; // number of genes to mutate per generation

        // source data
        CGPData& data;

        // genotypes        
        vector<genotype_t> genotypes; // genotype[0] = parent, genotype[1..populationCnt] = offspring
        
        // statistics
        uint32_t topFitness;
        uint32_t activeNodeCnt = 0;
        string usedMutationFunc;
        string usedFitnessFunc;
        
        // metrics of evolved model
        ConfusionMatrix testDataMetrics;
        ConfusionMatrix trainingDataMetrics;
        ConfusionMatrix DatasetMetrics;     // metrics for the whole unseparated dataset


        mt19937 rng;
        uniform_int_distribution<uint32_t> dist_f;    // distribution for function genes
        uniform_int_distribution<uint32_t> dist_o;    // distribution for output genes
        uniform_int_distribution<uint32_t> dist_gene; // distribution for gene selection

        uint32_t getRndFunctionGene();
        uint32_t getRndConnectionGene(uint32_t nodeColumn);
        uint32_t getRndOutputGene();

        void mutateGenotype(genotype_t& g, uint32_t geneToMutate);
        void findActiveNodes(const genotype_t& g, set<uint32_t>& activeNodes, uint32_t nodeIndex) const;
        uint32_t fitnessWrongBits(vector<bitSlice_s> predictedValues, vector<bitSlice_s> expectedValues, uint64_t evaluationDataCnt);
        uint32_t fitnessWrongVectors(vector<bitSlice_s> predictedValues, vector<bitSlice_s> expectedValues, uint64_t evaluationDataCnt);
        uint32_t fitnessPercentageOfWV(vector<bitSlice_s> predictedValues, vector<bitSlice_s> expectedValues, uint64_t evaluationDataCnt);
        
        genotype_t mutateAnything();
        genotype_t mutateAnyNoDuplicate();
        genotype_t mutateUntilActiveChanged();
        genotype_t mutateOnlyActiveStatic();
        genotype_t mutateOnlyActiveUpdating();
        set<uint32_t> getActiveNodes(const genotype_t& g) const;
        outputEvaluations_s getOutputEvaluations(const genotype_t& g, const vector<bitSlice_s>& evaluationData, uint64_t evaluationDataCnt) const;
        uint32_t evaluateFitness(const genotype_t& g, const vector<bitSlice_s>& evaluationData, uint64_t evaluationDataCnt, fitnessCb_t fitnessFunc);

        void generateInitialPopulation();
        void generateOffspring();
        bool selectFittest();
        uint32_t getCMIndex(uint64_t bitValue) const;
        void evaluateModelOnData(const genotype_t& g, const vector<bitSlice_s>& evaluationData, uint64_t evaluationDataCnt, ConfusionMatrix& matrix) const;
        void getModelMetrics();

    public:
        CGP(CGPConfig config, CGPData& cgpData, uint32_t seed = random_device{}());
        ~CGP();

        void run();
        
        // NOTE: returned values of following methods are valid only after calling `run()`
        uint32_t getTopFitness() const { return topFitness; }
        double getAccuracy(DatasetScope scope) const;
        ModelAccuracy_s getAccuracy() const;
        ModelPrecision_s getPrecision() const;
        ModelRecall_s getRecall() const;
        ModelF1_s getF1() const;
        uint32_t getActiveNodesCnt() const { return activeNodeCnt; }
        uint32_t getTransistorCnt() const;
        map<string, uint32_t> getGateCnt() const;
        double getChipArea() const;
        string getUsedMutationFunc() const { return usedMutationFunc; }
        string getUsedFitnessFunc() const { return usedFitnessFunc; }

        void generateChFile(const RunSettings_s& runSettings, double runTime, uint32_t runID) const;
};

#endif // CGP_HPP