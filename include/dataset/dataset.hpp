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
    NOMINAL,
    STRING
};

struct Attribute {
    string name;
    AttributeType type;
    struct nominalValues_s { // only for NOMINAL type
        int count;
        vector<string> values;
    } nominalValues;
};

struct dataValue {
    double numericValue = 0.0;
    double realValue = 0.0;
    long long integerValue = 0;
    string nominalValue;
    string stringValue;
};

struct Data {
    vector<dataValue> values;
};

struct DatasetCharacteristics {
    string name;
    int attribCnt;
    vector<Attribute> attribs;
    vector<Data> data;
};



class Dataset {
        string name;
        int argCnt;
        vector<AttributeType> attributes;
};


#endif // DATASET_HPP