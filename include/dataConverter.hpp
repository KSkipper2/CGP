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
#include "argParser.hpp"
#include "constants.hpp"

using namespace std;


using threshold = vector<double>;
using AttributeThresholds = vector<threshold>;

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
    uint32_t n_i; // number of input bits
    uint32_t n_o; // number of output bits

    vector<BitSlice> trainingData;
    uint64_t trainingDataCnt;
    
    vector<BitSlice> testData;
    uint64_t testDataCnt;
};



class DataConverter {
    private:
        // configuration
        uint32_t cgpBitwidth;
        uint32_t trainingDataRatio;
        uint32_t maxBitsPerInput;
        uint32_t maxBitsPerOutput;
        EncodingMode inputEncodMode;
        ThresholdMode inputThresMode;
        EncodingMode outputEncodMode;
        ThresholdMode outputThresMode;

        // source data
        Dataset dataset;                    // TODO memory optimization
        vector<DataRow> trainingDataset;
        vector<DataRow> testDataset;
        
        AttributeThresholds attributeThresholds;
        
        // converted data
        CGPData convertedData;

        uint32_t maxValueCnt(EncodingMode mode, uint32_t maxBits);
        uint32_t integerValueCnt(uint32_t attributeIndex, EncodingMode mode);
        void sortByAttribute(uint32_t attributeIndex);
        
        bool getValueCnt(uint32_t attributeIndex, EncodingMode mode, uint32_t& valueCnt, uint32_t& bitsNeeded);
        bool getAttributeThreshold(uint32_t attributeIndex, ThresholdMode thresholdMode, uint32_t thresholdCnt,  threshold& resultThreshold);
        
        uint32_t convertAttribute(uint32_t attributeIndex, EncodingMode encodingMode, ThresholdMode thresholdMode, threshold& resultThreshold);
        bool convertInputs();
        bool convertOutputs();
        
        bool splitData();
        bool getThresholds();
        void convertDataset(const vector<DataRow>& srcDataset, vector<BitSlice>& dstConvertedData);
        
        bool initConversion();
        void convert();
    public:
        DataConverter(DataConverterConfig config);
        ~DataConverter() = default;

        bool convertData(Dataset srcDataset);
        CGPData& getConvertedData();
        AttributeThresholds& getAttributeThresholds();
};

#endif // DATA_CONVERTER_HPP