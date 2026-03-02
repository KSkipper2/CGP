/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 17.02.2025
 */

#ifndef DATA_CONVERTER_HPP
#define DATA_CONVERTER_HPP

#include <cstdint>
#include <vector>

#include "dataset/datasetParser.hpp"

using namespace std;


#define CGP_BITWIDTH 1

#define DEFAULT_TRAINING_DATA_RATIO 80

#define MAX_BITS_PER_INPUT 4
#define MAX_BITS_PER_OUTPUT 8

/**
 * @brief Thresholding modes for input conversion
 * 
 * Each dataset attribute is converted to binary representation based on selected thresholding mode.
 * 
 * Threshold modes:
 * 
 *  - `QUANTIZATION`: value range is divided into equal sized intervals    
 * 
 *  - `QUANTILES`: thresholds are selected so that each interval contains approximately same number of values
 */
enum ThresholdMode {
    QUANTIZATION,
    QUANTILES
};

/**
 * @brief Encoding modes for input (and output) conversion
 * 
 * All data values are converted to binary representation before being processed by CGP based on
 * selected encoding mode. It is recommended to use BINARY or GRAY_CODE encoding for inputs and
 * ONE_HOT encoding for outputs.
 * 
 * The number of bits used for encoding is determined automatically based on number of unique values.
 * Minimum number of bits per input is 1 and maximum is defined by MAX_BITS_PER_INPUT constant. It is 
 * advised to use maximum of 4 bits per input, as it greatly increases computational time.
 * 
 * Encoding modes: self-explanatory
 */
enum EncodingMode {
    BINARY,
    GRAY_CODE,
    ONE_HOT
};

struct threshold {
    vector<double> values; // TODO just do alias
};

struct AttributeThresholds {
    vector<threshold> inputThresholds;
    threshold outputThreshold;
};

// vector of all n-th bits of all data instances for given argument (input/output)
using BitSlice = vector<uint64_t>;

/**
 * @brief Data structure for storing converted dataset data
 * 
 * Data are distributed into training and test data, each of them
 * is stored as vector of `BitSlice`, where each `BitSlice` represents
 * `CGP_BITWIDTH` bit of all data instances for given input/output.
 * For this reason there need to be Cnt variables for cutting out
 * irrelevant bits in the last data vector (when number of data instances
 * is not divisible by 64)
 * 
 * If dataset looks like this:
 * arg_x
 * arg_y
 * arg_z
 * 
 * @data
 * x1,y1,z1
 * x2,y2,z2
 * x3,y3,z3
 * ...
 * 
 * Then transformed data are translated and will look like this: (vector<BitSlice>)
 * CGP_BITWIDTH = 1:
 * [x1_bit_0, x2_bit_0, x3_bit_0, ... ] // arg_x_bit_0
 * [x1_bit_1, x2_bit_1, x3_bit_1, ... ] // arg_x_bit_1
 * [y1_bit_0, y2_bit_0, y3_bit_0, ... ] // arg_y_bit_0
 * [y1_bit_1, y2_bit_1, y3_bit_1, ... ] // arg_y_bit_1
 * [y1_bit_2, y2_bit_2, y3_bit_2, ... ] // arg_y_bit_2
 * [y1_bit_3, y2_bit_3, y3_bit_3, ... ] // arg_y_bit_3
 * ...
 * 
 * CGP_BITWIDTH = 2:
 * [x1_bit_0, x1_bit_1, x2_bit_0, x2_bit_1, x3_bit_0, x3_bit_1, ... ] // arg_x_bits_0_1
 * [y1_bit_0, y1_bit_1, y2_bit_0, y2_bit_1, y3_bit_0, y3_bit_1, ... ] // arg_y_bits_0_1
 * [y1_bit_2, y1_bit_3, y2_bit_2, y2_bit_3, y3_bit_2, y3_bit_3, ... ] // arg_y_bits_2_3
 * ...
 */
struct CGPData {
    uint32_t n_i;
    uint32_t n_o;

    vector<BitSlice> trainingData;
    uint64_t trainingDataCnt;
    
    vector<BitSlice> testData;
    uint64_t testDataCnt;
};



class DataConverter {
    private:
        CGPData convertedData;

        uint32_t dataRatio;
        vector<DataRow> trainingDataset;
        vector<DataRow> testDataset;
        vector<Attribute> attributes;

        AttributeThresholds attributeThresholds; // TODO don't split, just one vector

        uint32_t maxValueCnt(EncodingMode mode, uint32_t maxBits);
        uint32_t integerValueCnt(uint32_t attributeIndex, EncodingMode mode);
        
        bool calculateAttributeLimits(uint32_t attributeIndex);
        bool getValueCnt(uint32_t attributeIndex, EncodingMode mode, uint32_t& valueCnt, uint32_t& bitsNeeded);
        bool getAttributeThreshold(uint32_t attributeIndex, ThresholdMode thresholdMode, uint32_t thresholdCnt,  threshold& resultThreshold);
        
        uint32_t convertAttribute(uint32_t attributeIndex, EncodingMode encodingMode, ThresholdMode thresholdMode, threshold& resultThreshold);
        bool convertInputs(EncodingMode inputEncodMode, ThresholdMode inputThresMode);
        bool convertOutputs(EncodingMode outputEncodMode, ThresholdMode outputThresMode);
        
        bool splitData(const Dataset& dataset);
        bool getThresholds(EncodingMode inputEncodMode, ThresholdMode inputThresMode, EncodingMode outputEncodMode, ThresholdMode outputThresMode);
        void convertDataset(const vector<DataRow>& srcDataset, vector<BitSlice>& dstConvertedData, EncodingMode inputEncodMode, EncodingMode outputEncodMode);
        
        bool initConversion(const Dataset& dataset, EncodingMode inputEncodMode, ThresholdMode inputThresMode, EncodingMode outputEncodMode, ThresholdMode outputThresMode);
        void convert(EncodingMode inputEncodMode, EncodingMode outputEncodMode);
    public:
        DataConverter(uint32_t trainingDataRatio = DEFAULT_TRAINING_DATA_RATIO);
        ~DataConverter() = default;

        bool convertData(const Dataset& dataset, EncodingMode inputEncodMode = GRAY_CODE, ThresholdMode inputThresMode = QUANTILES, EncodingMode outputEncodMode = ONE_HOT, ThresholdMode outputThresMode = QUANTILES);
        CGPData& getConvertedData();
        AttributeThresholds& getAttributeThresholds();
};

#endif // DATA_CONVERTER_HPP