/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 17.02.2025
 */

#include <cstdint>
#include <vector>
#include <iostream>
#include <set>
#include <random>
#include <algorithm>

#include "dataConverter.hpp"
#include "dataset/datasetParser.hpp"


using namespace std;


DataConverter::DataConverter(uint32_t trainingDataRatio) : convertedData() {
    if (trainingDataRatio > 99) {
        cerr << "WARNING: Training data ratio should be between 0 and 99, setting to default value " << DEFAULT_TRAINING_DATA_RATIO << endl;
        dataRatio = DEFAULT_TRAINING_DATA_RATIO;
    } else {
        dataRatio = trainingDataRatio;
    }
}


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
uint32_t DataConverter::maxValueCnt(EncodingMode mode, uint32_t maxBits) {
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
 * @param attributeIndex Index of attribute to analyze, Index is expected to be valid (0 - attributes.size()-1)
 * @param mode Encoding mode
 * 
 * @return Number of unique integer values for given attribute
 */
uint32_t DataConverter::integerValueCnt(uint32_t attributeIndex, EncodingMode mode) {
    uint32_t maxBits = attributeIndex != attributes.size() - 1 ? MAX_BITS_PER_INPUT : MAX_BITS_PER_OUTPUT;
    uint32_t maxValues = maxValueCnt(mode, maxBits);
    set<long long> uniqueValues;

    for (const DataRow& dataRow : trainingDataset) {
        const DataValue& val = dataRow[attributeIndex];
        uniqueValues.insert(val.integerValue);

        if (uniqueValues.size() >= maxValues) {
            break;
        }
    }

    return uniqueValues.size();
}

/**
 * @brief Fills attribute structure min and max members for given attribute index
 * 
 * Function expects that training data structure is filled and attribute index is valid (0 - attributes.size()-1)
 * 
 * @param attributeIndex Index of attribute to compute limits for
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool DataConverter::calculateAttributeLimits(uint32_t attributeIndex) {
    Attribute& attrib = attributes[attributeIndex];

     if (attrib.type == NOMINAL) {
        return true;
    }

    for (const DataRow& dataRow : trainingDataset) {
        const DataValue& val = dataRow[attributeIndex];

        switch (attrib.type) {
            case NUMERIC:
                if (val.numericValue < attrib.minValue) {
                    attrib.minValue = val.numericValue;
                }
                if (val.numericValue > attrib.maxValue) {
                    attrib.maxValue = val.numericValue;
                }
                break;
            case REAL:
                if (val.realValue < attrib.minValue) {
                    attrib.minValue = val.realValue;
                }
                if (val.realValue > attrib.maxValue) {
                    attrib.maxValue = val.realValue;
                }
                break;
            case INTEGER:
                if (val.integerValue < attrib.minValue) {
                    attrib.minValue = val.integerValue;
                }
                if (val.integerValue > attrib.maxValue) {
                    attrib.maxValue = val.integerValue;
                }
                break;
            default:
                cerr << "ERROR: Unsupported attribute type for limits calculation" << endl;
                return false;
        }
    }

    return true;
}


/**
 * @brief Determines number of unique values and bits needed for encoding for given attribute
 * 
 * @param attributeIndex Index of attribute to analyze, Index is expected to be valid (0 - attributes.size()-1)
 * @param mode Encoding mode
 * @param valueCnt Output parameter, number of unique values
 * @param bitsNeeded Output parameter, number of bits needed for encoding
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool DataConverter::getValueCnt(uint32_t attributeIndex, EncodingMode mode, uint32_t& valueCnt, uint32_t& bitsNeeded) {
    uint32_t values;
    uint32_t bits;

    bool isInput = attributeIndex < attributes.size() - 1;
    uint32_t maxBits = isInput ? MAX_BITS_PER_INPUT : MAX_BITS_PER_OUTPUT;

    Attribute attrib = attributes[attributeIndex];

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
            values = integerValueCnt(attributeIndex, mode);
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
                cerr << "ERROR: Number of nominal attribute values (" << values << ") exceeds maximum number of bits per " << (isInput ? "input" : "output") << " for selected encoding (" << (isInput ? MAX_BITS_PER_INPUT : MAX_BITS_PER_OUTPUT) << ")" << endl;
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
 * @param attributeIndex Index of attribute to generate thresholds for, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param thresholdMode Selected threshold mode
 * @param thresholdCnt Number of thresholds to generate
 * @param resultThreshold Output parameter, generated thresholds
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool DataConverter::getAttributeThreshold(uint32_t attributeIndex, ThresholdMode thresholdMode, uint32_t thresholdCnt,  threshold& resultThreshold) {
    resultThreshold.values.clear();
    Attribute attrib = attributes[attributeIndex];

    if (attrib.type == NOMINAL || thresholdCnt == 0) {
        // no thresholds needed
        return true;
    }

    switch (thresholdMode) {
        case QUANTIZATION: {
            double step = (attrib.maxValue - attrib.minValue) / (thresholdCnt + 1);
            for (uint32_t i = 1; i <= thresholdCnt; i++) {
                resultThreshold.values.push_back(attrib.minValue + i * step);
            }

            break;
        }
        case QUANTILES: {
            long dataCnt = trainingDataset.size();
            if (dataCnt < thresholdCnt + 1) {
                cerr << "ERROR: Not enough data instances to generate quantile thresholds (data count: " << dataCnt << ", requested thresholds: " << thresholdCnt << ")" << endl;
                return false;
            }

            int quantiles = thresholdCnt + 1;
            int valuesPerQuantile = dataCnt / quantiles;
            uint32_t remainder = dataCnt % quantiles;
            
            // First 'remainder' quantiles have (baseSize + 1) elements
            // Remaining quantiles have 'baseSize' elements
            // Thresholds are averages between last element of quantile and first element of next quantile

            int index = 0;

            for (uint32_t i = 0; i < thresholdCnt; i++) {
                int currQuantileSize = (i < remainder) ? (valuesPerQuantile + 1) : valuesPerQuantile;
                index += currQuantileSize;

                double val1;
                double val2;

                if (attrib.type == NUMERIC) {
                    val1 = trainingDataset[index - 1][attributeIndex].numericValue;
                    val2 = trainingDataset[index][attributeIndex].numericValue;
                } else if (attrib.type == REAL) {
                    val1 = trainingDataset[index - 1][attributeIndex].realValue;
                    val2 = trainingDataset[index][attributeIndex].realValue;
                } else {
                    // INTEGER
                    val1 = static_cast<double>(trainingDataset[index - 1][attributeIndex].integerValue);
                    val2 = static_cast<double>(trainingDataset[index][attributeIndex].integerValue);
                }
                
                resultThreshold.values.push_back((val1 + val2) / 2.0);
            }

            break;
        }
        default: // TODO function could as well be void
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
 * @param attributeIndex Index of attribute to convert
 * @param encodingMode Selected encoding mode
 * @param thresholdMode Selected threshold mode
 * @param resultThreshold Output parameter, generated thresholds for attribute
 * 
 * @return Number of bits needed for encoding the attribute
 * @return 0 if error occurs
 */
uint32_t DataConverter::convertAttribute(uint32_t attributeIndex, EncodingMode encodingMode, ThresholdMode thresholdMode, threshold& resultThreshold) {
    if (attributeIndex >= attributes.size()) {
        cerr << "ERROR: Attribute index out of range" << endl;
        return 0;
    }

    if (!calculateAttributeLimits(attributeIndex)) {
        return 0;
    }
    
    uint32_t bitsNeeded = 0;
    uint32_t valueCnt = 0;

    if (!getValueCnt(attributeIndex, encodingMode, valueCnt, bitsNeeded)) {
        return 0;
    }

    if (bitsNeeded == 0 || valueCnt == 0) {
        return 0;
    }

    if (!getAttributeThreshold(attributeIndex, thresholdMode, valueCnt - 1, resultThreshold)) {
        return 0;
    }

    return bitsNeeded;
}

/**
 * @brief Loops through all input attributes (0 - n-2, expecting last attribute to be output) and converts them according to selected encoding and threshold modes
 * 
 * Function fills `inputThresholds` vector with generated thresholds for each input attribute
 * 
 * @param inputEncodMode Selected encoding mode for inputs
 * @param inputThresMode Selected threshold mode for inputs
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool DataConverter::convertInputs(EncodingMode inputEncodMode, ThresholdMode inputThresMode) {
    for (size_t i = 0; i < attributes.size() - 1; i++) { // excluding output attribute (last one will be .size() - 2)
        threshold inputThreshold;
        
        uint32_t inputBits = convertAttribute(i, inputEncodMode, inputThresMode, inputThreshold);
        if (inputBits == 0) {
            return false;
        }

        attributeThresholds.inputThresholds.push_back(inputThreshold);
        convertedData.n_i += inputBits;
    }

    return true;
}

/**
 * @brief Converts output attribute (last attribute in dataset) to CGP output representation
 * 
 * Fuction fills `outputThreshold` member with generated thresholds for output attribute
 * 
 * Conversion is done according to selected encoding and threshold modes (Nominal attribute and ONE_HOT encoding is advised and expected)
 * 
 * @param outputEncodMode Selected encoding mode for output
 * @param outputThresMode Selected threshold mode for output
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool DataConverter::convertOutputs(EncodingMode outputEncodMode, ThresholdMode outputThresMode) {
    threshold outputThreshold;

    uint32_t outputBits = convertAttribute(attributes.size() - 1, outputEncodMode, outputThresMode, outputThreshold);
    if (outputBits == 0) {
        return false;
    }

    attributeThresholds.outputThreshold = outputThreshold;
    convertedData.n_o = outputBits;
    return true;
}

/**
 * @brief Splits dataset into training and test data according to `dataRatio` member
 * 
 * Before splitting, dataset is shuffled to ensure random distribution of data instances in training and test datasets.
 * Function fills `trainingDataset` and `testDataset` members with corresponding data instances and sets
 * `convertedData.trainingDataCnt` and `convertedData.testDataCnt` members with corresponding data counts.
 * 
 * @param dataset Dataset to split
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool DataConverter::splitData(const Dataset& dataset) {
    uint32_t trainingDataCnt = (dataset.data.size() * dataRatio) / 100;
    uint32_t testDataCnt = dataset.data.size() - trainingDataCnt;

    if (trainingDataCnt == 0 || testDataCnt == 0) {
        cerr << "ERROR: Training data ratio is too extreme, empty training or test dataset" << endl;
        return false;
    }

    convertedData.trainingDataCnt = trainingDataCnt;
    convertedData.testDataCnt = testDataCnt;

    vector<DataRow> shuffledData = dataset.data;
    mt19937 rng(random_device{}());

    shuffle(shuffledData.begin(), shuffledData.end(), rng);

    trainingDataset.insert(trainingDataset.end(), shuffledData.begin(), shuffledData.begin() + trainingDataCnt);
    testDataset.insert(testDataset.end(), shuffledData.begin() + trainingDataCnt, shuffledData.end());

    return true;
}

/**
 * @brief Fills `attributeThresholds` member with generated thresholds for each attribute 
 * 
 * Thresholds are generated according to selected threshold modes for inputs and output and are generated from training data
 * 
 * @param inputEncodMode Selected encoding mode for inputs
 * @param inputThresMode Selected threshold mode for inputs
 * @param outputEncodMode Selected encoding mode for output
 * @param outputThresMode Selected threshold mode for output
 * 
 * @return `true` if successful
 * @return `false` otherwise
 */
bool DataConverter::getThresholds(EncodingMode inputEncodMode, ThresholdMode inputThresMode, EncodingMode outputEncodMode, ThresholdMode outputThresMode) {
    if (!convertInputs(inputEncodMode, inputThresMode)) {
        return false;
    }

    if (!convertOutputs(outputEncodMode, outputThresMode)) {
        return false;
    }

    return true;
}

/**
 * @brief Converts dataset structure (`vector<DataRow>`) to CGP data representation (`vector<BitSlice>`)
 * according to selected encoding modes for inputs and output
 * 
 * Function expects that `convertedData.n_i` and `convertedData.n_o` members are already filled with correct
 * number of bits needed for encoding inputs and output (this is done in `getThresholds` function). Function
 * also expects that `attributeThresholds` member is filled with correct thresholds for each attribute (also
 * done in `getThresholds` function).
 * 
 * @param srcDataset Source dataset to convert (training or test dataset)
 * @param dstConvertedData Output parameter, converted data in CGP data representation
 * @param inputEncodMode Selected encoding mode for inputs
 * @param outputEncodMode Selected encoding mode for output
 */
void DataConverter::convertDataset(const vector<DataRow>& srcDataset, vector<BitSlice>& dstConvertedData, EncodingMode inputEncodMode, EncodingMode outputEncodMode) {
    // prepare data structure
    uint64_t dataCnt = srcDataset.size();
    
    uint64_t rowCnt = (convertedData.n_i + convertedData.n_o + CGP_BITWIDTH - 1) / CGP_BITWIDTH;
    size_t columnCnt = ((dataCnt * CGP_BITWIDTH) + 63) / 64;    // bitSliceSize

    for (uint64_t i = 0; i < rowCnt; i++) {
        BitSlice dataRow;
        for (size_t j = 0; j < columnCnt; j++) {
            dataRow.push_back(0);
        }
        dstConvertedData.push_back(dataRow);
    }

    // convert data
    for (size_t r = 0; r < dataCnt; r++) {
        // take one data row
        const DataRow& dataRow = srcDataset[r];
        uint32_t rowIndex = 0;

        for (size_t attrIndex = 0; attrIndex < attributes.size(); attrIndex++) {
            bool isInput = attrIndex < attributes.size() - 1;

            // take one value from this data row
            // take corresponding threshold
            // and take corresponding attribute struct
            const DataValue& val = dataRow[attrIndex];
            const threshold& thres = isInput ? attributeThresholds.inputThresholds[attrIndex] : attributeThresholds.outputThreshold;
            const Attribute& attrib = attributes[attrIndex];

            // calculate bits needed for encoding this attribute
            EncodingMode mode = isInput ? inputEncodMode : outputEncodMode;
            uint32_t bitsPerAttr = 1;

            if (attrib.type != NOMINAL) {
                uint32_t valuesPerAttr = thres.values.size() + 1;

                if (mode == ONE_HOT) {
                    bitsPerAttr = valuesPerAttr;
                } else {
                    while ((1U << bitsPerAttr) < valuesPerAttr) {
                        bitsPerAttr++;
                    }
                }
            } else {
                uint32_t valuesPerAttr = attrib.nominalValues.size();
                if (mode == ONE_HOT) {
                    bitsPerAttr = valuesPerAttr;
                } else {
                    while ((1U << bitsPerAttr) < valuesPerAttr) {
                        bitsPerAttr++;
                    }
                }
            }

            // convert value
            uint32_t convertedValue = 0;
            
            if (attrib.type != NOMINAL) {
                double valueToCompare;

                if (attrib.type == NUMERIC) {
                    valueToCompare = val.numericValue;
                } else if (attrib.type == REAL) {
                    valueToCompare = val.realValue;
                } else {
                    // INTEGER
                    valueToCompare = static_cast<double>(val.integerValue);
                }

                for (size_t t = 0; t < thres.values.size(); t++) {
                    if (valueToCompare > thres.values[t]) {
                        convertedValue++;
                    } else {
                        break;
                    }
                }
            } else {
                // NOMINAL
                for (size_t n = 0; n < attrib.nominalValues.size(); n++) {
                    if (val.nominalValue == attrib.nominalValues[n]) {
                        convertedValue = n;
                        break;
                    }
                }
            }

            // encode value
            uint32_t encodedValue;

            if (mode == BINARY) {
                encodedValue = convertedValue;
            } else if (mode == GRAY_CODE) {
                encodedValue = convertedValue ^ (convertedValue >> 1);
            } else {
                // ONE HOT
                encodedValue = 1U << convertedValue;
            }

            // store encoded value
            for (uint32_t bit = 0; bit < bitsPerAttr; bit++) {
                uint32_t row = rowIndex + (bit / CGP_BITWIDTH);
                uint32_t column = (r * CGP_BITWIDTH) / 64;
                uint32_t bitInColumn = (r * CGP_BITWIDTH) % 64 + (bit % CGP_BITWIDTH);
                uint64_t bitValue = (encodedValue >> bit) & 1U;

                dstConvertedData[row][column] |= (bitValue << bitInColumn);
            }

            rowIndex += (bitsPerAttr + CGP_BITWIDTH - 1) / CGP_BITWIDTH; // move to next row for next attribute
        }
    }
}

/**
 * @brief Initializes data conversion by splitting dataset, calculating thresholds and converting attributes
 * 
 * @param dataset Dataset to convert
 * @param inputEncodMode Selected encoding mode for inputs
 * @param inputThresMode Selected threshold mode for inputs
 * @param outputEncodMode Selected encoding mode for output
 * @param outputThresMode Selected threshold mode for output
 * 
 * @return `true` if initialization was successful
 * @return `false` otherwise
 */
bool DataConverter::initConversion(const Dataset& dataset, EncodingMode inputEncodMode, ThresholdMode inputThresMode, EncodingMode outputEncodMode, ThresholdMode outputThresMode) {
    trainingDataset.clear();
    testDataset.clear();
    attributeThresholds = AttributeThresholds();

    attributes = dataset.attribs;

    if (!splitData(dataset)) {
        return false;
    }

    if (!getThresholds(inputEncodMode, inputThresMode, outputEncodMode, outputThresMode)) {
        return false;
    }

    return true;
}

void DataConverter::convert(EncodingMode inputEncodMode, EncodingMode outputEncodMode) {
    convertDataset(trainingDataset, convertedData.trainingData, inputEncodMode, outputEncodMode);
    convertDataset(testDataset, convertedData.testData, inputEncodMode, outputEncodMode);
}

/**
 * @brief Converts dataset to CGP data representation according to selected encoding and threshold modes
 * 
 * @param dataset Dataset to convert
 * @param inputEncodMode Selected encoding mode for inputs
 * @param inputThresMode Selected threshold mode for inputs
 * @param outputEncodMode Selected encoding mode for output
 * @param outputThresMode Selected threshold mode for output
 * 
 * @return `true` if conversion was successful
 * @return `false` otherwise
 */
bool DataConverter::convertData(const Dataset& dataset, EncodingMode inputEncodMode, ThresholdMode inputThresMode, EncodingMode outputEncodMode, ThresholdMode outputThresMode) {
    if (!initConversion(dataset, inputEncodMode, inputThresMode, outputEncodMode, outputThresMode)) {
        return false;
    }

    convert(inputEncodMode, outputEncodMode);
    
    return true;
}

CGPData& DataConverter::getConvertedData() {
    return convertedData;
}

AttributeThresholds& DataConverter::getAttributeThresholds() {
    return attributeThresholds;
}