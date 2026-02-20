/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 29.12.2025
 */

#ifndef DATASET_PARSER_HPP
#define DATASET_PARSER_HPP

#include <string>
#include <vector>
#include <limits>
#include <cstdint>
#include <fstream>

using namespace std;


enum AttributeType {
    NUMERIC,
    REAL,
    INTEGER,
    NOMINAL
};

struct Attribute {
    string name;
    AttributeType type;
    // only for NOMINAL type
    vector<string> nominalValues;
    // only for NUMERIC, REAL and INTEGER types, for training data conversion (must be used after parsing and dividing dataset into training and test data)
    double minValue = numeric_limits<double>::max();
    double maxValue = numeric_limits<double>::lowest();
};

/**
 * @brief Data structure for storing parsed dataset data
 * 
 * For easier implementation and because it is not that important,
 * this data structure is struct instead of union. However, it is 
 * expected that only one of the members will be used at a time
 * (as in union data structures).
 */
struct DataValue {
    double numericValue;
    double realValue;
    uint64_t integerValue;
    string nominalValue;
};

using DataRow = vector<DataValue>;

struct Dataset {
    string name;
    vector<Attribute> attribs;
    vector<DataRow> data;
};

enum ParseState {
    RELATION,
    ATTRIBUTE,
    DATA
};


class DatasetParser {
    private:
        Dataset dataset;
        ifstream file;

        ParseState state;

        void skipWhitespace();
        void skipToNewline();
        void skipLineComment();
        bool parseString(string& str);
        bool parseNominal(vector<string>& values);
        void toUpper(string& str);

        bool parseRelation();
        bool parseAttribute();
        bool parseData();

        bool initParse(string filePath);
        bool parseFile();
    
    public:
        DatasetParser();
        ~DatasetParser() = default;

        bool parseDataset(string filePath);
        Dataset& getDataset();
};

#endif // DATASET_PARSER_HPP