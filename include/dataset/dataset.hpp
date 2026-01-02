/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 29.12.2025
 */

#ifndef DATASET_HPP
#define DATASET_HPP

#include <string>
#include <vector>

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
    vector<string> nominalValues; // only for NOMINAL type
};

// Only one of the struct members is used at a time (based on AttributeType)
// (Union doesn't support complex types) // TODO char[256] + check => union
struct dataValue {
    double numericValue = 0.0;
    double realValue = 0.0;
    long long integerValue = 0;
    string nominalValue;
};

struct Data {
    vector<dataValue> values;
};

struct DatasetCharacteristics {
    string name;
    vector<Attribute> attribs;
    vector<Data> data;
};



class Dataset {
        string name;
        int argCnt;
        vector<AttributeType> attributes;
};


#endif // DATASET_HPP