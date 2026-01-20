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

#include "cgp.hpp"
#include "debugPrints.hpp"

using namespace std;


CGP::CGP(uint32_t columns, uint32_t rows, uint32_t levelsBack) : n_c(columns), n_r(rows), l(levelsBack) {}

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

    return true;
}

void CGP::run() {
    // initial population
    for (int i = 0; i < 1 + LAMBDA; i++) {
        genotype[i] = generateInitialGenotype();
    }

    selectFittest();

    // 1 + λ evolutionary algorithm
    long generation = 0;
    bool solutionFound = false;

    while (!solutionFound && generation < MAX_GENERATIONS) {
        for (int i = 0; i < LAMBDA; i++) {
            genotype[i + 1] = generateOffspring(genotype[0]);
        }

        solutionFound = selectFittest();

        generation++;
    }
}

unsigned long CGP::getResult() {
    return genotype[0];
}



unsigned long CGP::generateInitialGenotype() {
    return 0;
}

unsigned long CGP::generateOffspring(const unsigned long parentGenotype) {
    return parentGenotype;
}

bool CGP::selectFittest() {
    return false;
}