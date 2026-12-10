/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 21.11.2025
 */

#include <cstdint>
#include <iostream>
#include <vector>
#include <set>
#include <map>
#include <bitset>
#include <limits>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <filesystem>
#include <bit>

#include "cgp.hpp"
#include "dataConverter.hpp"
#include "datasetParser.hpp"
#include "debugPrints.hpp"
#include "datasetParser.hpp"
#include "argParser.hpp"
#include "fileHandler.hpp"
#include "helperFunctions.hpp"
#include "metrics.hpp"
#include "runSettings.hpp"

using namespace std;


CGP::CGP(CGPConfig config, CGPData& cgpData, uint32_t seed) :  data(cgpData), topFitness(numeric_limits<uint32_t>::max()), testDataMetrics(cgpData.outputClassCnt), trainingDataMetrics(cgpData.outputClassCnt), DatasetMetrics(cgpData.outputClassCnt), rng(seed) {
    if (config.populationCnt == 0) {
        cerr << "WARNING: Population count should be a positive integer, setting to default value " << DEFAULT_POPULATION_CNT << endl;
        populationCnt = DEFAULT_POPULATION_CNT;
    } else {
        populationCnt = config.populationCnt;
    }

    if (config.generationCnt == 0) {
        cerr << "WARNING: Generation count should be a positive integer, setting to default value " << DEFAULT_GENERATION_CNT << endl;
        generationCnt = DEFAULT_GENERATION_CNT;
    } else {
        generationCnt = config.generationCnt;
    }

    columns = config.columns > 0 ? config.columns : (data.trainingDataCnt + data.testDataCnt) / 25; // heuristic for setting columns based on dataset size
    rows = config.rows > 0 ? config.rows : data.n_i + data.n_o;                                     // heuristic for setting rows based on number of inputs and outputs
    levelsBack = config.levelsBack > 0 ? config.levelsBack : columns / 3;                           // heuristic for setting levels back based on number of columns

    switch (config.mutationStrategy) {
        case ANY:
            mutationStrategy = &CGP::mutateAnything;
            usedMutationFunc = "any";
            break;
        case ANY_NO_DUPLICATE:
            mutationStrategy = &CGP::mutateAnyNoDuplicate;
            usedMutationFunc = "noduplicate";
            break;
        case UNTIL_ACTIVE_CHANGED:
            mutationStrategy = &CGP::mutateUntilActiveChanged;
            usedMutationFunc = "untilactive";
            break;
        case ONLY_ACTIVE_STATIC:
            mutationStrategy = &CGP::mutateOnlyActiveStatic;
            usedMutationFunc = "activestatic";
            break;
        case ONLY_ACTIVE_UPDATING:
            mutationStrategy = &CGP::mutateOnlyActiveUpdating;
            usedMutationFunc = "activeupdate";
            break;
        default:
            cerr << "WARNING: Invalid mutation strategy, setting to default value 'until active changed'" << endl;
            mutationStrategy = DEFAULT_MUTATION_STRATEGY_CALLBACK;
    }

    switch (config.fitnessFunction) {
        case WRONG_BITS:
            fitnessFunction = &CGP::fitnessWrongBits;
            usedFitnessFunc = "bits";
            break;
        case WRONG_VECTORS:
            fitnessFunction = &CGP::fitnessWrongVectors;
            usedFitnessFunc = "vectors";
            break;
        case PERCENTAGE_OF_WV:
            fitnessFunction = &CGP::fitnessPercentageOfWV;
            usedFitnessFunc = "percentage";
            break;
        default:
            cerr << "WARNING: Invalid fitness function, setting to default value 'wrong vectors'" << endl;
            fitnessFunction = DEFAULT_FITNESS_FUNCTION_CALLBACK;
    }

    cgpBitwidth = config.cgpBitwidth;
    if (cgpBitwidth == 0 || cgpBitwidth > MAX_CGP_BITWIDTH) { // 64 % bitdwidth != 0
        cerr << "WARNING: CGP bitwidth should be between 1 and " << MAX_CGP_BITWIDTH << ", setting to default value " << DEFAULT_CGP_BITWIDTH << endl;
        cgpBitwidth = DEFAULT_CGP_BITWIDTH;
    }

    lut = {
        new AndGate(cgpBitwidth),          // AND
        new OrGate(cgpBitwidth),           // OR
        new XorGate(cgpBitwidth),          // XOR
        // new NandGate(cgpBitwidth),         // NAND
        // new NorGate(cgpBitwidth),          // NOR
        // new XnorGate(cgpBitwidth),         // XNOR
        new BufGate(cgpBitwidth),         // BUF A
        new NotGate(cgpBitwidth),         // NOT A
        new AddGate(cgpBitwidth)          // ADD
    };

    funcCnt = lut.size();

    μ_g = static_cast<uint32_t>(config.mutationRate * (columns * rows * (1 + FIXED_ARITY) + data.n_o));
    // cout << "Mutation rate: " << config.mutationRate << ", genes to mutate per generation: " << μ_g << endl;
    if (μ_g == 0) {
        cerr << "WARNING: Mutation rate too low, no genes will be mutated per generation, setting μ_g to 1" << endl;
        μ_g = 1;
    }

    genotypes.resize(1 + populationCnt); // genotype[0] = parent, genotype[1..populationCnt] = offspring
    
    dist_f = uniform_int_distribution<uint32_t>(0, funcCnt - 1);
    dist_o = uniform_int_distribution<uint32_t>(0, data.n_i + columns * rows - 1);
    dist_gene = uniform_int_distribution<uint32_t>(0, columns * rows * (1 + FIXED_ARITY) + data.n_o - 1);
}

CGP::~CGP() {
    for (LogicGate* gate : lut) {
        delete gate;
    }
}


/**
 * @brief Generates valid random value for function gene
 * 
 * Value (= allel) of function gene `f_i` must obey:
 *     `0 <= f_i < n_f`, where `n_f` is number of functions
 */
uint32_t CGP::getRndFunctionGene() {
    return dist_f(rng);
}

/**
 * @brief Generates valid random value for connection gene
 * 
 * Value (= allel) of connection gene `c_i` must obey:
 * let `j` be column index of connection gene `C_ij`
 *   if `j >= l`:
 *     `n_i + (j - l) * n_r <= C_ij < n_i + j * n_r | 0 <= C_ij < n_i`
 *   if `j < l`:
 *     `0 <= C_ij < n_i + j * n_r`
 * 
 * Meaning node can have inputs connected either to immediate `l` previous columns or to primary inputs  
 */
uint32_t CGP::getRndConnectionGene(uint32_t nodeColumn) {
    if (nodeColumn >= levelsBack) {
        uint32_t totalRange = data.n_i + levelsBack * rows; // primary inputs + nodes in levelsBack previous columns
    
        uniform_int_distribution<uint32_t> dist_c(0, totalRange - 1);
        uint32_t rndVal = dist_c(rng);
        
        // Map back to actual gene value
        if (rndVal < data.n_i) {
            return rndVal;
        } else {
            // inputs + offset to levels back  + (generated random value - input offset)
            // n_i    + (nodeColumn - l) * n_r + rndVal - n_i
            // = (nodeColumn - l) * n_r + rndVal
            return (nodeColumn - levelsBack) * rows + rndVal;
        }
    } else {
        uniform_int_distribution<uint32_t> dist_c(0, data.n_i + nodeColumn * rows - 1);
        return dist_c(rng);
    }
}

/**
 * @brief Generates valid random value for output gene
 * 
 * Value (= allel) of output gene `O_i` must obey:
 *     `0 <= O_i < n_i + n_c * n_r`
 * 
 * Outputs can be connected to primary inputs or to any node
 */
uint32_t CGP::getRndOutputGene() {
    return dist_o(rng);
}

/**
 * @brief Helper function that mutates selected gene on given genotype
 * 
 * @param g Genotype to mutate
 * @param geneToMutate Index of gene to mutate
 */
void CGP::mutateGenotype(genotype_t& g, uint32_t geneToMutate) {
    if (geneToMutate < columns * rows * (1 + FIXED_ARITY)) {
        // function or connection gene
        uint32_t nodeIndex = geneToMutate / (1 + FIXED_ARITY);
        uint32_t geneType = geneToMutate % (1 + FIXED_ARITY);

        if (geneType == 0) {
            // function gene
            g[geneToMutate] = getRndFunctionGene();
        } else {
            // connection gene
            g[geneToMutate] = getRndConnectionGene(nodeIndex / rows);
        }
    } else {
        // output gene
        g[geneToMutate] = getRndOutputGene();
    }
}

/**
 * @brief Helper function for recursive search of active nodes in given genotype
 * 
 * @param g Genotype to analyze
 * @param activeNodes Set to store active node indices in given genotype, primary inputs are not included in the resulting set
 * @param nodeIndex Index of currently analyzed node, function is recursively called on input nodes of currently analyzed node
 */
void CGP::findActiveNodes(const genotype_t& g, set<uint32_t>& activeNodes, uint32_t nodeIndex) const {
    activeNodes.insert(nodeIndex);

    uint32_t connGene1 = g[nodeIndex * (1 + FIXED_ARITY) + 1];
    uint32_t connGene2 = g[nodeIndex * (1 + FIXED_ARITY) + 2];

    if (connGene1 >= data.n_i) {
        uint32_t inputNodeIndex = connGene1 - data.n_i;
        findActiveNodes(g, activeNodes, inputNodeIndex);
    }
    if (connGene2 >= data.n_i) {
        uint32_t inputNodeIndex = connGene2 - data.n_i;
        findActiveNodes(g, activeNodes, inputNodeIndex);
    }
}

/**
 * @brief Fitness function calculating number of wrong bits in output (0 = best fitness)
 * 
 * Fitness is calculated by comparing predicted output values with expected values bit by bit and counting number of different bits.
 * 
 * @param predictedValues Output values to compare, each `BitSlice` represents `CGP_BITWIDTH` bits of all data instances for given output
 * @param expectedValues Expected values to compare, each `BitSlice` represents `CGP_BITWIDTH` bits of all data instances for given output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector
 * 
 * @return Fitness value, number of wrong bits (0 = best fitness)
 */
uint32_t CGP::fitnessWrongBits(vector<bitSlice_s> predictedValues, vector<bitSlice_s> expectedValues, uint64_t /* evaluationDataCnt */) {
    uint32_t fitness = 0;

    for (uint32_t o = 0; o < data.n_o; o++) {
        for (uint32_t bfIdx = 0; bfIdx < predictedValues[o].values.size(); bfIdx++) {   // bfIdx = bitfield index
            uint64_t diff = predictedValues[o].values[bfIdx] ^ expectedValues[o].values[bfIdx];

            fitness += popcount(diff);
        }
    }

    return fitness;
}

/**
 * @brief Fitness function calculating number of incorrectly classified data instances (0 = best fitness)
 * 
 * Fitness is calculated by comparing output values with expected values bit by bit and counting number of data instances where at least one output bit is different.
 * 
 * @param predictedValues Output values to compare, each `BitSlice` represents `CGP_BITWIDTH` bits of all data instances for given output
 * @param expectedValues Expected values to compare, each `BitSlice` represents `CGP_BITWIDTH` bits of all data instances for given output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector
 * 
 * @return Fitness value, number of incorrectly classified data instances (0 = best fitness)
 */
uint32_t CGP::fitnessWrongVectors(vector<bitSlice_s> predictedValues, vector<bitSlice_s> expectedValues, uint64_t evaluationDataCnt) {
    uint32_t fitness = 0;
    uint32_t evaluationCnt = (evaluationDataCnt * cgpBitwidth + 63) / 64;
    uint64_t vectorMask = (1ull << cgpBitwidth) - 1;

    for (uint32_t i = 0; i < evaluationCnt; i++) {
        uint64_t differences = 0;

        for (uint32_t o = 0; o < data.n_o; o++) {
            uint64_t outputValue = predictedValues[o].values[i];
            uint64_t expectedValue = expectedValues[o].values[i];

            uint64_t diff = outputValue ^ expectedValue;
            differences |= diff;
        }

        for (unsigned offset = 0; offset < 64; offset += cgpBitwidth) {
            if (((differences >> offset) & vectorMask) != 0) {
                fitness++;
            }
        }
    }

    return fitness;
}

/**
 * @brief Fitness function calculating percentage of incorrectly classified data instances (0 = best fitness)
 * 
 * Fitness is calculated by first using `fitnessWrongVectors` to get number of incorrectly classified data instances and
 * then calculating percentage based on total number of data instances in evaluation data. The goal of this
 * approach is to give the cgp a bit more flexibility to overcome local minima by allowing fluctuations in 
 * incorrectly classified vectors, but still giving a good signal for improvement.
 * 
 * The percentage is intentionaly offseted in a way that only at 0 incorrect vectors function returns 0
 * (the evolution would otherwise stop, even though some vectors are still incorrectly classified).
 * 
 * @param predictedValues Output values to compare, each `BitSlice` represents `CGP_BITWIDTH` bits of all data instances for given output
 * @param expectedValues Expected values to compare, each `BitSlice` represents `CGP_BITWIDTH` bits of all data instances for given output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector and for calculating percentage
 * 
 * @return Fitness value, percentage of incorrectly classified data instances (0 = best fitness)
 */
uint32_t CGP::fitnessPercentageOfWV(vector<bitSlice_s> predictedValues, vector<bitSlice_s> expectedValues, uint64_t evaluationDataCnt) {
    uint32_t fitness = 0;
    uint32_t incorrectVectors = fitnessWrongVectors(predictedValues, expectedValues, evaluationDataCnt);

    fitness = (incorrectVectors * 100 + evaluationDataCnt - 1) / evaluationDataCnt;
    return fitness;
}

/**
 * @brief Primitive mutation strategy that randomly mutates selected number of genes without any restrictions
 * 
 * Function can mutate same gene multiple times, function mutates both active and inactive genes
 * 
 * @return Mutated genotype
 */
genotype_t CGP::mutateAnything() {
    genotype_t offspring = genotypes[0];

    for (uint32_t m = 0; m < μ_g; m++) {
        uint32_t geneIndex = dist_gene(rng);
        mutateGenotype(offspring, geneIndex);
    }

    return offspring;
}

/**
 * @brief Mutation strategy that randomly mutates selected number of genes
 * 
 * Function doesn't mutate same gene multiple times, function mutates both active and inactive genes
 * 
 * @return Mutated genotype
 */
genotype_t CGP::mutateAnyNoDuplicate() {
    genotype_t offspring = genotypes[0];
    set<uint32_t> mutatedGenes;

    while (mutatedGenes.size() < μ_g) {
        mutatedGenes.insert(dist_gene(rng));
    }

    for (uint32_t geneIndex : mutatedGenes) {
        mutateGenotype(offspring, geneIndex);
    }

    return offspring;
}

/**
 * @brief Mutation strategy that randomly mutates selected number of genes until at least one active node is changed
 * 
 * Function doesn't mutate same gene multiple times, function mutates both active and inactive genes, but mutation process
 * is repeated until at least one active node is changed
 * 
 * @return Mutated genotype with at least one active node changed
 */
genotype_t CGP::mutateUntilActiveChanged() {
    genotype_t offspring = genotypes[0];
    set<uint32_t> mutatedGenes;
    set<uint32_t> activeNodes = getActiveNodes(offspring);
    bool activeChanged = false;
    
    while(mutatedGenes.size() < μ_g || !activeChanged) {
        uint32_t geneIndex = dist_gene(rng);
        
        mutatedGenes.insert(geneIndex);
        uint32_t nodeIndex = geneIndex / (1 + FIXED_ARITY);
        if (activeNodes.count(nodeIndex) > 0 || (geneIndex >= columns * rows * (1 + FIXED_ARITY))) { // in active nodes or output gene
            activeChanged = true;
        }
    }

    for (uint32_t geneIndex : mutatedGenes) {
        mutateGenotype(offspring, geneIndex);
    }

    return offspring;
}

/**
 * @brief Mutation strategy that randomly mutates selected number of genes, only from active nodes
 * 
 * Function doesn't mutate same gene multiple times, function mutates only active genes, active genes
 * are not recalculated after each mutation, they are determined once at the beginning of mutation process
 * 
 * @return Mutated genotype with only active genes mutated
 */
genotype_t CGP::mutateOnlyActiveStatic() {
    genotype_t offspring = genotypes[0];
    set<uint32_t> mutatedGenes;
    set<uint32_t> activeNodes = getActiveNodes(offspring);
    vector<uint32_t> activeNodesVec(activeNodes.begin(), activeNodes.end());
    uniform_int_distribution<uint32_t> dist_activeGene(0, (activeNodes.size() * (1 + FIXED_ARITY)) + data.n_o - 1);

    if ((activeNodes.size() * (1 + FIXED_ARITY)) + data.n_o < μ_g) {
        // number of genes to mutate is greater than (activeGeneCnt + n_o), rest of mutated genes will be not active
        
        // insert all active genes
        for (uint32_t m = 0; m < activeNodes.size(); m++) {
            uint32_t nodeIndex = activeNodesVec[m];
            mutatedGenes.insert(nodeIndex * (1 + FIXED_ARITY)); // function gene
            mutatedGenes.insert(nodeIndex * (1 + FIXED_ARITY) + 1); // connection gene 1
            mutatedGenes.insert(nodeIndex * (1 + FIXED_ARITY) + 2); // connection gene 2
        }
        
        // insert output genes
        for (uint32_t o = 0; o < data.n_o; o++) {
            mutatedGenes.insert(columns * rows * (1 + FIXED_ARITY) + o); // output gene
        }

        // rest of the mutated genes will be not active
        while (mutatedGenes.size() < μ_g) {
            mutatedGenes.insert(dist_gene(rng));
        }
    } else {
        while (mutatedGenes.size() < μ_g) {
            uint32_t activeGeneIndex = dist_activeGene(rng);
            uint32_t geneIndex;

            if (activeGeneIndex < activeNodes.size() * (1 + FIXED_ARITY)) {
                uint32_t nodeIndex = activeNodesVec[activeGeneIndex / (1 + FIXED_ARITY)];
                geneIndex = nodeIndex * (1 + FIXED_ARITY) + (activeGeneIndex % (1 + FIXED_ARITY));
            } else {
                // output gene
                geneIndex = columns * rows * (1 + FIXED_ARITY) + (activeGeneIndex - (activeNodes.size() * (1 + FIXED_ARITY)));
            }

            mutatedGenes.insert(geneIndex);
        }
    }

    for (uint32_t geneIndex : mutatedGenes) {
        mutateGenotype(offspring, geneIndex);
    }
    
    return offspring;
}

/**
 * @brief Mutation strategy that randomly mutates selected number genes, only from active nodes
 * 
 * Function doesn't mutate same gene multiple times, function mutates only active genes, active genes
 * are recalculated after each connection/output gene mutation
 * 
 * After testing, this method is so computationally expensive that it doesn't bring any significant improvement in fitness.
 * Time/generation (kc1, -c 100, -r 25, -l 20 -m 0.03): more than hour
 * 
 * Another observation is that due to only mutating active genes, mutation rate has to be significantly lower, otherwise
 * mutations are too disruptive and fitness doesn't improve at all (After initial random search, the cgp cannot find better
 * solution with such high mutation rate)
 * 
 * @return Mutated genotype with only active genes mutated
 */
genotype_t CGP::mutateOnlyActiveUpdating() {
    genotype_t offspring = genotypes[0];
    set<uint32_t> mutatedGenes;
    set<uint32_t> activeNodes;
    vector<uint32_t> activeNodesVec;
    bool recalculateActiveNodes = true;
    uniform_int_distribution<uint32_t> dist_activeGene;

    for (uint32_t m = 0; m < μ_g; m++) {
        if (recalculateActiveNodes) {
            activeNodes = getActiveNodes(offspring);
            activeNodesVec = vector<uint32_t>(activeNodes.begin(), activeNodes.end());
            dist_activeGene = uniform_int_distribution<uint32_t>(0, (activeNodes.size() * (1 + FIXED_ARITY)) + data.n_o - 1);
            recalculateActiveNodes = false;
        }

        uint32_t geneIndex;

        do {
            uint32_t activeGeneIndex = dist_activeGene(rng);

            if (activeGeneIndex < activeNodes.size() * (1 + FIXED_ARITY)) {
                if (activeGeneIndex % (1 + FIXED_ARITY) == 0) {
                    // function gene
                    uint32_t nodeIndex = activeNodesVec[activeGeneIndex / (1 + FIXED_ARITY)];
                    geneIndex = nodeIndex * (1 + FIXED_ARITY);
                } else {
                    // connection gene
                    recalculateActiveNodes = true;
                    uint32_t nodeIndex = activeNodesVec[activeGeneIndex / (1 + FIXED_ARITY)];
                    geneIndex = nodeIndex * (1 + FIXED_ARITY) + (activeGeneIndex % (1 + FIXED_ARITY));
                }
            } else {
                // output gene
                recalculateActiveNodes = true;
                geneIndex = columns * rows * (1 + FIXED_ARITY) + (activeGeneIndex - (activeNodes.size() * (1 + FIXED_ARITY)));
            }
        } while (mutatedGenes.count(geneIndex) > 0);

        mutatedGenes.insert(geneIndex);
        mutateGenotype(offspring, geneIndex);
    }

    return offspring;
}

/**
 * @brief Returns set of active nodes in given genotype
 * 
 * Primary inputs are not included in the resulting set
 * 
 * @param g Genotype to analyze
 * 
 * @return Set of active node indices in given genotype
 */
set<uint32_t> CGP::getActiveNodes(const genotype_t& g) const {
    set<uint32_t> activeNodes;

    for (uint32_t o = 0; o < data.n_o; o++) {
        uint32_t outputGeneIndex = columns * rows * (1 + FIXED_ARITY) + o;
        uint32_t outputConnection = g[outputGeneIndex];

        if (outputConnection >= data.n_i) {
            uint32_t nodeIndex = outputConnection - data.n_i;
            findActiveNodes(g, activeNodes, nodeIndex);
        }
    }

    return activeNodes;
}

/**
 * @brief Evaluates given genotype and returns output evaluations (predicted values) together with their expected values
 * 
 * Evaluation is optimized by only evaluating active nodes, recursive search is used for finding active nodes, evaluation
 * is then run sequentially (active node values can be reused).
 * 
 * @param g Genotype to evaluate
 * @param evaluationData Evaluation data to evaluate on, vector of `BitSlice`, where each `BitSlice` represents `CGP_BITWIDTH` bits of all data instances for given input/output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector
 * 
 * @return Struct with two vectors of bitSlices containing predicted values and correct (expected) values
 */
outputEvaluations_s CGP::getOutputEvaluations(const genotype_t& g, const vector<bitSlice_s>& evaluationData, uint64_t evaluationDataCnt) const {
    uint32_t totalBits = evaluationDataCnt * cgpBitwidth;
    uint32_t evaluationCnt = (totalBits + 63) / 64; // number of bitfields in bitslice vector to evaluate
    uint32_t tailBits = totalBits % 64;

    outputEvaluations_s evaluations {
        .predictedValues = vector<bitSlice_s>(data.n_o, bitSlice_s{.sliceName = "predictedValues", .values = vector<uint64_t>(evaluationCnt, 0)}),
        .expectedValues = vector<bitSlice_s>(data.n_o, bitSlice_s{.sliceName = "expectedValues", .values = vector<uint64_t>(evaluationCnt, 0)})
    };

    map<uint32_t, uint64_t> activeNodeValues; // node index -> value
    set<uint32_t> activeNodes = getActiveNodes(g);

    for (uint32_t i = 0; i < evaluationCnt; i++) {
        // fill input values
        for (uint32_t input = 0; input < data.n_i; input++) {
            activeNodeValues[input] = evaluationData[input].values[i];
        }

        // evaluate active nodes in order
        for (uint32_t nodeIndex : activeNodes) {
            uint32_t funcGeneIndex = nodeIndex * (1 + FIXED_ARITY);
            uint32_t funcGene = g[funcGeneIndex];
            uint32_t connGene1 = g[funcGeneIndex + 1];
            uint32_t connGene2 = g[funcGeneIndex + 2];

            uint64_t val1 = activeNodeValues[connGene1];
            uint64_t val2 = activeNodeValues[connGene2];
            activeNodeValues[nodeIndex + data.n_i] = lut[funcGene]->compute(val1, val2); 
        }

        for (uint32_t o = 0; o < data.n_o; o++) {
            uint32_t outputGeneIndex = columns * rows * (1 + FIXED_ARITY) + o;
            uint32_t outputConnection = g[outputGeneIndex];

            uint64_t predictedValue = activeNodeValues[outputConnection];
            uint64_t expectedValue = evaluationData[data.n_i + o].values[i];

            // cut out irrelevant bits (last data vector case)
            if (i == evaluationCnt - 1 && tailBits != 0) {
                uint64_t mask = (1ull << tailBits) - 1;

                predictedValue &= mask;
                expectedValue &= mask;
            }

            evaluations.predictedValues[o].values[i] = predictedValue;
            evaluations.expectedValues[o].values[i] = expectedValue;
        }
    }

    return evaluations;
}

/**
 * @brief Evaluates fitness of given genotype on given evaluation data using provided fitness function
 * 
 * Function is generic, so that it can be used for both training and test data with different fitness functions.
 * 
 * @param g Genotype to evaluate
 * @param evaluationData Evaluation data to evaluate on, vector of `BitSlice`, where each `BitSlice` represents `CGP_BITWIDTH` bits of all data instances for given input/output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector
 * @param fitnessFunc Fitness function to use for calculating fitness value from output and expected values
 * 
 * @return Fitness value calculated by provided fitness function
 */
uint32_t CGP::evaluateFitness(const genotype_t& g, const vector<bitSlice_s>& evaluationData, uint64_t evaluationDataCnt, fitnessCb_t fitnessFunc) {
    outputEvaluations_s evaluations = getOutputEvaluations(g, evaluationData, evaluationDataCnt);

    return (this->*fitnessFunc)(evaluations.predictedValues, evaluations.expectedValues, evaluationDataCnt);
}

/**
 * @brief Generates initial population of genotypes with random values
 */
void CGP::generateInitialPopulation() {
    for (uint32_t i = 0; i < 1 + populationCnt; i++) {
        // initialize genotype[i]
        genotype_t g;

        // nodes
        for (uint32_t j = 0; j < columns * rows; j++) {
            g.push_back(getRndFunctionGene());
            g.push_back(getRndConnectionGene(j / rows)); // connection gene 1
            g.push_back(getRndConnectionGene(j / rows)); // connection gene 2
        }
        // outputs
        for (uint32_t j = 0; j < data.n_o; j++) {
            g.push_back(getRndOutputGene());
        }

        genotypes[i] = g;
    }
}

/**
 * @brief Generates offspring genotypes by mutating parent genotype using selected mutation strategy
 */
void CGP::generateOffspring() {
    for (uint32_t i = 1; i <= populationCnt; i++) {
        genotypes[i] = (this->*mutationStrategy)();
    }
}

/**
 * @brief Selects fittest genotype and promotes it to be the new parent for the next generation
 */
bool CGP::selectFittest() {
    uint32_t bestFitness = topFitness;
    vector<uint32_t> bestChildren;

    // evaluate offspring fitness
    for (uint32_t i = 1; i < 1 + populationCnt; i++) {
        uint32_t fitness = evaluateFitness(genotypes[i], data.trainingData, data.trainingDataCnt, this->fitnessFunction);

        if (fitness < bestFitness) {
            bestFitness = fitness;
            bestChildren.clear();
        }

        if (fitness == bestFitness) {
            bestChildren.push_back(i);
        }
    }

    if (!bestChildren.empty()) {
        uint32_t winner = bestChildren.front();

        // not necessary due to uniform randomness in offspring generation (mutation function)
        if (bestChildren.size() > 1) {
            uniform_int_distribution<uint32_t> pick(0, bestChildren.size() - 1);
            winner = bestChildren[pick(rng)];
        }

        genotypes[0] = genotypes[winner];
        topFitness = bestFitness;
    }

    return topFitness == 0;
}

/**
 * @brief Decodes bitValue and returns value in range 0 - outputClassCnt (= K + 1)
 * 
 * @param bitValue value to decode
 * 
 * @returns Valid index to confusion matrix, if the value is valid, returns classIdx, otherwise returns outputClassCnt (last class idx (outputClassCnt - 1) + 1)
 */
uint32_t CGP::getCMIndex(uint64_t bitValue) const {
    uint32_t classIdx = bitValue;

    if (data.outputEncoding == ONE_HOT) {
        if (!has_single_bit(bitValue)) {
            return data.outputClassCnt;
        }

        uint32_t idx = bitValue;
        classIdx = 0;
        while (idx > 1) {
            idx >>= 1;
            ++classIdx;
        }
    } else if (data.outputEncoding == GRAY_CODE) {
        for (uint64_t shifted = bitValue >> 1; shifted != 0; shifted >>= 1) {
            classIdx ^= shifted;
        }
    }

    if (classIdx >= data.outputClassCnt) {
        return data.outputClassCnt;
    }
    
    return static_cast<uint32_t>(classIdx);
}

/**
 * @brief Fills given confusion matrix with data from given model evaluation on given data
 * 
 * IMPORTANT: Function isn't generic - given confusion matrix must be initialized with `this->data.outputClassCnt`.
 * This is necessary, because the helper `function getCMIndex()` uses exactly this value to decode the bitValue.
 * Not adhering to this will produce invalid confusion matrix or lead to out of bounds access.
 * 
 * @param g Genotype to evaluate
 * @param evaluationData Data on which the model is evaluated
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector
 * @param matrix Confusion matrix to fill, must be initialized with k = this->data.outputClassCnt
 */
void CGP::evaluateModelOnData(const genotype_t& g, const vector<bitSlice_s>& evaluationData, uint64_t evaluationDataCnt, ConfusionMatrix& matrix) const {
    outputEvaluations_s evaluations = getOutputEvaluations(g, evaluationData, evaluationDataCnt);

    uint32_t bitfieldAddress = 0;   // address of uint64_t in the bitslice
    uint32_t bitOffset = 0;         // address of currently evaluated bit in the uint64_t inside bitslice 
    
    for (uint32_t i = 0; i < evaluationDataCnt; i++) {
        bitfieldAddress = i / (64 / cgpBitwidth);           // if the bitwidth is 4, then we only want to divide by 16, because only 16 samples are in that bitfield
        bitOffset = (i % (64 / cgpBitwidth)) * cgpBitwidth; // the offset will be in multiples of cgpBitwidth and we offset only (64 / cgpBitwidth) times (0 - 15 for example), then we are in the next bitfield

        uint64_t predictedValue = 0;
        uint64_t expectedValue = 0;

        // build single output value (both predicted and expected) from the bitSlices
        for (size_t b = 0; b < data.n_o; b++) {
            uint32_t bitwidthMask = (1ull << cgpBitwidth) - 1;
            predictedValue |= ((evaluations.predictedValues[b].values[bitfieldAddress] >> bitOffset) & bitwidthMask) << (b * cgpBitwidth);
            expectedValue |= ((evaluations.expectedValues[b].values[bitfieldAddress] >> bitOffset) & bitwidthMask) << (b * cgpBitwidth);
        }

        uint32_t predValIdx = getCMIndex(predictedValue);
        uint32_t expcValIdx = getCMIndex(expectedValue);

        matrix[expcValIdx][predValIdx] += 1;
    }
}

void CGP::getModelMetrics() {
    testDataMetrics.clear();
    trainingDataMetrics.clear();
    DatasetMetrics.clear();

    evaluateModelOnData(genotypes[0], data.testData, data.testDataCnt, testDataMetrics);
    evaluateModelOnData(genotypes[0], data.trainingData, data.trainingDataCnt, trainingDataMetrics);
    DatasetMetrics += testDataMetrics + trainingDataMetrics; // data are disjoint, thus we can add the matrices together to get metrics for the whole dataset
}

/**
 * @brief Main evolutionary loop of CGP, runs the evolution process until solution is found or generation limit is reached
 */
void CGP::run() {
    generateInitialPopulation();

    // evaluate initial parent (not evalutated in selectFittest())
    topFitness = evaluateFitness(genotypes[0], data.trainingData, data.trainingDataCnt, this->fitnessFunction);
    bool solutionFound = selectFittest();
    // debug
    DEBUG_PRINT("Initial top fitness: " << topFitness);

    // 1 + λ evolutionary algorithm
    uint64_t generation = 0;

    while (!solutionFound && generation < generationCnt) {
        // debug
        #ifdef DEBUG
        if (generation % 1000 == 0) {
            DEBUG_PRINT("Generation " << generation << ", top fitness: " << topFitness);
        }
        #endif
        generateOffspring();

        // debug
        #ifdef DEBUG
            uint32_t prevBestFitness = topFitness;
        #endif

        solutionFound = selectFittest();

        // debug
        #ifdef DEBUG
        if (topFitness < prevBestFitness) {
            DEBUG_PRINT("Generation " << generation << ", new best fitness: " << topFitness);
        }
        #endif

        generation++;
    }

    getModelMetrics();
    activeNodeCnt = getActiveNodes(genotypes[0]).size();
}

/**
 * @brief Returns overall accuracy for give dataset scope
 */
double CGP::getAccuracy(DatasetScope scope) const {
    switch(scope) {
        case TRAINING:
            return trainingDataMetrics.getAccuracy();
        case TEST:
            return testDataMetrics.getAccuracy();
        default:
            return DatasetMetrics.getAccuracy();
    }
}

/**
 * @brief Returns accuracy for all dataset scopes in a struct
 */
ModelAccuracy_s CGP::getAccuracy() const {
    ModelAccuracy_s accuracies = {
        .training = trainingDataMetrics.getAccuracy(),
        .test = testDataMetrics.getAccuracy(),
        .whole = DatasetMetrics.getAccuracy()
    };

    return accuracies;
}

/**
 * @brief Returns precision for all classes and dataset scopes in a struct
 */
ModelPrecision_s CGP::getPrecision() const {
    ModelPrecision_s classPrecisions;

    for (uint32_t cls = 0; cls < data.outputClassCnt; cls++) {
        classPrecisions.training.push_back(trainingDataMetrics.getClassPrecision(cls));
        classPrecisions.test.push_back(testDataMetrics.getClassPrecision(cls));
        classPrecisions.whole.push_back(DatasetMetrics.getClassPrecision(cls));
    }

    return classPrecisions;
}

/**
 * @brief Returns recall for all classes and dataset scopes in a struct
 */
ModelRecall_s CGP::getRecall() const {
    ModelRecall_s classRecalls;

    for (uint32_t cls = 0; cls < data.outputClassCnt; cls++) {
        classRecalls.training.push_back(trainingDataMetrics.getClassRecall(cls));
        classRecalls.test.push_back(testDataMetrics.getClassRecall(cls));
        classRecalls.whole.push_back(DatasetMetrics.getClassRecall(cls));
    }

    return classRecalls;
}

/**
 * @brief Returns F1 score for all classes and dataset scopes in a struct
 */
ModelF1_s CGP::getF1() const {
    ModelF1_s classF1s;

    for (uint32_t cls = 0; cls < data.outputClassCnt; cls++) {
        classF1s.training.push_back(trainingDataMetrics.getClassF1(cls));
        classF1s.test.push_back(testDataMetrics.getClassF1(cls));
        classF1s.whole.push_back(DatasetMetrics.getClassF1(cls));
    }

    return classF1s;
}

/**
 * @brief Calculates number of transistors in evolved genotype
 * 
 * Transistor count for each gate are defined in `logicGate.hpp` and in class constructors
 * 
 * @return Total number of transistors in circuit represented by evolved genotype
 */
uint32_t CGP::getTransistorCnt() const {
    const genotype_t& g = genotypes[0];
    uint32_t transistorCnt = 0;
    set<uint32_t> activeNodes = getActiveNodes(g);

    for (uint32_t nodeIndex : activeNodes) {
        uint32_t funcGeneIndex = nodeIndex * (1 + FIXED_ARITY);
        uint32_t funcGene = g[funcGeneIndex];

        transistorCnt += lut[funcGene]->getTransistorCnt();
    }

    return transistorCnt;
}

/**
 * @brief Calculates count of each type of gate in evolved genotype
 * 
 * @return Map from gate name to count of that gate in circuit represented by evolved genotype
 */
map<string, uint32_t> CGP::getGateCnt() const {
    const genotype_t& g = genotypes[0];
    map<string, uint32_t> gateCnt;
    for (LogicGate * gate : lut) {
        gateCnt[gate->getName()] = 0;
    }
    set<uint32_t> activeNodes = getActiveNodes(g);

    for (uint32_t nodeIndex : activeNodes) {
        uint32_t funcGeneIndex = nodeIndex * (1 + FIXED_ARITY);
        uint32_t funcGene = g[funcGeneIndex];
        string funcName = lut[funcGene]->getName();

        gateCnt[funcName]++;
    }

    return gateCnt;
}

/**
 * @brief Calculates chip area of circuit represented by evolved genotype
 * 
 * @return Total chip area of circuit represented by evolved genotype
 */
double CGP::getChipArea() const {
    const genotype_t& g = genotypes[0];
    double area = 0.0;
    set<uint32_t> activeNodes = getActiveNodes(g);

    for (uint32_t nodeIndex : activeNodes) {
        uint32_t funcGeneIndex = nodeIndex * (1 + FIXED_ARITY);
        uint32_t funcGene = g[funcGeneIndex];

        area += lut[funcGene]->getChipArea();
    }

    return area;
}

/**
 * @brief Generates .ch file representing evolved circuit in format compatible with cgpviewer.exe
 * 
 * Generated .ch file is saved into `results/chFiles` directory (if not present, it is created)
 * 
 * NOTE: cgpviewer.exe is internal FIT VUT tool for visualizing cgp genotypes
 * NOTE: gate are not mapped to specific gates in cgpviewer.exe, due to ADD gate not being supported in cgpviewer.exe
 */
void CGP::generateChFile(const RunSettings_s& runSettings, double runTime, uint32_t runID) const {
    stringstream accStream;
    accStream << fixed << setprecision(2) << (testDataMetrics.getAccuracy() * 100.0);
    string accStr = accStream.str();
    replace(accStr.begin(), accStr.end(), '.', '-');

    string dirName = "results/chFiles";
    filesystem::create_directories(dirName);

    // file name format: results/chFiles/cgp_<runStartTime>_<runID>_<accuracy>.ch
    string fileName = dirName + "/cgp" + getUniqueStr() + "_" + to_string(runID) + "_" + accStr + ".ch";
    ofstream chFile(fileName);

    chFile << "# Dataset: " << runSettings.datasetFilePath << "\n";
    chFile << "# General settings: " << "\n";
    // chFile << "#   threadCnt=" << runSettings.threadCnt << "\n";
    chFile << "#   seed=" << runSettings.seed << "\n";
    chFile << "#   cgpBitwidth=" << runSettings.cgpBitwidth << "\n";
    chFile << "# DataConverter config: " << "\n";
    chFile << "#   trainingDataRatio=" << runSettings.trainingDataRatio << "\n";
    chFile << "#   maxBitsPerInput=" << runSettings.maxBitsPerInput << "\n";
    chFile << "#   maxBitsPerOutput=" << runSettings.maxBitsPerOutput << "\n";
    chFile << "#   inputEncodMode=" << getEncodingModeName(runSettings.inputEncodMode) << "\n";
    chFile << "#   inputThresMode=" << getThresholdModeName(runSettings.inputThresMode) << "\n";
    chFile << "#   outputEncodMode=" << getEncodingModeName(runSettings.outputEncodMode) << "\n";
    chFile << "#   outputThresMode=" << getThresholdModeName(runSettings.outputThresMode) << "\n";
    chFile << "# CGP config: " << "\n";
    chFile << "#   populationCnt=" << populationCnt << "\n";
    chFile << "#   generationCnt=" << generationCnt << "\n";
    chFile << "#   columns=" << columns << "\n";
    chFile << "#   rows=" << rows << "\n";
    chFile << "#   levelsBack=" << levelsBack << "\n";
    chFile << "#   mutationRate=" << runSettings.mutationRate << "\n";
    chFile << "#   mutationStrategy=" << getMutationStrategyName(runSettings.mutationStrategy) << "\n";
    chFile << "#   fitnessFunction=" << getFitnessFunctionName(runSettings.fitnessFunction) << "\n";
    chFile << "# Run results: " << "\n";
    chFile << "#   run time: ";
    printFormatedTime(chFile, runTime); chFile << "\n";
    chFile << "#   accuracy: " << fixed << setprecision(2) << (testDataMetrics.getAccuracy() * 100.0) << " %\n";
    chFile << "#   top fitness: " << topFitness << "\n";
    chFile << "#   active nodes: " << activeNodeCnt << "\n";
    chFile << "#   transistor count: " << getTransistorCnt() << "\n";
    chFile << "#   gate count: " << "\n";
    map<string, uint32_t> gateCnt = getGateCnt();
    for (const auto& [gateName, count] : gateCnt) {
        chFile << "#     " << gateName << ": " << count << "\n";
    }
    chFile << "#   chip area: " << getChipArea() << " μm^2\n";
    chFile << "#   model metrics:\n";
    chFile << "#     test data:    accuracy=" << fixed << setprecision(2) << to_string(testDataMetrics.getAccuracy()) << "\n";
    for (uint32_t cls = 0; cls < data.outputClassCnt; cls++) {
        chFile << "#       class " << to_string(cls) << ": ";
        chFile << "precision=" << fixed << setprecision(2) << to_string(testDataMetrics.getClassPrecision(cls)) << ", ";
        chFile << "recall=" << fixed << setprecision(2) << to_string(testDataMetrics.getClassRecall(cls)) << ", ";
        chFile << "F1=" << fixed << setprecision(2) << to_string(testDataMetrics.getClassF1(cls)) << "\n";
    }
    chFile << "#     training data:    accuracy=" << fixed << setprecision(2) << to_string(trainingDataMetrics.getAccuracy()) << "\n";
    for (uint32_t cls = 0; cls < data.outputClassCnt; cls++) {
        chFile << "#       class " << to_string(cls) << ": ";
        chFile << "precision=" << fixed << setprecision(2) << to_string(trainingDataMetrics.getClassPrecision(cls)) << ", ";
        chFile << "recall=" << fixed << setprecision(2) << to_string(trainingDataMetrics.getClassRecall(cls)) << ", ";
        chFile << "F1=" << fixed << setprecision(2) << to_string(trainingDataMetrics.getClassF1(cls)) << "\n";
    }
    chFile << "#     whole dataset:    accuracy=" << fixed << setprecision(2) << to_string(DatasetMetrics.getAccuracy()) << "\n";
    for (uint32_t cls = 0; cls < data.outputClassCnt; cls++) {
        chFile << "#       class " << to_string(cls) << ": ";
        chFile << "precision=" << fixed << setprecision(2) << to_string(DatasetMetrics.getClassPrecision(cls)) << ", ";
        chFile << "recall=" << fixed << setprecision(2) << to_string(DatasetMetrics.getClassRecall(cls)) << ", ";
        chFile << "F1=" << fixed << setprecision(2) << to_string(DatasetMetrics.getClassF1(cls)) << "\n";
    }

    // input names
    chFile << "#%i ";
    for (uint32_t i = 0; i < data.n_i; i++) {
        bitSlice_s input = data.trainingData[i];
        chFile << input.sliceName;
        if (i < data.n_i - 1) {
            chFile << ",";
        }
    }
    chFile << "\n";

    // output names
    chFile << "#%o ";
    for (uint32_t o = data.n_i; o < data.n_i + data.n_o; o++) {
        bitSlice_s output = data.trainingData[o];
        chFile << output.sliceName;
        if (o < data.n_i + data.n_o - 1) {
            chFile << ",";
        }
    }
    chFile << "\n";

    set<uint32_t> activeNodes = getActiveNodes(genotypes[0]);
    // "{%d,%d,%d,%d,%d,%d,%d}"
    chFile << "{" << data.n_i << "," << data.n_o << "," << columns << "," << rows << "," << FIXED_ARITY << "," << levelsBack << "," << activeNodes.size() << "}";

    // nodes
    for (uint32_t i = 0; i < columns * rows; i++) {
        uint32_t nodeIndex = i * (1 + FIXED_ARITY);
        uint32_t funcGene = genotypes[0][nodeIndex];    // TODO gate mapping for cgpviewer.exe
        uint32_t connGene1 = genotypes[0][nodeIndex + 1];
        uint32_t connGene2 = genotypes[0][nodeIndex + 2];

        chFile << "([" << (data.n_i + i) << "]" << connGene1 << "," << connGene2 << "," << funcGene << ")";
    }

    // outputs
    chFile << "(";
    for (uint32_t o = 0; o < data.n_o; o++) {
        uint32_t outputGeneIndex = columns * rows * (1 + FIXED_ARITY) + o;
        uint32_t outputConnection = genotypes[0][outputGeneIndex];

        chFile << outputConnection;
        if (o < data.n_o - 1) {
            chFile << ",";
        }
    }
    chFile << ")";

    chFile.close();
}