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

#include "cgp.hpp"
#include "dataset/datasetParser.hpp"
#include "debugPrints.hpp"

using namespace std;


CGP::CGP(uint32_t columns, uint32_t rows, uint32_t levelsBack) : n_c(columns), n_r(rows), l(levelsBack), rng(random_device{}()) {}


bool CGP::init() {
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

    μ_g = static_cast<uint32_t>(MUTATION_RATE * (n_c * n_r * (1 + FIXED_ARITY) + n_o));
    cout << "Mutation rate: " << MUTATION_RATE << ", genes to mutate per generation: " << μ_g << endl;
    if (μ_g == 0) {
        cerr << "ERROR: Mutation rate too low, no genes will be mutated per generation" << endl;
        return false;
    }

    return true;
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

void CGP::generateInitialPopulation() {
    for (int i = 0; i < 1 + LAMBDA; i++) {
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

void CGP::generateOffspring() {
    for (int i = 1; i < LAMBDA; i++) {
        genotype[i] = mutate(genotype[0]);
    }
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

uint32_t CGP::evaluateFitness(const genotype_t& g) {
    // optimization:
    // - only active nodes evaluated
    // - recursive search for active nodes
    // - then sequential evaluation - values can be reused (x recursive would reevaluate same node multiple times)
    uint32_t fitness = 0;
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

    // evaluate fitness
    uint32_t evaluationCnt = data[0].size(); // TODO find better way to do this
    for (uint32_t i = 0; i < evaluationCnt; i++) {
        // fill input values
        for (uint32_t input = 0; input < n_i; input++) {
            activeNodeValues[input] = data[input][i];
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

        // compare outputs and calculate fitness(number of wrong bits, 0 = best fitness)
        for (uint32_t o = 0; o < n_o; o++) {
            uint32_t outputGeneIndex = n_c * n_r * (1 + FIXED_ARITY) + o;
            uint32_t outputConnection = g[outputGeneIndex];

            uint64_t outputValue = activeNodeValues[outputConnection];
            uint64_t expectedValue = data[n_i + o][i];

            // cut out irrelevant bits (last data vector case)
            if (i == evaluationCnt - 1) {
                uint64_t relevantBits = n_data_rows % 64;
                uint64_t shift = 64 - relevantBits;

                outputValue = (outputValue << shift) >> shift;
                expectedValue = (expectedValue << shift) >> shift;
            }

            uint64_t diff = outputValue ^ expectedValue;
            /*
            cout << "Output " << o << endl;
            cout << "  outputValue   = " << bitset<64>(outputValue) << endl;
            cout << "  expectedValue = " << bitset<64>(expectedValue) << endl;
            cout << "  diff          = " << bitset<64>(diff) << endl;*/

            while (diff > 0) {
                fitness += (diff & 1ULL);
                diff >>= 1;
            }
        }
    }

    return fitness;
}

bool CGP::selectFittest() {
    uint32_t bestFitness = 0;
    int bestIndex = 0;

    for (int i = 0; i < 1 + LAMBDA; i++) {
        uint32_t fitness = evaluateFitness(genotype[i]);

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

void CGP::run() {
    generateInitialPopulation();

    selectFittest();

    // 1 + λ evolutionary algorithm
    long generation = 0;
    bool solutionFound = false;

    while (!solutionFound && generation < MAX_GENERATIONS) {
        if (generation % 1000 == 0) {
            cout << "Generation " << generation << ", top fitness: " << topFitness << endl;
        }
        generateOffspring();

        solutionFound = selectFittest();

        generation++;
    }

    if (solutionFound) {
        cout << "Solution found in generation " << generation << endl;
    } else {
        cout << "Maximum number of generations reached (" << MAX_GENERATIONS << "), solution not found" << endl;
        cout << "Top fitness: " << topFitness << endl;
    }
}





void CGP::getResult() {
    for (size_t i = 0; i < genotype[0].size(); i++) {
        cout << genotype[0][i] << " ";
    }
}