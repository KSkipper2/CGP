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

#include "cgp.hpp"
#include "dataset/datasetParser.hpp"
#include "debugPrints.hpp"
#include "resultPrinter.hpp"
#include "dataset/datasetParser.hpp"
#include "argParser.hpp"

using namespace std;


CGP::CGP(uint32_t columns, uint32_t rows, uint32_t levelsBack, CGPData& cgpData) : n_c(columns), n_r(rows), l(levelsBack), data(cgpData), topFitness(numeric_limits<uint32_t>::max()), rng(random_device{}()) {}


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
    if (nodeColumn >= l) {
        uint32_t totalRange = n_i + l * n_r; // primary inputs + nodes in l previous columns
    
        uniform_int_distribution<uint32_t> dist_c(0, totalRange - 1);
        uint32_t rndVal = dist_c(rng);
        
        // Map back to actual gene value
        if (rndVal < n_i) {
            return rndVal;
        } else {
            // inputs + offset to levels back  + (generated random value - input offset)
            // n_i    + (nodeColumn - l) * n_r + rndVal - n_i
            // = (nodeColumn - l) * n_r + rndVal
            return (nodeColumn - l) * n_r + rndVal;
        }
    } else {
        uniform_int_distribution<uint32_t> dist_c(0, n_i + nodeColumn * n_r - 1);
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
uint32_t CGP::fitnessWrongBits(vector<BitSlice> outputValues, vector<BitSlice> expectedValues, uint64_t evaluationDataCnt) {
    uint32_t fitness = 0;
    uint32_t evaluationCnt = (evaluationDataCnt + 63) / 64;

    for (uint32_t o = 0; o < n_o; o++) {
        for (uint32_t i = 0; i < evaluationCnt; i++) {
            uint64_t outputValue = outputValues[o][i];
            uint64_t expectedValue = expectedValues[o][i];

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
uint32_t CGP::fitnessWrongVectors(vector<BitSlice> outputValues, vector<BitSlice> expectedValues, uint64_t evaluationDataCnt) {
    uint32_t fitness = 0;
    uint32_t evaluationCnt = (evaluationDataCnt + 63) / 64;

    for (uint32_t i = 0; i < evaluationCnt; i++) {
        uint64_t incorrectOutputVectors = 0;

        for (uint32_t o = 0; o < n_o; o++) {
            uint64_t outputValue = outputValues[o][i];
            uint64_t expectedValue = expectedValues[o][i];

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
uint32_t CGP::fitnessPercentageOfWV(vector<BitSlice> outputValues, vector<BitSlice> expectedValues, uint64_t evaluationDataCnt) {
    uint32_t fitness = 0;
    uint32_t incorrectVectors = fitnessWrongVectors(outputValues, expectedValues, evaluationDataCnt);

    fitness = (incorrectVectors * 100) / evaluationDataCnt;
    return fitness;
}

genotype_t CGP::mutate(const genotype_t& parent) {
    genotype_t offspring = parent;

    for (uint32_t m = 0; m < μ_g; m++) {
        uniform_int_distribution<uint32_t> dist_gene(0, parent.size() - 1);
        uint32_t geneIndex = dist_gene(rng);

        // TODO current implementation may select same gene multiple times for mutation, wrong?
        if (geneIndex < n_c * n_r * (1 + FIXED_ARITY)) {
            // function or connection gene
            uint32_t nodeIndex = geneIndex / (1 + FIXED_ARITY);
            uint32_t geneType = geneIndex % (1 + FIXED_ARITY);

            if (geneType == 0) {
                // function gene
                // cout << "Mutated function gene of node " << nodeIndex << " from " << offspring[geneIndex];
                offspring[geneIndex] = getRndFunctionGene();
                // cout << " to " << offspring[geneIndex] << endl;
            } else {
                // connection gene
                // cout << "Mutated connection gene " << geneType << " of node " << nodeIndex << " from " << offspring[geneIndex];
                offspring[geneIndex] = getRndConnectionGene(nodeIndex / n_r);
                // cout << " to " << offspring[geneIndex] << endl;
            }
        } else {
            // output gene
            // cout << "Mutated output gene " << (geneIndex - n_c * n_r * (1 + FIXED_ARITY)) << " from " << offspring[geneIndex];
            offspring[geneIndex] = getRndOutputGene();
            // cout << " to " << offspring[geneIndex] << endl;
        }
    }

    return offspring;
}

void CGP::findActiveNodes(const genotype_t& g, set<uint32_t>& activeNodes, uint32_t nodeIndex) {
    activeNodes.insert(nodeIndex);

    uint32_t connGene1 = g[nodeIndex * (1 + FIXED_ARITY) + 1];
    uint32_t connGene2 = g[nodeIndex * (1 + FIXED_ARITY) + 2];

    if (connGene1 >= n_i) {
        uint32_t inputNodeIndex = connGene1 - n_i;
        findActiveNodes(g, activeNodes, inputNodeIndex);
    }
    if (connGene2 >= n_i) {
        uint32_t inputNodeIndex = connGene2 - n_i;
        findActiveNodes(g, activeNodes, inputNodeIndex);
    }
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
uint32_t CGP::evaluateFitness(const genotype_t& g, const vector<BitSlice>& evaluationData, uint64_t evaluationDataCnt, fitnessCb_t fitnessFunc) {
    map<uint32_t, uint64_t> activeNodeValues; // node index -> value
    set<uint32_t> activeNodes;

    for (uint32_t o = 0; o < n_o; o++) {
        uint32_t outputGeneIndex = n_c * n_r * (1 + FIXED_ARITY) + o;
        uint32_t outputConnection = g[outputGeneIndex];

        if (outputConnection >= n_i) {
            uint32_t nodeIndex = outputConnection - n_i;
            findActiveNodes(g, activeNodes, nodeIndex);
        }
    }

    uint32_t evaluationCnt = (evaluationDataCnt + 63) / 64;
    vector<BitSlice> outputValues(n_o, BitSlice(evaluationCnt));
    vector<BitSlice> expectedValues(n_o, BitSlice(evaluationCnt));

    for (uint32_t i = 0; i < evaluationCnt; i++) {
        // fill input values
        for (uint32_t input = 0; input < n_i; input++) {
            activeNodeValues[input] = evaluationData[input][i];
        }

        // evaluate active nodes in order
        for (uint32_t nodeIndex : activeNodes) {
            uint32_t funcGeneIndex = nodeIndex * (1 + FIXED_ARITY);
            uint32_t funcGene = g[funcGeneIndex];
            uint32_t connGene1 = g[funcGeneIndex + 1];
            uint32_t connGene2 = g[funcGeneIndex + 2];

            uint64_t val1 = activeNodeValues[connGene1];
            uint64_t val2 = activeNodeValues[connGene2];
            activeNodeValues[nodeIndex + n_i] = lut[funcGene](val1, val2); 
        }

        for (uint32_t o = 0; o < n_o; o++) {
            uint32_t outputGeneIndex = n_c * n_r * (1 + FIXED_ARITY) + o;
            uint32_t outputConnection = g[outputGeneIndex];

            uint64_t outputValue = activeNodeValues[outputConnection];
            uint64_t expectedValue = evaluationData[n_i + o][i];

            // cut out irrelevant bits (last data vector case)
            if (i == evaluationCnt - 1) {
                uint64_t relevantBits = evaluationDataCnt % 64;
                uint64_t shift = 64 - relevantBits;

                outputValue = (outputValue << shift) >> shift;
                expectedValue = (expectedValue << shift) >> shift;
            }

            outputValues[o][i] = outputValue;
            expectedValues[o][i] = expectedValue;
        }
    }

    return (this->*fitnessFunc)(outputValues, expectedValues, evaluationDataCnt);
}

void CGP::generateInitialPopulation() {
    for (int i = 0; i < 1 + DEFAULT_POPULATION_CNT; i++) {
        // initialize genotype[i]
        genotype_t g;

        // nodes
        for (uint32_t j = 0; j < n_c * n_r; j++) {
            g.push_back(getRndFunctionGene());
            g.push_back(getRndConnectionGene(j / n_r)); // connection gene 1
            g.push_back(getRndConnectionGene(j / n_r)); // connection gene 2
        }
        // outputs
        for (uint32_t j = 0; j < n_o; j++) {
            g.push_back(getRndOutputGene());
        }

        genotype[i] = g;
    }
}

void CGP::generateOffspring() {
    for (int i = 1; i < DEFAULT_POPULATION_CNT; i++) {
        genotype[i] = mutate(genotype[0]);
    }
}

bool CGP::selectFittest() {
    uint32_t bestFitness = 0;
    int bestIndex = 0;

    for (int i = 0; i < 1 + DEFAULT_POPULATION_CNT; i++) {
        uint32_t fitness = evaluateFitness(genotype[i], data.trainingData, data.trainingDataCnt, fitnessWrongVectors);

        if (i == 0 || fitness < bestFitness) {
            bestFitness = fitness;
            bestIndex = i;
        }
    }

    genotype[0] = genotype[bestIndex];

    // cout << "Best fitness in generation: " << bestFitness << endl;
    topFitness = bestFitness;
    return bestFitness == 0;
}

void CGP::assessAccuracy() {
    uint32_t incorrectTestVectors = evaluateFitness(genotype[0], data.testData, data.testDataCnt, fitnessWrongVectors);
    accuracy = 1.0 - static_cast<double>(incorrectTestVectors) / data.testDataCnt;

    // Fitness evaluated one more time to get number of incorrect vectors, in case other fitness function was used during evolution
    incorrectTrainingVectors = evaluateFitness(genotype[0], data.trainingData, data.trainingDataCnt, fitnessWrongVectors);
    
    cout << "Test accuracy: " << accuracy * 100.0 << "% (" << incorrectTestVectors << " incorrect vectors out of " << data.testDataCnt << ")" << endl;
    cout << "Number of all incorrect vectors (training + test data): " << incorrectTrainingVectors + incorrectTestVectors << "/" << data.trainingDataCnt + data.testDataCnt << endl;
}

bool CGP::init(double mutationRate) {
    n_i = data.n_i;
    n_o = data.n_o;

    // fill LUT
    lut = {
        [](uint64_t a, uint64_t b) { return a & b; },          // AND
        [](uint64_t a, uint64_t b) { return a | b; },          // OR
        [](uint64_t a, uint64_t b) { return a ^ b; },          // XOR
        // [](uint64_t a, uint64_t b) { return ~(a & b); },       // NAND
        // [](uint64_t a, uint64_t b) { return ~(a | b); },       // NOR
        // [](uint64_t a, uint64_t b) { return ~(a ^ b); },       // XNOR
        [](uint64_t a, uint64_t b) { return a; },              // BUF A
        // [](uint64_t a, uint64_t b) { return b; },              // BUF B
        [](uint64_t a, uint64_t b) { return ~a; },             // NOT A
        // [](uint64_t a, uint64_t b) { return ~b; }              // NOT B
    };

    n_f = lut.size();

    dist_f = uniform_int_distribution<uint32_t>(0, n_f - 1);
    dist_o = uniform_int_distribution<uint32_t>(0, n_i + n_c * n_r - 1);

    μ_g = static_cast<uint32_t>(mutationRate * (n_c * n_r * (1 + FIXED_ARITY) + n_o));
    cout << "Mutation rate: " << mutationRate << ", genes to mutate per generation: " << μ_g << endl;
    if (μ_g == 0) {
        cerr << "ERROR: Mutation rate too low, no genes will be mutated per generation" << endl;
        return false;
    }

    return true;
}

void CGP::run() {
    generateInitialPopulation();

    selectFittest();
    // debug
    DEBUG_PRINT("Initial top fitness: " << topFitness);

    // 1 + λ evolutionary algorithm
    long generation = 0;
    bool solutionFound = false;

    while (!solutionFound && generation < DEFAULT_GENERATION_CNT) {
        // debug
        #ifdef DEBUG
        if (generation % 1000 == 0) {
            DEBUG_PRINT("Generation " << generation << ", top fitness: " << topFitness);
        }
        #endif
        generateOffspring();

        // debug
        uint32_t prevBestFitness = topFitness;

        solutionFound = selectFittest();

        // debug
        #ifdef DEBUG
        if (topFitness < prevBestFitness) {
            DEBUG_PRINT("New best fitness: " << topFitness << " in generation " << generation);
        }
        #endif

        generation++;
    }

    if (solutionFound) {
        cout << "Solution found in generation " << generation << endl;
    } else {
        cout << "Maximum number of generations reached (" << DEFAULT_GENERATION_CNT << "), solution not found" << endl;
        cout << "Top fitness: " << topFitness << endl;
    }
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
    string ic = (dcConfig.inputEncodMode == BINARY) ? "BINARY" : (dcConfig.inputEncodMode == GRAY_CODE) ? "GRAY_CODE" : "ONE_HOT";
    string it = (dcConfig.inputThresMode == QUANTIZATION) ? "QUANTIZATION" : "QUANTILES";
    string oc = (dcConfig.outputEncodMode == BINARY) ? "BINARY" : (dcConfig.outputEncodMode == GRAY_CODE) ? "GRAY_CODE" : "ONE_HOT";
    string ot = (dcConfig.outputThresMode == QUANTIZATION) ? "QUANTIZATION" : "QUANTILES";
    *outStream << "    Input encoding mode: " << ic << "\n";
    *outStream << "    Input threshold mode: " << it << "\n";
    *outStream << "    Output encoding mode: " << oc << "\n";
    *outStream << "    Output threshold mode: " << ot << "\n";
    *outStream << "    Thresholds:" << "\n";
    for (size_t i = 0; i < dataset.attribs.size(); i++) {
        threshold& thres = attributeThresholds.inputThresholds[i];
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
    threshold& thres = attributeThresholds.outputThreshold;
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
    *outStream << "    Columns: " << n_c << "\n";
    *outStream << "    Rows: " << n_r << "\n";
    *outStream << "    Levels back: " << l << "\n";
    *outStream << "    Mutation rate: " << cgpConfig.mutationRate << " (genes to mutate per generation: " << μ_g << ")" << "\n";
    *outStream << "    Input bits: " << n_i << "\n";
    *outStream << "    Output bits: " << n_o << "\n";
    *outStream << "  Evolution:" << "\n";
    *outStream << "    Generations: " << DEFAULT_GENERATION_CNT << "\n";
    *outStream << "    Population size: " << (1 + DEFAULT_POPULATION_CNT) << "\n";
    *outStream << "    Time: " << evolutionTime << "\n";
    *outStream << "  Results:" << "\n";
    *outStream << "    Top fitness: " << topFitness << "\n";
    *outStream << "    Accuracy: " << accuracy << " %" << "\n";
    *outStream << "    Incorrectly classified vectors: " << incorrectTrainingVectors << "/" << data.trainingDataCnt + data.testDataCnt << "\n";
    *outStream << "\n";
    *outStream << "Genotype:" << "\n" << "\n";

    printGenotype(outStream);

    *outStream << "\n" << endl;

    if (fileStream.is_open()) {
        fileStream.close();
    }
}

static string getFuncName(uint32_t funcGene) {
    switch (funcGene) {
        case 0: return "AND";
        case 1: return "OR";
        case 2: return "XOR";
        // case 3: return "NAND";
        // case 4: return "NOR";
        // case 5: return "XNOR";
        case 3: return "BUF A";
        // case 7: return "BUF B";
        case 4: return "NOT A";
        // case 9: return "NOT B";
        default: return "UNKNOWN";
    }
}

/**
 * @brief Function prints final evolved genotype in original form (inactive node are omited, but node indices are not changed)
 * 
 * @param outStream Output stream to print to (if empty, defaults to cout)
 */
void CGP::printGenotype(ostream* outStream) {
    uint32_t rows = n_r > n_o ? n_r + 1 : n_o + 1;
    uint32_t columns = n_c + 2;
    ResultPrinter printer(rows, columns);
    genotype_t& g = genotype[0];
    
    set<uint32_t> activeNodes;
    
    for (uint32_t o = 0; o < n_o; o++) {
        uint32_t outputGeneIndex = n_c * n_r * (1 + FIXED_ARITY) + o;
        uint32_t outputConnection = g[outputGeneIndex];
        
        if (outputConnection >= n_i) {
            uint32_t nodeIndex = outputConnection - n_i;
            findActiveNodes(g, activeNodes, nodeIndex);
        }
    }

    printer[0][0] = make_unique<BlankTile>("_________");
    for (uint32_t c = 0; c < n_c; c++) {
        printer[0][c + 1] = make_unique<ColumnTile>(c);
    }
    for (uint32_t r = 0; r < n_r; r++) {
        printer[r + 1][0] = make_unique<RowTile>(r);
    }

    for (uint32_t nodeIndex : activeNodes) {
        uint32_t funcGeneIndex = nodeIndex * (1 + FIXED_ARITY);
        uint32_t funcGene = g[funcGeneIndex];
        uint32_t connGene1 = g[funcGeneIndex + 1];
        uint32_t connGene2 = g[funcGeneIndex + 2];

        printer[nodeIndex % n_r + 1][nodeIndex / n_r + 1] = make_unique<NodeTile>(connGene1, connGene2, getFuncName(funcGene), n_i + nodeIndex);
    }

    for (uint32_t o = 0; o < n_o; o++) {
        uint32_t outputGeneIndex = n_c * n_r * (1 + FIXED_ARITY) + o;
        uint32_t outputConnection = g[outputGeneIndex];

        printer[o + 1][columns - 1] = make_unique<OutputTile>(o, outputConnection);
    }

    printer.print(outStream);
}