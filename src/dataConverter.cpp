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
#include <limits>

#include "dataConverter.hpp"
#include "datasetParser.hpp"
#include "constants.hpp"


using namespace std;


DataConverter::DataConverter(DataConverterConfig config) : inputEncodMode(config.inputEncodMode), inputThresMode(config.inputThresMode), outputEncodMode(config.outputEncodMode), outputThresMode(config.outputThresMode), dataset(), trainingDataset(), testDataset(), attributeThresholds(), convertedData() {
    if (config.cgpBitwidth == 0 || config.cgpBitwidth > MAX_CGP_BITWIDTH) {
        cerr << "WARNING: CGP bitwidth should be between 1 and " << MAX_CGP_BITWIDTH << ", setting to default value " << DEFAULT_CGP_BITWIDTH << endl;
        cgpBitwidth = DEFAULT_CGP_BITWIDTH;
    } else {
        cgpBitwidth = config.cgpBitwidth;
    }

    if (config.trainingDataRatio > 99) {
        cerr << "WARNING: Training data ratio should be between 0 and 99, setting to default value " << DEFAULT_TRAINING_DATA_RATIO << endl;
        trainingDataRatio = DEFAULT_TRAINING_DATA_RATIO;
    } else {
        trainingDataRatio = config.trainingDataRatio;
    }

    if (config.maxBitsPerInput == 0 || config.maxBitsPerInput > MAX_MAX_BITS_PER_INPUT) {
        cerr << "WARNING: Max bits per input should be between 1 and " << MAX_MAX_BITS_PER_INPUT << ", setting to default value " << DEFAULT_MAX_BITS_PER_INPUT << endl;
        maxBitsPerInput = DEFAULT_MAX_BITS_PER_INPUT;
    } else {
        maxBitsPerInput = config.maxBitsPerInput;
    }

    if (config.maxBitsPerOutput == 0 || config.maxBitsPerOutput > MAX_MAX_BITS_PER_OUTPUT) {
        cerr << "WARNING: Max bits per output should be between 1 and " << MAX_MAX_BITS_PER_OUTPUT << ", setting to default value " << DEFAULT_MAX_BITS_PER_OUTPUT << endl;
        maxBitsPerOutput = DEFAULT_MAX_BITS_PER_OUTPUT;
    } else {
        maxBitsPerOutput = config.maxBitsPerOutput;
    }
}


/**
 * @brief Returns maximum number of values that can be represented for given encoding mode on `maxBits` bits
 * 
 * @param attributeIndex Index of attribute to analyze, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param mode Encoding mode
 * 
 * @returns Maximum number of values for given encoding mode on `maxBits` bits, returned value is expected to be greater than 0
 * 
 * @throws `invalid_argument` if invalid encoding mode is provided
 */
uint32_t DataConverter::getMaxValueCnt(uint32_t attributeIndex, EncodingMode mode) {
    uint32_t maxBits = attributeIndex != dataset.attribs.size() - 1 ? maxBitsPerInput : maxBitsPerOutput;

    switch (mode) {
        case BINARY:
        case GRAY_CODE:
            return (1 << maxBits);
        case ONE_HOT:
            return maxBits;
        default:
            throw invalid_argument("Invalid encoding mode");
    }
}

uint32_t DataConverter::numericCnt(uint32_t attributeIndex, uint32_t maxValueCnt) {
    set<double> uniqueValues;

    for (const DataRow& dataRow : dataset.data) {
        const DataValue& val = dataRow[attributeIndex];
        uniqueValues.insert(val.numericValue);

        if (uniqueValues.size() >= maxValueCnt) {
            break;
        }
    }

    return uniqueValues.size();
}

uint32_t DataConverter::realCnt(uint32_t attributeIndex, uint32_t maxValueCnt) {
    set<double> uniqueValues;

    for (const DataRow& dataRow : dataset.data) {
        const DataValue& val = dataRow[attributeIndex];
        uniqueValues.insert(val.realValue);

        if (uniqueValues.size() >= maxValueCnt) {
            break;
        }
    }

    return uniqueValues.size();
}

uint32_t DataConverter::integerCnt(uint32_t attributeIndex, uint32_t maxValueCnt) {
    set<long long> uniqueValues;

    for (const DataRow& dataRow : dataset.data) {
        const DataValue& val = dataRow[attributeIndex];
        uniqueValues.insert(val.integerValue);

        if (uniqueValues.size() >= maxValueCnt) {
            break;
        }
    }

    return uniqueValues.size();
}

uint32_t DataConverter::nominalCnt(uint32_t attributeIndex, uint32_t maxValueCnt){
    uint32_t uniqueValues = dataset.attribs[attributeIndex].nominalValues.size();

    if (uniqueValues > maxValueCnt) {
        throw runtime_error("Number of unique nominal values exceeds maximum value count for given encoding mode");
    }

    return uniqueValues;
}

/**
 * @brief Function returns minimum number of values that can be represented (either number of unique values in dataset or maximum number of values for given encoding mode)
 * 
 * @param attributeIndex Index of attribute to analyze, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param mode Encoding mode
 * 
 * @returns Returns min(uniqueValueCntInDataset, maxValueCntForEncodingMode) for given attribute and encoding mode
 * 
 * @throws `invalid_argument` if invalid encoding mode is provided
 */
uint32_t DataConverter::getMaxAttributeValueCnt(uint32_t attributeIndex, EncodingMode mode) {
    uint32_t maxValueCnt = getMaxValueCnt(attributeIndex, mode);

    switch (dataset.attribs[attributeIndex].type) {
        case NUMERIC:
            return numericCnt(attributeIndex, maxValueCnt);
        case REAL:
            return realCnt(attributeIndex, maxValueCnt);
        case INTEGER:
            return integerCnt(attributeIndex, maxValueCnt);
        case NOMINAL:
            return nominalCnt(attributeIndex, maxValueCnt);
        default:
            throw invalid_argument("Invalid attribute type");
    }
}

/**
 * @brief Sorts dataset by values of given attribute index
 * 
 * If the attribute is of NOMINAL type, sorting is not needed (no thresholds are generated)
 * 
 * @param attributeIndex Index of attribute to sort by, Index is expected to be valid (0 - dataset.attribs.size()-1)
 */
void DataConverter::sortByAttribute(uint32_t attributeIndex) {
    AttributeType attribType = dataset.attribs[attributeIndex].type;

    if (attribType == NOMINAL) {
        // no need to sort
        return;
    }

    sort(dataset.data.begin(), dataset.data.end(), [attribType, attributeIndex](const DataRow& a, const DataRow& b) {
        if (attribType == NUMERIC) {
            return a[attributeIndex].numericValue < b[attributeIndex].numericValue;
        } else if (attribType == REAL) {
            return a[attributeIndex].realValue < b[attributeIndex].realValue;
        } else {
            // INTEGER
            return a[attributeIndex].integerValue < b[attributeIndex].integerValue;
        }
    });
}

/**
 * @brief Returns maximum number of thresholds that can be generated for given attribute and encoding mode
 * 
 * @param attributeIndex Index of attribute to analyze, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param mode Encoding mode
 * 
 * @returns Maximum number of thresholds for given attribute and encoding mode, returned value is expected to be greater than 0
 * 
 * @throws `invalid_argument` if if DataConverter was initialized with unsupported encoding mode
 */
uint32_t DataConverter::getMaxThreshCnt(uint32_t attributeIndex, EncodingMode mode) {
    uint32_t maxValues = getMaxAttributeValueCnt(attributeIndex, mode);

    if (maxValues == 0) {
        throw runtime_error("No values for attribute index " + to_string(attributeIndex) + " and encoding mode " + to_string(mode));
    }

    return maxValues - 1;
}

/**
 * @brief Generates threshold values for given attribute based on quantization method
 * 
 * This thresholding method is very good for data, that have no extreme minimum or maximum; it is very good for data that
 * have significant percentage of duplicite values
 * 
 * @param attributeIndex Index of attribute to generate thresholds for, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param maxThesholds Maximum number of thresholds to generate, expected to be greater than 0
 * 
 * @return `threshold_s` struct containing generated threshold values, returned struct has `values` vector of size `maxThresholds` 
 */
threshold_s DataConverter::getThreshByQuantization(uint32_t attributeIndex, uint32_t maxThesholds) {
    Attribute attrib = dataset.attribs[attributeIndex];
    threshold_s resultThreshold{
        .attributName = attrib.name,
        .bitsNeeded = 0,
        .values = {}
    };

    double step = (attrib.maxValue - attrib.minValue) / (maxThesholds + 1);
    for (uint32_t i = 1; i <= maxThesholds; i++) {
        resultThreshold.values.push_back(attrib.minValue + i * step);
    }

    return resultThreshold;
}

/**
 * @brief Generates threshold values for given attribute based on quantiles method
 * 
 * This thresholding method is very good for data with extreme minimum or maximum, but lacks in performance,
 * where significant percentage of values are duplicated (in such case, generated threshold values can be
 * significantly reduced)
 * 
 * @param attributeIndex Index of attribute to generate thresholds for, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param maxThesholds Maximum number of thresholds to generate, expected to be greater than 0
 * 
 * @return `threshold_s` struct containing generated threshold values, returned struct is expected to have `values` vector of size between 0 and `maxThresholds` (inclusive)
 */
threshold_s DataConverter::getThreshByQuantiles(uint32_t attributeIndex, uint32_t maxThesholds) {
    Attribute attrib = dataset.attribs[attributeIndex];
    threshold_s resultThreshold{
        .attributName = attrib.name,
        .bitsNeeded = 0,
        .values = {}
    };

    // sort dataset by attribute values to get correct quantiles
    sortByAttribute(attributeIndex);
    
    uint32_t dataCnt = dataset.data.size();
    int quantiles = maxThesholds + 1;
    int valuesPerQuantile = dataCnt / quantiles;
    uint32_t remainder = dataCnt % quantiles;

    // First 'remainder' quantiles have (baseSize + 1) elements
    // Remaining quantiles have 'baseSize' elements
    // Thresholds are averages between last element of quantile and first element of next quantile

    int index = 0;

    for (uint32_t i = 0; i < maxThesholds; i++) {
        int currQuantileSize = (i < remainder) ? (valuesPerQuantile + 1) : valuesPerQuantile;
        index += currQuantileSize;

        double val1;
        double val2;

        if (attrib.type == NUMERIC) {
            val1 = dataset.data[index - 1][attributeIndex].numericValue;
            val2 = dataset.data[index][attributeIndex].numericValue;
        } else if (attrib.type == REAL) {
            val1 = dataset.data[index - 1][attributeIndex].realValue;
            val2 = dataset.data[index][attributeIndex].realValue;
        } else {
            // INTEGER
            val1 = static_cast<double>(dataset.data[index - 1][attributeIndex].integerValue);
            val2 = static_cast<double>(dataset.data[index][attributeIndex].integerValue);
        }
        
        double thresholdValue = (val1 + val2) / 2.0;
        if (resultThreshold.values.empty() || abs(thresholdValue - resultThreshold.values.back()) > 1e-9) {
            // avoid adding duplicate threshold values
            resultThreshold.values.push_back((val1 + val2) / 2.0);
        }
    }

    if (resultThreshold.values.size() < maxThesholds / 2) {
        cerr << "WARNING: Attribute " << attrib.name << " threshold count reduced drastically (" << resultThreshold.values.size() << "/" << maxThesholds << ") due to duplicate threshold values" << endl;
    }

    return resultThreshold;
}

/**
 * @brief Returns sum of values in `prefixSums` vector from `startIndex` to `endIndex` (`endIndex` not included)
 * 
 * @param prefixSums Vector of prefix sums
 * @param startIndex Start index for sum, expected to be valid (0 - prefixSums.size()-1)
 * @param endIndex End index for sum (not included), expected to be valid (0 - prefixSums.size()) and greater than `startIndex`
 * 
 * @return Sum of values in `prefixSums` vector from `startIndex` to `endIndex` (`endIndex` not included)
 */
double getPrefixSum(const vector<double>& prefixSums, int startIndex, int endIndex) {
    if (startIndex == 0) {
        return prefixSums[endIndex - 1];
    } else {
        return prefixSums[endIndex - 1] - prefixSums[startIndex - 1];
    }
}

/**
 * @brief Calculates clustering cost from `startIndex` to `endIndex` (`endIndex` not included) using `prefixSums` and `prefixSumsSq` vectors
 */
double getClusteringCost(const vector<double>& prefixSums, const vector<double>& prefixSumsSq, int startIndex, int endIndex) {
    double sum = getPrefixSum(prefixSums, startIndex, endIndex);
    double sumSq = getPrefixSum(prefixSumsSq, startIndex, endIndex);

    double mean = sum / (endIndex - startIndex);
    double meanSq = pow(mean, 2);
    
    double cost = (endIndex - startIndex) * meanSq - 2 * mean * sum + sumSq;
    return cost;
}

/**
 * @brief Generates threshold values for given attribute based on K-Means clustering
 * 
 * Function finds optimal k based on elbow method, final number of thresholds therefore can be lower than `maxThresholds`
 * 
 * CREDIT: algortihm and all helper functions implemented with the help of article AndreyS. Optimal 1D K-Means with Dynamic Programming. Online. 2023. Available at: https://medium.com/@andreys95/optimal-1d-k-means-with-dynamic-programming-4d6ff57b6244. [cit. 2026-04-07].
 * 
 * @param attributeIndex Index of attribute to generate thresholds for, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param maxThesholds Maximum number of thresholds to generate, expected to be greater than 0
 * 
 * @return `threshold_s` struct containing generated threshold values, returned struct is expected to have `values` vector of size between 0 and `maxThresholds` (inclusive)
 */
threshold_s DataConverter::getThreshByKMeans(uint32_t attributeIndex, uint32_t maxThresholds) {
    Attribute attrib = dataset.attribs[attributeIndex];
    threshold_s resultThreshold{
        .attributName = attrib.name,
        .bitsNeeded = 0,
        .values = {}
    };
    
    // sort data
    sortByAttribute(attributeIndex);

    // run k-means for k=1 through k=maxThresholds+1
    uint32_t k = maxThresholds + 1;
    uint32_t n = dataset.data.size();

    vector<vector<double>> D(k, vector<double>(n));
    vector<vector<double>> T(k, vector<double>(n));

    double prevCost = 0;
    double prevMean = 0;
    vector<double> prefixSums(n);
    vector<double> prefixSumsSq(n);

    if (attrib.type == NUMERIC) {
        prefixSums[0] = dataset.data[0][attributeIndex].numericValue;
        prefixSumsSq[0] = pow(dataset.data[0][attributeIndex].numericValue, 2);
    } else if (attrib.type == REAL) {
        prefixSums[0] = dataset.data[0][attributeIndex].realValue;
        prefixSumsSq[0] = pow(dataset.data[0][attributeIndex].realValue, 2);
    } else {
        // INTEGER
        prefixSums[0] = static_cast<double>(dataset.data[0][attributeIndex].integerValue);
        prefixSumsSq[0] = pow(static_cast<double>(dataset.data[0][attributeIndex].integerValue), 2);
    }
    
    // fill first row
    for (uint32_t m = 0; m < n; m++) {
        double cost;
        if (attrib.type == NUMERIC) {
            cost = prevCost + pow((dataset.data[m][attributeIndex].numericValue - prevMean), 2) * m / (m + 1);
        } else if (attrib.type == REAL) {
            cost = prevCost + pow((dataset.data[m][attributeIndex].realValue - prevMean), 2) * m / (m + 1); 
        } else {
            cost = prevCost + pow((static_cast<double>(dataset.data[m][attributeIndex].integerValue) - prevMean), 2) * m / (m + 1);
        }
        
        D[0][m] = cost;

        if (attrib.type == NUMERIC) {
            prevMean = (prevMean * m + dataset.data[m][attributeIndex].numericValue) / (m + 1);
        } else if (attrib.type == REAL) {
            prevMean = (prevMean * m + dataset.data[m][attributeIndex].realValue) / (m + 1);
        } else {
            prevMean = (prevMean * m + static_cast<double>(dataset.data[m][attributeIndex].integerValue)) / (m + 1);
        }

        prevCost = cost;

        if (m > 0) {
            if (attrib.type == NUMERIC) {
                prefixSums[m] = prefixSums[m - 1] + dataset.data[m][attributeIndex].numericValue;
                prefixSumsSq[m] = prefixSumsSq[m - 1] + pow(dataset.data[m][attributeIndex].numericValue, 2);
            } else if (attrib.type == REAL) {
                prefixSums[m] = prefixSums[m - 1] + dataset.data[m][attributeIndex].realValue;
                prefixSumsSq[m] = prefixSumsSq[m - 1] + pow(dataset.data[m][attributeIndex].realValue, 2);
            } else {
                prefixSums[m] = prefixSums[m - 1] + static_cast<double>(dataset.data[m][attributeIndex].integerValue);
                prefixSumsSq[m] = prefixSumsSq[m - 1] + pow(static_cast<double>(dataset.data[m][attributeIndex].integerValue), 2);
            }
        }
    }

    // fill remaining rows
    for (uint32_t i = 1; i < k; i++) {
        for (uint32_t m = i; m < n; m++) {
            double minCost = numeric_limits<double>::infinity();
            uint32_t bestJ = 0;

            // Test every split point j from 0 to m
            for (uint32_t j = 0; j <= m; j++) {
                // Cost of previous clusters
                double prevCost = (j == 0) ? 0.0 : D[i - 1][j - 1];
                double currentClusterCost = getClusteringCost(prefixSums, prefixSumsSq, j, m + 1);
                
                double totalCost = prevCost + currentClusterCost;

                if (totalCost < minCost) {
                    minCost = totalCost;
                    bestJ = j;
                }
            }

            D[i][m] = minCost;
            T[i][m] = bestJ;
        }
    }

    // backtrack to find thresholds, use maximum allowed clusters
    vector<uint32_t> splitIndices;
    uint32_t m_backtrack = n - 1;

    for (uint32_t i = maxThresholds; i > 0; i--) {
        uint32_t splitIndex = T[i][m_backtrack];
        splitIndices.push_back(splitIndex);
        m_backtrack = splitIndex - 1; 
    }

    reverse(splitIndices.begin(), splitIndices.end());
    
    for (uint32_t splitIndex : splitIndices) {
        if (splitIndex == 0) continue;

        double leftVal, rightVal;

        if (attrib.type == NUMERIC) {
            leftVal = dataset.data[splitIndex - 1][attributeIndex].numericValue;
            rightVal = dataset.data[splitIndex][attributeIndex].numericValue;
        } else if (attrib.type == REAL) {
            leftVal = dataset.data[splitIndex - 1][attributeIndex].realValue;
            rightVal = dataset.data[splitIndex][attributeIndex].realValue;
        } else { // INTEGER
            leftVal = static_cast<double>(dataset.data[splitIndex - 1][attributeIndex].integerValue);
            rightVal = static_cast<double>(dataset.data[splitIndex][attributeIndex].integerValue);
        }
        
        resultThreshold.values.push_back((leftVal + rightVal) / 2.0);
    }

    return resultThreshold;
}

/**
 * @brief Updates `bitsNeeded` member of given threshold so that number of bits needed to encode corresponding attribute is multiple of CGP bitwidth
 */
void DataConverter::alignToCGPBitwidth(uint32_t attributeIndex, EncodingMode mode, threshold_s& threshold) {
    uint32_t maxBits = attributeIndex != dataset.attribs.size() - 1 ? maxBitsPerInput : maxBitsPerOutput;
    uint32_t bitsNeeded = 0;
    uint32_t valueCnt = threshold.values.size() + 1;

    if (mode == ONE_HOT) {
        bitsNeeded = valueCnt;
        while (bitsNeeded % cgpBitwidth != 0) {
            bitsNeeded++;
        }
    } else {
        bitsNeeded = 1;
        while ((1u << bitsNeeded) < valueCnt) {
            bitsNeeded++;
        }
        while (bitsNeeded % cgpBitwidth != 0) {
            bitsNeeded++;
        }
    }

    if (bitsNeeded > maxBits) {
        throw runtime_error("Cannot align attribute " + dataset.attribs[attributeIndex].name + " to CGP bitwidth " + to_string(cgpBitwidth) + " without exceeding max bits per attribute (" + to_string(maxBits) + ")");
    }

    threshold.bitsNeeded = bitsNeeded;
}

/**
 * @brief Generates threshold values for given attribute based on selected encoding and threshold mode
 * 
 * Generated result threshold is empty if attribute is nominal (cases where nominal value cnt is greater than max value cnt
 * in not taken into consideration - handled in nominalCnt()) or maxThresholds is 0
 * 
 * @param attributeIndex Index of attribute to generate thresholds for, Index is expected to be valid (0 - dataset.attribs.size()-1)
 * @param encodingMode Encoding mode for given attribute
 * @param thresholdMode Threshold mode for given attribute
 * 
 * @returns Generated threshold for given attribute
 * 
 * @throws `invalid_argument` if unsupported encoding or threshold mode is provided
 */
threshold_s DataConverter::getAttributeThreshold(uint32_t attributeIndex, EncodingMode encodingMode, ThresholdMode thresholdMode) {
    threshold_s resultThreshold;
    uint32_t maxThresholds = getMaxThreshCnt(attributeIndex, encodingMode);

    Attribute attrib = dataset.attribs[attributeIndex];
    if (attrib.type == NOMINAL) {
        // no thresholds needed
        resultThreshold =  threshold_s{
            .attributName = attrib.name,
            .bitsNeeded = 0,
            .values = {}
        };

        uint32_t outputClassCnt = attrib.nominalValues.size();

        if (encodingMode == ONE_HOT) {
            resultThreshold.bitsNeeded = outputClassCnt;
        } else {
            resultThreshold.bitsNeeded = 1;
            while ((1u << resultThreshold.bitsNeeded) < outputClassCnt) {
                resultThreshold.bitsNeeded++;
            }
        }

        convertedData.outputClassCnt = outputClassCnt;
    } else {
        switch (thresholdMode) {
            case QUANTIZATION:
                resultThreshold = getThreshByQuantization(attributeIndex, maxThresholds);
                break;
            case QUANTILES:
                resultThreshold = getThreshByQuantiles(attributeIndex, maxThresholds);
                break;
            case K_MEANS:
                resultThreshold = getThreshByKMeans(attributeIndex, maxThresholds);
                break;
            default:
                throw invalid_argument("Unsupported threshold mode for threshold generation (only QUANTIZATION, QUANTILES and K_MEANS are supported)");
        }

        convertedData.outputClassCnt = resultThreshold.values.size() + 1;
    }

    // outputClassCount must be assigned before bitwidth allignment, otherwise the computation is non-trivial for no reason, when the values are avaliable here
    alignToCGPBitwidth(attributeIndex, encodingMode, resultThreshold);

    return resultThreshold;
}

/**
 * @brief Fills `attributeThresholds` member with generated thresholds for each attribute 
 * 
 * Thresholds are generated according to threshold modes for inputs and output and are generated from all dataset data
 * 
 * @throws `invalid_argument` if DataConverter was initialized with unsupported encoding or threshold mode
 */
void DataConverter::getThresholds() {
    // inputs
    for (size_t i = 0; i < dataset.attribs.size() - 1; i++) {
        threshold_s inputThreshold = getAttributeThreshold(i, inputEncodMode, inputThresMode);

        attributeThresholds.push_back(inputThreshold);
        convertedData.n_i += inputThreshold.bitsNeeded / cgpBitwidth;
    }

    // output
    threshold_s outputThreshold = getAttributeThreshold(dataset.attribs.size() - 1, outputEncodMode, outputThresMode);

    attributeThresholds.push_back(outputThreshold);
    convertedData.n_o = outputThreshold.bitsNeeded / cgpBitwidth;
    // convertedData.outputClassCnt filled in getAttributeThreshold(), see above
    convertedData.outputEncoding = outputEncodMode;
}

/**
 * @brief Splits dataset into training and test data according to `dataRatio` member
 * 
 * Before splitting, dataset is shuffled to ensure random distribution of data instances in training and test datasets.
 * Function fills `trainingDataset` and `testDataset` members with corresponding data instances and sets
 * `convertedData.trainingDataCnt` and `convertedData.testDataCnt` members with corresponding data counts.
 */
void DataConverter::splitData(uint32_t seed) {
    uint32_t trainingDataCnt = (dataset.data.size() * trainingDataRatio) / 100;
    uint32_t testDataCnt = dataset.data.size() - trainingDataCnt;

    if (trainingDataCnt == 0 || testDataCnt == 0) {
        throw runtime_error("Training data ratio is too extreme, empty training or test dataset");
    }

    convertedData.trainingDataCnt = trainingDataCnt;
    convertedData.testDataCnt = testDataCnt;

    mt19937 rng(seed);

    shuffle(dataset.data.begin(), dataset.data.end(), rng);

    trainingDataset.insert(trainingDataset.end(), dataset.data.begin(), dataset.data.begin() + trainingDataCnt);
    testDataset.insert(testDataset.end(), dataset.data.begin() + trainingDataCnt, dataset.data.end());
}

/**
 * @brief Prepares data structure for converted data according to generated thresholds and CGP bitwidth
 * 
 * Initializes `dstConvertedData` vector with empty bit slices with correct names and correct number of columns
 * 
 * @param srcDataset Source dataset to convert (training or test dataset)
 * @param dstConvertedData Output parameter, converted data in CGP data representation
 */
void DataConverter::prepareConvertedData(const vector<DataRow>& srcDataset, vector<bitSlice_s>& dstConvertedData) {
    uint64_t dataCnt = srcDataset.size();
    
    size_t columnCnt = ((dataCnt * cgpBitwidth) + 63) / 64;    // bitSliceSize

    for (size_t attrIndex = 0; attrIndex < dataset.attribs.size(); attrIndex++) {
        const threshold_s& thres = attributeThresholds[attrIndex];
        uint32_t rowsForAttr = thres.bitsNeeded / cgpBitwidth;
        
        for (uint32_t r = 0; r < rowsForAttr; r++) {
            string sliceName = thres.attributName + "_";
            for (uint32_t b = 0; b < cgpBitwidth; b++) {
                sliceName += to_string(r * cgpBitwidth + b);
                if (b < cgpBitwidth - 1) {
                    sliceName += ",";
                }
            }
            
            bitSlice_s dataRow{
                .sliceName = sliceName,
                .values = {}
            };
            for (size_t j = 0; j < columnCnt; j++) {
                dataRow.values.push_back(0);
            }
            dstConvertedData.push_back(dataRow);
        }
    }
}

/**
 * @brief Converts dataset structure (`vector<DataRow>`) to CGP data representation (`vector<BitSlice>`)
 * according to encoding modes for inputs and output
 * 
 * Function expects that `convertedData.n_i` and `convertedData.n_o` members are already filled with correct
 * number of bits needed for encoding inputs and output (this is done in `getThresholds` function). Function
 * also expects that `attributeThresholds` member is filled with correct thresholds for each attribute (also
 * done in `getThresholds` function).
 * 
 * @param srcDataset Source dataset to convert (training or test dataset)
 * @param dstConvertedData Output parameter, converted data in CGP data representation
 */
void DataConverter::convertDataset(const vector<DataRow>& srcDataset, vector<bitSlice_s>& dstConvertedData) {
    // prepare data structure
    prepareConvertedData(srcDataset, dstConvertedData);

    // convert data
    uint64_t dataCnt = srcDataset.size();
    
    for (size_t r = 0; r < dataCnt; r++) {
        // take one data row
        const DataRow& dataRow = srcDataset[r];
        uint32_t rowIndex = 0;

        for (size_t attrIndex = 0; attrIndex < dataset.attribs.size(); attrIndex++) {
            bool isInput = attrIndex < dataset.attribs.size() - 1;

            // take one value from this data row
            // take corresponding threshold
            // and take corresponding attribute struct
            const DataValue& val = dataRow[attrIndex];
            const threshold_s& thres = attributeThresholds[attrIndex];
            const Attribute& attrib = dataset.attribs[attrIndex];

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
            EncodingMode mode = isInput ? inputEncodMode : outputEncodMode;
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
            uint32_t bitsPerAttr = thres.bitsNeeded;

            for (uint32_t bit = 0; bit < bitsPerAttr; bit++) {
                uint32_t row = rowIndex + (bit / cgpBitwidth);

                uint32_t absoluteBitIndex = r * cgpBitwidth + (bit % cgpBitwidth);

                uint32_t column = absoluteBitIndex / 64;
                uint32_t bitInColumn = absoluteBitIndex % 64;

                uint64_t bitValue = (encodedValue >> bit) & 1U;

                dstConvertedData[row].values[column] |= (bitValue << bitInColumn);
            }

            rowIndex += (bitsPerAttr + cgpBitwidth - 1) / cgpBitwidth; // move to next row for next attribute
        }
    }
}

/**
 * @brief Initializes data conversion by calculating thresholds and splitting dataset
 * 
 * @param seed Seed for random shuffling of dataset before splitting into training and test data
 * 
 * @throws `invalid_argument` if DataConverter was initialized with unsupported encoding or threshold mode
 * @throws `runtime_error` if the training data ratio results in an empty training or test dataset
 */
void DataConverter::initConversion(uint32_t seed) {
    trainingDataset.clear();
    testDataset.clear();
    attributeThresholds = AttributeThresholds();
    convertedData = CGPData();

    getThresholds();

    splitData(seed);
}

/**
 * @brief Converts dataset to CGP data representation
 * 
 * @param dataset Dataset to convert
 * @param seed Seed for random shuffling of dataset before splitting into training and test data
 * 
 * @throws `invalid_argument` if DataConverter was initialized with unsupported encoding or threshold mode
 * @throws `runtime_error` if the training data ratio results in an empty training or test dataset
 */
void DataConverter::convertData(Dataset srcDataset, uint32_t seed) {
    dataset = srcDataset;

    initConversion(seed);

    convertDataset(trainingDataset, convertedData.trainingData);
    convertDataset(testDataset, convertedData.testData);
}

CGPData& DataConverter::getConvertedData() {
    return convertedData;
}

AttributeThresholds& DataConverter::getAttributeThresholds() {
    return attributeThresholds;
}