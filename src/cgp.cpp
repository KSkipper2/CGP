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

#include "cgp.hpp"
#include "datasetParser.hpp"
#include "debugPrints.hpp"
#include "resultPrinter.hpp"
#include "datasetParser.hpp"
#include "argParser.hpp"
#include "fileHandler.hpp"
#include "helperFunctions.hpp"

using namespace std;


CGP::CGP(CGPConfig config, CGPData& cgpData, uint32_t seed) :  data(cgpData), topFitness(numeric_limits<uint32_t>::max()), rng(seed) {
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

    uint32_t bitwidth = config.cgpBitwidth;
    if (bitwidth == 0 || bitwidth > MAX_CGP_BITWIDTH) { // 64 % bitdwidth != 0
        cerr << "WARNING: CGP bitwidth should be between 1 and " << MAX_CGP_BITWIDTH << ", setting to default value " << DEFAULT_CGP_BITWIDTH << endl;
        bitwidth = DEFAULT_CGP_BITWIDTH;
    }

    lut = {
        new AndGate(bitwidth),          // AND
        new OrGate(bitwidth),           // OR
        new XorGate(bitwidth),          // XOR
        // new NandGate(bitwidth),         // NAND
        // new NorGate(bitwidth),          // NOR
        // new XnorGate(bitwidth),         // XNOR
        new BufGate(bitwidth),         // BUF A
        new NotGate(bitwidth),         // NOT A
        new AddGate(bitwidth)          // ADD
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
 * Fitness is calculated by comparing output values with expected values bit by bit and counting number of different bits.
 * 
 * @param outputValues Output values to compare, each `BitSlice` represents `CGP_BITWIDTH` bit of all data instances for given output
 * @param expectedValues Expected values to compare, each `BitSlice` represents `CGP_BITWIDTH` bit of all data instances for given output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector
 * 
 * @return Fitness value, number of wrong bits (0 = best fitness)
 */
uint32_t CGP::fitnessWrongBits(vector<bitSlice_s> outputValues, vector<bitSlice_s> expectedValues, uint64_t evaluationDataCnt) {
    uint32_t fitness = 0;
    uint32_t evaluationCnt = (evaluationDataCnt + 63) / 64;

    for (uint32_t o = 0; o < data.n_o; o++) {
        for (uint32_t i = 0; i < evaluationCnt; i++) {
            uint64_t outputValue = outputValues[o].values[i];
            uint64_t expectedValue = expectedValues[o].values[i];

            // cut out irrelevant bits (last data vector case)
            if (i == evaluationCnt - 1) {
                uint64_t relevantBits = evaluationDataCnt % 64;
                uint64_t shift = 64 - relevantBits;

                outputValue = (outputValue << shift) >> shift;
                expectedValue = (expectedValue << shift) >> shift;
            }

            uint64_t diff = outputValue ^ expectedValue;

            while (diff > 0) {
                fitness += (diff & 1ULL);
                diff >>= 1;
            }
        }
    }

    return fitness;
}

/**
 * @brief Fitness function calculating number of incorrectly classified data instances (0 = best fitness)
 * 
 * Fitness is calculated by comparing output values with expected values bit by bit and counting number of data instances where at least one output bit is different.
 * 
 * @param outputValues Output values to compare, each `BitSlice` represents `CGP_BITWIDTH` bit of all data instances for given output
 * @param expectedValues Expected values to compare, each `BitSlice` represents `CGP_BITWIDTH` bit of all data instances for given output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector
 * 
 * @return Fitness value, number of incorrectly classified data instances (0 = best fitness)
 */
uint32_t CGP::fitnessWrongVectors(vector<bitSlice_s> outputValues, vector<bitSlice_s> expectedValues, uint64_t evaluationDataCnt) {
    uint32_t fitness = 0;
    uint32_t evaluationCnt = (evaluationDataCnt + 63) / 64;

    for (uint32_t i = 0; i < evaluationCnt; i++) {
        uint64_t incorrectOutputVectors = 0;

        for (uint32_t o = 0; o < data.n_o; o++) {
            uint64_t outputValue = outputValues[o].values[i];
            uint64_t expectedValue = expectedValues[o].values[i];

            // cut out irrelevant bits (last data vector case)
            if (i == evaluationCnt - 1) {
                uint64_t relevantBits = evaluationDataCnt % 64;
                uint64_t shift = 64 - relevantBits;

                outputValue = (outputValue << shift) >> shift;
                expectedValue = (expectedValue << shift) >> shift;
            }

            uint64_t diff = outputValue ^ expectedValue;
            incorrectOutputVectors |= diff;
        }

        while (incorrectOutputVectors > 0) {
            fitness += (incorrectOutputVectors & 1ULL);
            incorrectOutputVectors >>= 1;
        }
    }

    return fitness;
}

/**
 * @brief Fitness function calculating percentage of incorrectly classified data instances (0 = best fitness)
 * 
 * Fitness is calculated by first using `fitness2` to get number of incorrectly classified data instances and
 * then calculating percentage based on total number of data instances in evaluation data. The goal of this
 * approach is to give the cgp a bit more flexibility to overcome local minima by allowing fluctuations in 
 * incorrectly classified vectors, but still giving a good signal for improvement
 * 
 * @param outputValues Output values to compare, each `BitSlice` represents `CGP_BITWIDTH` bit of all data instances for given output
 * @param expectedValues Expected values to compare, each `BitSlice` represents `CGP_BITWIDTH` bit of all data instances for given output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector and for calculating percentage
 * 
 * @return Fitness value, percentage of incorrectly classified data instances (0 = best fitness)
 */
uint32_t CGP::fitnessPercentageOfWV(vector<bitSlice_s> outputValues, vector<bitSlice_s> expectedValues, uint64_t evaluationDataCnt) {
    uint32_t fitness = 0;
    uint32_t incorrectVectors = fitnessWrongVectors(outputValues, expectedValues, evaluationDataCnt);

    fitness = (incorrectVectors * 100) / evaluationDataCnt;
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
 * @brief Evaluates fitness of given genotype on given evaluation data using provided fitness function
 * 
 * Function is generic, so that it can be used for both training and test data with different fitness functions.
 * 
 * Evaluation is optimized by only evaluating active nodes, recursive search for active nodes and then sequential
 * evaluation of active nodes (values can be reused).
 * 
 * @param g Genotype to evaluate
 * @param evaluationData Evaluation data to evaluate on, vector of `BitSlice`, where each `BitSlice` represents `CGP_BITWIDTH` bit of all data instances for given input/output
 * @param evaluationDataCnt Number of data instances in evaluation data, needed for cutting out irrelevant bits in last data vector
 * @param fitnessFunc Fitness function to use for calculating fitness value from output and expected values
 * 
 * @return Fitness value calculated by provided fitness function
 */
uint32_t CGP::evaluateFitness(const genotype_t& g, const vector<bitSlice_s>& evaluationData, uint64_t evaluationDataCnt, fitnessCb_t fitnessFunc) {
    map<uint32_t, uint64_t> activeNodeValues; // node index -> value
    set<uint32_t> activeNodes = getActiveNodes(g);  

    uint32_t evaluationCnt = (evaluationDataCnt + 63) / 64;
    vector<bitSlice_s> outputValues(data.n_o, bitSlice_s{.sliceName = "outputValues", .values = vector<uint64_t>(evaluationCnt, 0)});
    vector<bitSlice_s> expectedValues(data.n_o, bitSlice_s{.sliceName = "expectedValues", .values = vector<uint64_t>(evaluationCnt, 0)});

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

            uint64_t outputValue = activeNodeValues[outputConnection];
            uint64_t expectedValue = evaluationData[data.n_i + o].values[i];

            // cut out irrelevant bits (last data vector case)
            if (i == evaluationCnt - 1) {
                uint64_t relevantBits = evaluationDataCnt % 64;
                uint64_t shift = 64 - relevantBits;

                outputValue = (outputValue << shift) >> shift;
                expectedValue = (expectedValue << shift) >> shift;
            }

            outputValues[o].values[i] = outputValue;
            expectedValues[o].values[i] = expectedValue;
        }
    }

    return (this->*fitnessFunc)(outputValues, expectedValues, evaluationDataCnt);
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
    for (uint32_t i = 1; i < populationCnt; i++) {
        genotypes[i] = (this->*mutationStrategy)();
    }
}

/**
 * @brief Selects fittest genotype and promotes it to be the new parent for the next generation
 */
bool CGP::selectFittest() {
    int bestIndex = 0;

    // evaluate offspring fitness
    for (uint32_t i = 1; i < 1 + populationCnt; i++) {
        uint32_t fitness = evaluateFitness(genotypes[i], data.trainingData, data.trainingDataCnt, this->fitnessFunction);

        if (fitness < topFitness) {
            topFitness = fitness;
            bestIndex = i;
        }
    }

    genotypes[0] = genotypes[bestIndex];

    return topFitness == 0;
}

/**
 * @brief Fills `accuracy` and `incorrectTestVectorCnt` members
 * 
 * Fills `accuracy` member with accuracy of best genotype on test data and `incorrectTestVectorCnt` with number of incorrectly classified test data instances
 */
void CGP::assessAccuracy() {
    incorrectTestVectorCnt = evaluateFitness(genotypes[0], data.testData, data.testDataCnt, &CGP::fitnessWrongVectors);
    accuracy = 1.0 - static_cast<double>(incorrectTestVectorCnt) / data.testDataCnt;

    // uint32_t incorrectTrainingVectors = evaluateFitness(genotypes[0], data.trainingData, data.trainingDataCnt, fitnessWrongVectors);
    // incorrectVectors = incorrectTrainingVectors + incorrectTestVectors;

    // cout << "Test accuracy: " << accuracy * 100.0 << "% (" << incorrectTestVectors << " incorrect vectors out of " << data.testDataCnt << ")" << endl;
    // cout << "Number of all incorrect vectors (training + test data): " << incorrectVectors << "/" << data.trainingDataCnt + data.testDataCnt << endl;
}

/**
 * @brief Main evolutionary loop of CGP, runs the evolution process until solution is found or generation limit is reached
 */
void CGP::run() {
    generateInitialPopulation();

    // evaluate initial parent (not evalutated in selectFittest())
    topFitness = evaluateFitness(genotypes[0], data.trainingData, data.trainingDataCnt, this->fitnessFunction);
    selectFittest();
    // debug
    DEBUG_PRINT("Initial top fitness: " << topFitness);

    // 1 + λ evolutionary algorithm
    uint64_t generation = 0;
    bool solutionFound = false;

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

    assessAccuracy();
    activeNodeCnt = getActiveNodes(genotypes[0]).size();
}

/**
 * @brief Prints all cgp parameters and its resulting genotype
 * 
 * @param saveToFilePath If not empty, results will be appended to file at given path, otherwise printed to console
 * @param dataset Dataset used for evolution, needed for printing dataset parameters
 * @param dcConfig Data converter configuration used for evolution, needed for printing data conversion parameters
 * @param attributeThresholds Attribute thresholds used for evolution, needed for printing thresholds
 * @param cgpConfig CGP configuration used for evolution, needed for printing CGP parameters
 * @param evolutionTime Time taken for evolution, needed for printing evolution time
 */
void CGP::getResult(string saveToFilePath, const Dataset& dataset, const DataConverterConfig& dcConfig, AttributeThresholds& attributeThresholds, const CGPConfig& cgpConfig, double evolutionTime) {
    ofstream fileStream;
    ostream* outStream;

    if (!saveToFilePath.empty()) {
        fileStream.open(saveToFilePath, ios::app);
        if (!fileStream) {
            cerr << "ERROR: Could not open file for writing results: " << saveToFilePath << endl;
            return;
        }
        outStream = &fileStream;
    } else {
        outStream = &cout;
    }

    *outStream << "Dataset: " << dataset.name << "\n";
    *outStream << "  Attributes: " << dataset.attribs.size() << "\n";
    *outStream << "  Instances: " << data.trainingDataCnt + data.testDataCnt << "\n";
    *outStream << "    Training:Test data ratio: " << dcConfig.trainingDataRatio << ":" << 100 - dcConfig.trainingDataRatio << "\n";
    *outStream << "    Training data instances: " << data.trainingDataCnt << "\n";
    *outStream << "    Test data instances: " << data.testDataCnt << "\n";
    *outStream << "  Data conversion:" << "\n";
    *outStream << "    Input encoding mode: " << getEncodingModeName(dcConfig.inputEncodMode) << "\n";
    *outStream << "    Input threshold mode: " << getThresholdModeName(dcConfig.inputThresMode) << "\n";
    *outStream << "    Output encoding mode: " << getEncodingModeName(dcConfig.outputEncodMode) << "\n";
    *outStream << "    Output threshold mode: " << getThresholdModeName(dcConfig.outputThresMode) << "\n";
    *outStream << "    Thresholds:" << "\n";
    for (size_t i = 0; i < attributeThresholds.size() - 1; i++) {
        threshold_s& thres = attributeThresholds[i];
        *outStream << "      Input attribute " << (i + 1) << ": ";
        if (!thres.values.empty()) {
            for (size_t t = 0; t < thres.values.size(); t++) {
                *outStream << thres.values[t];
                if (t < thres.values.size() - 1) {
                    *outStream << ", ";
                }
            }
            *outStream << "\n";
        } else if (dataset.attribs[i].type == NOMINAL) {
            for (size_t v = 0; v < dataset.attribs[i].nominalValues.size(); v++) {
                *outStream << dataset.attribs[i].nominalValues[v];
                if (v < dataset.attribs[i].nominalValues.size() - 1) {
                    *outStream << ", ";
                }
            }
            *outStream << "\n";
        }
    }
    *outStream << "      Output attribute: ";
    threshold_s& thres = attributeThresholds.back();
    if (!thres.values.empty()) {
        for (size_t t = 0; t < thres.values.size(); t++) {
            *outStream << thres.values[t];
            if (t < thres.values.size() - 1) {
                *outStream << ", ";
            }
        }
    } else if (dataset.attribs.back().type == NOMINAL) {
        for (size_t v = 0; v < dataset.attribs.back().nominalValues.size(); v++) {
            *outStream << dataset.attribs.back().nominalValues[v];
            if (v < dataset.attribs.back().nominalValues.size() - 1) {
                *outStream << ", ";
            }
        }
    }
    *outStream << "\n";
    *outStream << "  CGP parameters:" << "\n";
    *outStream << "    Columns: " << columns << "\n";
    *outStream << "    Rows: " << rows << "\n";
    *outStream << "    Levels back: " << levelsBack << "\n";
    *outStream << "    Mutation rate: " << cgpConfig.mutationRate << " (genes to mutate per generation: " << μ_g << ")" << "\n";
    *outStream << "    Input bits: " << data.n_i << "\n";
    *outStream << "    Output bits: " << data.n_o << "\n";
    *outStream << "  Evolution:" << "\n";
    *outStream << "    Generations: " << generationCnt << "\n";
    *outStream << "    Population size: " << populationCnt << "\n";
    *outStream << "    Time: " << evolutionTime << "\n";
    *outStream << "  Results:" << "\n";
    *outStream << "    Top fitness: " << topFitness << "\n";
    *outStream << "    Accuracy: " << accuracy << " %" << "\n";
    uint32_t incorrectVectors = incorrectTestVectorCnt;
    incorrectVectors += evaluateFitness(genotypes[0], data.trainingData, data.trainingDataCnt, &CGP::fitnessWrongVectors);
    *outStream << "    Incorrectly classified vectors: " << incorrectVectors << "/" << data.trainingDataCnt + data.testDataCnt << "\n";
    *outStream << "\n";
    *outStream << "Genotype:" << "\n" << "\n";

    printGenotype(outStream);

    *outStream << "\n" << endl;

    if (fileStream.is_open()) {
        fileStream.close();
    }
}

/**
 * @brief Function prints final evolved genotype in original form (inactive node are omited, but node indices are not changed)
 * 
 * @param outStream Output stream to print to (if empty, defaults to cout)
 */
void CGP::printGenotype(ostream* outStream) {
    uint32_t graphRows = rows > data.n_o ? rows + 1 : data.n_o + 1;
    uint32_t graphColumns = columns + 2;
    ResultPrinter printer(graphRows, graphColumns);
    genotype_t& g = genotypes[0];
    
    set<uint32_t> activeNodes;
    
    for (uint32_t o = 0; o < data.n_o; o++) {
        uint32_t outputGeneIndex = columns * rows * (1 + FIXED_ARITY) + o;
        uint32_t outputConnection = g[outputGeneIndex];
        
        if (outputConnection >= data.n_i) {
            uint32_t nodeIndex = outputConnection - data.n_i;
            findActiveNodes(g, activeNodes, nodeIndex);
        }
    }

    printer[0][0] = make_unique<BlankTile>("_________");
    for (uint32_t c = 0; c < columns; c++) {
        printer[0][c + 1] = make_unique<ColumnTile>(c);
    }
    for (uint32_t r = 0; r < rows; r++) {
        printer[r + 1][0] = make_unique<RowTile>(r);
    }

    for (uint32_t nodeIndex : activeNodes) {
        uint32_t funcGeneIndex = nodeIndex * (1 + FIXED_ARITY);
        uint32_t funcGene = g[funcGeneIndex];
        uint32_t connGene1 = g[funcGeneIndex + 1];
        uint32_t connGene2 = g[funcGeneIndex + 2];

        printer[nodeIndex % rows + 1][nodeIndex / rows + 1] = make_unique<NodeTile>(connGene1, connGene2, lut[funcGene]->getName(), data.n_i + nodeIndex);
    }

    for (uint32_t o = 0; o < data.n_o; o++) {
        uint32_t outputGeneIndex = columns * rows * (1 + FIXED_ARITY) + o;
        uint32_t outputConnection = g[outputGeneIndex];

        printer[o + 1][columns - 1] = make_unique<OutputTile>(o, outputConnection);
    }

    printer.print(outStream);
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
    accStream << fixed << setprecision(2) << (accuracy * 100.0);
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
    printFormatedTime(chFile, runTime);
    chFile << "#   accuracy: " << fixed << setprecision(2) << (accuracy * 100.0) << " %\n";
    chFile << "#   top fitness: " << topFitness << "\n";
    chFile << "#   active nodes: " << activeNodeCnt << "\n";
    chFile << "#   transistor count: " << getTransistorCnt() << "\n";
    chFile << "#   gate count: " << "\n";
    map<string, uint32_t> gateCnt = getGateCnt();
    for (const auto& [gateName, count] : gateCnt) {
        chFile << "#     " << gateName << ": " << count << "\n";
    }
    chFile << "#   chip area: " << getChipArea() << " μm^2\n";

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