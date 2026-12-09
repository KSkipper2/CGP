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

#include "datasetParser.hpp"
#include "argParser.hpp"
#include "constants.hpp"
#include "runSettings.hpp"

using namespace std;


struct threshold_s {
    string attributName;
    uint32_t bitsNeeded; // for cases, where threshold values cnt is reduced due to repetitive values
    vector<double> values;
};

using AttributeThresholds = vector<threshold_s>;

struct bitSlice_s {
    string sliceName;           // e.g. "arg_x_bit_0", "arg_y_bits_2_3", ...
    vector<uint64_t> values;    // BitSlice = vector of all n-th bits of all data instances for given argument (input/output)
};    

/**
 * @brief Data structure for storing converted dataset data
 * 
 * Data are distributed into training and test data, each of them
 * is stored as vector of uint64_t (`BitSlice`), where each `BitSlice` represents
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
    uint32_t n_i;            // number of input slices (number of input bits divided by bitwidth)
    uint32_t n_o;            // number of output slices (number of output bits divided by bitwidth)
    uint32_t outputClassCnt; // number of valid output values (nominal value count or thresCnt + 1 in case the attribut is numeric)
    EncodingMode outputEncoding;    // duplicite information, but necesary due to CGP class needing to decode bit values in metric evaluation

    vector<bitSlice_s> trainingData;
    uint64_t trainingDataCnt;
    
    vector<bitSlice_s> testData;
    uint64_t testDataCnt;
};


/**
 * @brief Class for converting dataset data into internal data representation
 */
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

        
        uint32_t getMaxValueCnt(uint32_t attributeIndex, EncodingMode mode);
        // TODO rework as one(/two) function/s
        uint32_t numericCnt(uint32_t attributeIndex, uint32_t maxValueCnt);
        uint32_t realCnt(uint32_t attributeIndex, uint32_t maxValueCnt);
        uint32_t integerCnt(uint32_t attributeIndex, uint32_t maxValueCnt);
        uint32_t nominalCnt(uint32_t attributeIndex, uint32_t maxValueCnt);
        
        uint32_t getMaxAttributeValueCnt(uint32_t attributeIndex, EncodingMode mode);
        void sortByAttribute(uint32_t attributeIndex);
        
        uint32_t getMaxThreshCnt(uint32_t attributeIndex, EncodingMode mode);
        threshold_s getThreshByQuantization(uint32_t attributeIndex, uint32_t maxThesholds);
        threshold_s getThreshByQuantiles(uint32_t attributeIndex, uint32_t maxThesholds);
        threshold_s getThreshByKMeans(uint32_t attributeIndex, uint32_t maxThesholds);
        void alignToCGPBitwidth(uint32_t attributeIndex, EncodingMode mode, threshold_s& threshold);
        
        threshold_s getAttributeThreshold(uint32_t attributeIndex, EncodingMode encodingMode, ThresholdMode thresholdMode);
        
        void getThresholds();
        void splitData(uint32_t seed);
        void prepareConvertedData(const vector<DataRow>& srcDataset, vector<bitSlice_s>& dstConvertedData);
        
        void initConversion(uint32_t seed);
        void convertDataset(const vector<DataRow>& srcDataset, vector<bitSlice_s>& dstConvertedData);
    public:
        DataConverter(DataConverterConfig config);
        ~DataConverter() = default;

        void convertData(Dataset srcDataset, uint32_t seed);
        CGPData& getConvertedData();
        AttributeThresholds& getAttributeThresholds();
};

#endif // DATA_CONVERTER_HPP