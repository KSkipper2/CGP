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
#include "debugPrints.hpp"

using namespace std;


CGP::CGP(uint32_t columns, uint32_t rows, uint32_t levelsBack) : n_c(columns), n_r(rows), l(levelsBack), rng(random_device{}()) {}

/**
 * @brief Returnes maximum number of unique values that can be represented on `maxBits` with selected encoding mode 
 * 
 * If incorrect encoding mode is provided, 0 is returned
 * 
 * @param mode Encoding mode
 * @param maxBits Number of bits available for encoding
 * 
 * @return Maximum number of unique values for given encoding mode on `maxBits` bits
 */
uint32_t maxValueCnt(EncodingMode mode, uint32_t maxBits) {
    switch (mode) {
        case BINARY:
        case GRAY_CODE:
            return (1 << maxBits);
        case ONE_HOT:
            return maxBits;
        default:
            return 0;
    }
}

/**
 * @brief Counts number of unique integer values in dataset for given attribute index
 * 
 * For optimization purposes, function stops counting when maximum number of unique values
 * for given encoding mode is reached (additional counting brings no additional value)
 * 
 * @param dataset Dataset characteristics
 * @param attributeIndex Index of attribute to analyze, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param mode Encoding mode
 * 
 * @return Number of unique integer values for given attribute
 */
uint32_t integerValueCnt(const DatasetCharacteristics& dataset, uint32_t attributeIndex, EncodingMode mode) {
    uint32_t maxBits = attributeIndex != dataset.attribs.size() - 1 ? MAX_BITS_PER_INPUT : MAX_BITS_PER_OUTPUT;
    uint32_t maxValues = maxValueCnt(mode, maxBits);
    set<long long> uniqueValues;

    for (const Data& dataRow : dataset.data) {
        const dataValue& val = dataRow.values[attributeIndex];
        uniqueValues.insert(val.integerValue);

        if (uniqueValues.size() >= maxValues) {
            break;
        }
    }

    return uniqueValues.size();
}

/**
 * @brief Determines number of unique values and bits needed for encoding for given attribute
 * 
 * @param dataset Dataset characteristics
 * @param attributeIndex Index of attribute to analyze, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param mode Encoding mode
 * @param valueCnt Output parameter, number of unique values
 * @param bitsNeeded Output parameter, number of bits needed for encoding
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool getValueCnt(const DatasetCharacteristics& dataset, uint32_t attributeIndex, EncodingMode mode, uint32_t& valueCnt, uint32_t& bitsNeeded) {
    uint32_t values;
    uint32_t bits;

    uint32_t maxBits = attributeIndex != dataset.attribs.size() - 1 ? MAX_BITS_PER_INPUT : MAX_BITS_PER_OUTPUT;

    Attribute attrib = dataset.attribs[attributeIndex];

    switch (attrib.type) {
        case NUMERIC:
        case REAL:
            if (attrib.maxValue - attrib.minValue < 1e-9) {
                // only one unique value // TODO look more into this (real valueCnt?)
                values = 1;
                bits = 1;
            } else {
                values = maxValueCnt(mode, maxBits);
                bits = maxBits;
            }

            break;
        case INTEGER:
            values = integerValueCnt(dataset, attributeIndex, mode);
            if (mode == ONE_HOT) {
                bits = values;
            } else {
                bits = 1;
                while (static_cast<uint32_t>(1 << bits) < values) {
                    bits++;
                }
            }
            break;
        case NOMINAL: 
            values = attrib.nominalValues.size();
            
            if (mode == ONE_HOT) {
                bits = values;
            } else {
                bits = 1;
                while (static_cast<uint32_t>(1 << bits) < values) {
                    bits++;
                }
            }

            if (bits > maxBits) {
                cerr << "ERROR: Number of nominal attribute values (" << values << ") exceeds maximum number of bits per input for selected encoding (" << MAX_BITS_PER_INPUT << ")" << endl;
                return false;
            }
            break;
        default:
            cerr << "ERROR: Unsupported attribute type" << endl;
            return false;
    }

    valueCnt = values;
    bitsNeeded = bits;
    return true;
}

/**
 * @brief Generates threshold values for given attribute based on selected threshold mode
 * 
 * @param dataset Dataset characteristics
 * @param attributeIndex Index of attribute to generate thresholds for, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param thresholdMode Selected threshold mode (only QUANTIZATION and QUANTILES are supported, analyzing function should be called before and return one of these modes) // TODO maybe another enum?
 * @param thresholdCnt Number of thresholds to generate
 * @param resultThreshold Output parameter, generated thresholds
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool getThresholds(const DatasetCharacteristics& dataset, uint32_t attributeIndex, ThresholdMode thresholdMode, uint32_t thresholdCnt,  threshold& resultThreshold) {
    resultThreshold.values.clear();
    Attribute attrib = dataset.attribs[attributeIndex];

    switch (thresholdMode) {
        case QUANTIZATION: {
            if (attrib.type == NOMINAL) {
                // no thresholds needed
                return true;
            }

            double step = (attrib.maxValue - attrib.minValue) / (thresholdCnt + 1);
            for (uint32_t i = 1; i <= thresholdCnt; i++) {
                resultThreshold.values.push_back(attrib.minValue + i * step);
            }

            break;
        }
        case QUANTILES: {
            if (attrib.type == NOMINAL) {
                // no thresholds needed
                return true;
            }

            long dataCnt = dataset.data.size(); // dataCnt <= threshcount?

            int quantiles = thresholdCnt + 1;
            int valuesPerQuantile = dataCnt / quantiles;
            uint32_t remainder = dataCnt % quantiles;
            
            // First 'remainder' quantiles have (baseSize + 1) elements
            // Remaining quantiles have 'baseSize' elements
            // Thresholds are averages between last element of quantile and first element of next quantile

            int index = 0;
            AttributeType attrType = dataset.attribs[attributeIndex].type;

            for (uint32_t i = 0; i < thresholdCnt; i++) {
                int currQuantileSize = (i < remainder) ? (valuesPerQuantile + 1) : valuesPerQuantile;
                index += currQuantileSize;

                double val1;
                double val2;

                if (attrType == NUMERIC) {
                    val1 = dataset.data[index - 1].values[attributeIndex].numericValue;
                    val2 = dataset.data[index].values[attributeIndex].numericValue;
                } else if (attrType == REAL) {
                    val1 = dataset.data[index - 1].values[attributeIndex].realValue;
                    val2 = dataset.data[index].values[attributeIndex].realValue;
                } else {
                    // INTEGER
                    val1 = static_cast<double>(dataset.data[index - 1].values[attributeIndex].integerValue);
                    val2 = static_cast<double>(dataset.data[index].values[attributeIndex].integerValue);
                }
                
                resultThreshold.values.push_back((val1 + val2) / 2.0);
            }

            break;
        }
        default:
            cerr << "ERROR: Unsupported threshold mode for threshold generation (only QUANTIZATION and QUANTILES are supported)" << endl;
            return false;
    }

    return true;
}

/**
 * @brief Converts single attribute to CGP input/output representation
 * 
 * Generated result threshold is empty if 1. attribute is nominal or 2. attribute has only one unique value, meaning no thresholds can be generated
 * 
 * @param dataset Dataset characteristics
 * @param attributeIndex Index of attribute to convert
 * @param encodingMode Selected encoding mode
 * @param thresholdMode Selected threshold mode
 * @param resultThreshold Output parameter, generated thresholds for attribute
 * 
 * @return Number of bits needed for encoding the attribute
 * @return 0 if error occurs
 */
uint32_t convertArgument(const DatasetCharacteristics& dataset, uint32_t attributeIndex, EncodingMode encodingMode, ThresholdMode thresholdMode, threshold& resultThreshold) {
    if (attributeIndex >= dataset.attribs.size()) {
        cerr << "ERROR: Attribute index out of range" << endl;
        return 0;
    }
    
    uint32_t bitsNeeded = 0;
    uint32_t valueCnt = 0;

    if (!getValueCnt(dataset, attributeIndex, encodingMode, valueCnt, bitsNeeded)) {
        return 0;
    }

    if (bitsNeeded == 0 || valueCnt == 0) {
        return 0;
    }

    if (!getThresholds(dataset, attributeIndex, thresholdMode, valueCnt - 1, resultThreshold)) {
        return 0;
    }

    return bitsNeeded;
}

/**
 * @brief Loops through all input attributes (0 - n-2, expecting last attribute to be output) and converts them according to selected encoding and threshold modes
 * 
 * Function fills `inputThresholds` vector with generated thresholds for each input attribute
 * 
 * @param dataset Dataset characteristics
 * @param inputThresholds Output parameter, vector of thresholds for each input attribute
 * @param inputEncodMode Selected encoding mode for inputs
 * @param inputThresMode Selected threshold mode for inputs
 * 
 * @return Number of bits needed for encoding all input attributes
 * @return 0 if error occurs
 */
uint32_t convertInputs(const DatasetCharacteristics& dataset, vector<threshold>& inputThresholds, EncodingMode inputEncodMode, ThresholdMode inputThresMode) {
    uint32_t bitsNeeded = 0;

    for (size_t i = 0; i < dataset.attribs.size() - 1; i++) { // excluding output attribute (last one will be .size() - 2)
        threshold inputThreshold;
        
        uint32_t inputBits = convertArgument(dataset, i, inputEncodMode, inputThresMode, inputThreshold);
        if (inputBits == 0) {
            return 0;
        }

        inputThresholds.push_back(inputThreshold);
        bitsNeeded += inputBits;
    }

    return bitsNeeded;
}

/**
 * @brief Converts output attribute (last attribute in dataset) to CGP output representation
 * 
 * Conversion is done according to selected encoding and threshold modes (Nominal attribute and ONE_HOT encoding is advised and expected)
 * 
 * @param dataset Dataset characteristics
 * @param outputThreshold Output parameter, generated thresholds for output attribute
 * @param outputEncodMode Selected encoding mode for output
 * @param outputThresMode Selected threshold mode for output
 * 
 * @return Number of bits needed for encoding output attribute
 * @return 0 if error occurs
 */
uint32_t convertOutputs(const DatasetCharacteristics& dataset, threshold& outputThreshold, EncodingMode outputEncodMode, ThresholdMode outputThresMode) {
    ThresholdMode mode;
    // function expects only QUANTIZATION or QUANTILES modes
    // other than that, output threshold shouldn't be relevant, as output is expected to be nominal attribute
    if (outputThresMode == AUTO) {
        mode = QUANTILES;
    } else {
        mode = outputThresMode;
    }

    return convertArgument(dataset, dataset.attribs.size() - 1, outputEncodMode, mode, outputThreshold);
}

bool CGP::convertData(const DatasetCharacteristics& dataset, const vector<threshold>& thresholds, EncodingMode inputEncodMode, EncodingMode outputEncodMode) {
    // prepare data structure
    uint64_t bitsToStoreDataRow = n_i + n_o;
    for (uint64_t i = 0; i < bitsToStoreDataRow; i++) {
        vector<uint64_t> row;
        size_t vecSize = (dataset.data.size() + 63) / 64;
        for (size_t j = 0; j < vecSize; j++) {
            row.push_back(0);
        }
        data.push_back(row);
    }

    // convert data
    for (size_t r = 0; r < dataset.data.size(); r++) {
        const Data& dataRow = dataset.data[r];
        uint32_t bitIndex = 0;

        for (size_t attrIndex = 0; attrIndex < dataset.attribs.size(); attrIndex++) {
            const dataValue& val = dataRow.values[attrIndex];
            const threshold& thres = thresholds[attrIndex];

            Attribute attrib = dataset.attribs[attrIndex]; // TODO fix other assigns to const references

            
            EncodingMode mode = (attrIndex < dataset.attribs.size() - 1) ? inputEncodMode : outputEncodMode;
            AttributeType atype = attrib.type;

            uint32_t bitsPerArg = 1;
            if (atype != NOMINAL) {
                uint32_t valuesPerArg = thres.values.size() + 1;

                if (mode == ONE_HOT) {
                    bitsPerArg = valuesPerArg;
                } else {
                    while ((1U << bitsPerArg) < valuesPerArg) {
                        bitsPerArg++;
                    }
                }
            } else {
                uint32_t valuesPerArg = attrib.nominalValues.size();
                if (mode == ONE_HOT) {
                    bitsPerArg = valuesPerArg;
                } else {
                    while ((1U << bitsPerArg) < valuesPerArg) {
                        bitsPerArg++;
                    }
                }
            }

            uint32_t valueToEncode = 0;
            if (attrib.type != NOMINAL) {
                for (size_t t = 0; t < thres.values.size(); t++) {
                    if (attrib.type == NUMERIC) {
                        if (val.numericValue > thres.values[t]) {
                            valueToEncode++;
                        } else {
                            break;
                        }
                    } else if (attrib.type == REAL) {
                        if (val.realValue > thres.values[t]) {
                            valueToEncode++;
                        } else {
                            break;
                        }
                    } else if (attrib.type == INTEGER) {
                        if (val.integerValue > static_cast<long long>(thres.values[t])) {
                            valueToEncode++;
                        } else {
                            break;
                        }
                    }
                }
            } else {
                // nominal
                for (size_t n = 0; n < attrib.nominalValues.size(); n++) {
                    if (val.nominalValue == attrib.nominalValues[n]) {
                        valueToEncode = n;
                        break;
                    }
                }
            }
            
            if (mode == BINARY) {
                // do nothing, value is already in binary form
            } else if (mode == GRAY_CODE) {
                valueToEncode = valueToEncode ^ (valueToEncode >> 1);
            } else if (mode == ONE_HOT) {
                valueToEncode = 1U << valueToEncode;
            } else {
                cerr << "ERROR: Unsupported input encoding mode" << endl;
                return false;
            }

            // store encoded value bit by bit
            for (uint32_t b = 0; b < bitsPerArg; b++) {
                uint32_t rowIndex = bitIndex + b;
                uint32_t vecIndex = r / 64;
                uint32_t bitInVect = r % 64;
                uint64_t bitValue = (valueToEncode >> b) & 1U;

                data[rowIndex][vecIndex] |= (bitValue << bitInVect);
            }

            bitIndex += bitsPerArg;
        }
    }
    
    return true;
}

bool CGP::init(const DatasetCharacteristics& dataset, EncodingMode inputEncodMode, ThresholdMode inputThresMode, EncodingMode outputEncodMode, ThresholdMode outputThresMode) {
    vector<threshold> dataThresholds;

    n_i = convertInputs(dataset, dataThresholds, inputEncodMode, inputThresMode);
    if (n_i == 0) {
        return false;
    }

    threshold outputThreshold;

    n_o = convertOutputs(dataset, outputThreshold, outputEncodMode, outputThresMode);
    if (n_o == 0) {
        return false;
    }
    
    dataThresholds.push_back(outputThreshold);

    if (!convertData(dataset, dataThresholds, inputEncodMode, outputEncodMode)) {
        return false;
    }
    n_data_rows = dataset.data.size();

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