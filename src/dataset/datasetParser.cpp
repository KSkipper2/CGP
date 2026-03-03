/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 29.12.2025
 */

#include <string>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <exception>

#include "dataset/datasetParser.hpp"
#include "dataset/fileHandler.hpp"
#include "debugPrints.hpp"

using namespace std;


DatasetParser::DatasetParser() : dataset{}, state(RELATION) {}

/**
 * @brief Skips whitespace characters in the file stream
 * 
 * Skips only following whitespace characters: space, tab, vertical tab, form feed
 * (due to line counting is it necesary to not skip newlines)
 */
void DatasetParser::skipWhitespace() {
    char c = file.peek();
    while (c == ' ' || c == '\t' || c == '\v' || c == '\f') {
        if (!file.get(c)) {
            return;
        }
        c = file.peek();
    }
}

/**
 * @brief Skips to the beggining of the next line
 * 
 * Skips all whitespace characters first, then skips newline and optionally carriage return.
 * If unexpected character is encountered, function returns without consuming any characters
 */
void DatasetParser::skipToNewline() {
    skipWhitespace();
    char c;
    if (file.peek() == '\r') {
        file.get(c);
    }
    if (file.peek() == '\n') {
        file.get(c);
    }
}

/**
 * @brief Skips a line comment in the file stream
 * 
 * Skips all characters until newline or end of file is reached
 */
void DatasetParser::skipLineComment() {
    char c = file.peek();
    while (c != '\n' && c != '\r' && file.get(c)) {
        c = file.peek();
    }

    if (file.peek() == '\r') {
        file.get(c);
    }
    if (file.peek() == '\n') {
        file.get(c);
    }
}

/**
 * @brief Parses a string token that can be enclosed in quotes
 * 
 * Following formats are parsed: string, 'string', "string"
 * 
 * @param str Reference to string where the parsed value will be stored
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool DatasetParser::parseString(string& str) {
    skipWhitespace();

    char c = file.peek();
    if (c == '\'' || c == '\"') {
        c = file.get();

        str.clear();
        char nextChar = file.peek();
        while (nextChar != c) {
            if (file.get(c)) {
                str.push_back(c);
                nextChar = file.peek();
            } else {
                return false;
            }
        }

        nextChar = file.get();
        return true;
    } else {
        if (file >> str) {
            return true;
        } else {
            return false;
        }
    }
}

/**
 * @brief Parses nominal values from the file stream
 * 
 * Values are expected in the following format: "{value1,value2,valueN}",
 * no whitespace characters between values are allowed
 * 
 * @param values Reference to vector where the parsed values will be stored, vector is cleared before parsing
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool DatasetParser::parseNominal(vector<string>& values) {
    values.clear();
    skipWhitespace();

    char c = file.peek();
    if (c != '{') {
        return false;
    }

    file.get(c); // '{'

    c = file.peek();
    while (c != EOF && c != '}') {
        // read value
        string value = "";
        
        while (c != ',' && c != '}') {
            c = file.get();
            value.push_back(c);
            c = file.peek();
        }
        if (c == ',') {
            file.get(c); // ','
        }

        if (value.empty()) { // {,}
            return false;
        }

        values.push_back(value);

        c = file.peek();
    }
    if (c != '}') {
        return false;
    }
    file.get(c); // '}'
    
    if (values.empty()) { // {}
        return false;
    }

    return true;
}

/**
 * @brief Transfroms string to uppercase
 * 
 * @param str Reference to string to be transformed
 */
void DatasetParser::toUpper(string& str) {
    transform(str.begin(), str.end(), str.begin(), ::toupper);
}

/**
 * @brief Parses @RELATION line from the dataset file
 * 
 * Parses the dataset name and updates the parse state to ATTRIBUTE
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool DatasetParser::parseRelation() {
    string word;

    if (!(file >> word)) {
        return false;
    }

    toUpper(word);
    if (word != "RELATION") {
        return false;
    }

    if (!parseString(dataset.name)) {
        return false;
    }
    state = ATTRIBUTE;
    skipToNewline();
    return true;
}

/**
 * @brief Parses @ATTRIBUTE or @DATA line from the dataset file
 * 
 * If @ATTRIBUTE is parsed, the attribute is added to the dataset struct.
 * If @DATA is parsed, the parse state is updated to DATA
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool DatasetParser::parseAttribute() {
    string word;

    if (!(file >> word)) {
        return false;
    }

    toUpper(word);
    if (word == "ATTRIBUTE") {
        Attribute attr;

        if (!parseString(attr.name)) {
            return false;
        }

        skipWhitespace();
        char c = file.peek();
        if (c == '{') {
            attr.type = NOMINAL;

            if (!parseNominal(attr.nominalValues)) {
                return false;
            }
        } else {
            if (!(file >> word)) {
                return false;
            }
    
            toUpper(word);
            if (word == "NUMERIC") {
                attr.type = NUMERIC;
            } else if (word == "REAL") {
                attr.type = REAL;
            } else if (word == "INTEGER") {
                attr.type = INTEGER;
            } else {
                // NOTE: String is not supported, for this application this argument type cannot be represented
                cerr << "ERROR: Unknown attribute type" << endl;
                return false;
            }
        }

        dataset.attribs.push_back(attr);
    } else if (word == "DATA") {
        if (dataset.attribs.size() == 0) {
            cerr << "ERROR: No attributes defined before @DATA" << endl;
            return false;
        }
        state = DATA;
    } else {
        cerr << "ERROR: Incorrect keyword" << endl;
        return false;
    }

    skipToNewline();
    return true;
}

/**
 * @brief Parses a data row from the dataset file
 * 
 * Expected format: "value1,value2,valueN", no whitespace characters between values are allowed
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed 
 */
bool DatasetParser::parseData() {
    DataRow dataRow;

    for (size_t i = 0; i < dataset.attribs.size(); i++) {
        char c;
        string numberStr;
        DataValue value;

        switch (dataset.attribs[i].type) {
            case NUMERIC:
                if (!(file >> value.numericValue)) {
                    return false;
                }

                if (value.numericValue < dataset.attribs[i].minValue) {
                    dataset.attribs[i].minValue = value.numericValue;
                }
                if (value.numericValue > dataset.attribs[i].maxValue) {
                    dataset.attribs[i].maxValue = value.numericValue;
                }
                break;
            case REAL:
                if (!(file >> value.realValue)) {
                    return false;
                }

                if (value.realValue < dataset.attribs[i].minValue) {
                    dataset.attribs[i].minValue = value.realValue;
                }
                if (value.realValue > dataset.attribs[i].maxValue) {
                    dataset.attribs[i].maxValue = value.realValue;
                }
                break;
            case INTEGER:
                if (!(file >> value.integerValue)) {
                    return false;
                }

                if (value.integerValue < dataset.attribs[i].minValue) {
                    dataset.attribs[i].minValue = value.integerValue;
                }
                if (value.integerValue > dataset.attribs[i].maxValue) {
                    dataset.attribs[i].maxValue = value.integerValue;
                }
                break;
            case NOMINAL: {
                char p = file.peek();
                string NomValue = "";

                while (p != ',' && p != '\n' && p != '\r' && p != EOF) {
                    file.get(p);
                    NomValue.push_back(p);
                    p = file.peek();
                }

                bool found = false;
                for (size_t j = 0; j < dataset.attribs[i].nominalValues.size(); j++) {
                    if (dataset.attribs[i].nominalValues[j] == NomValue) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    return false;
                }
                
                value.nominalValue = NomValue;
                break;
            }
            default:
                return false;
        }

        if (i < dataset.attribs.size() - 1) {
            c = file.peek();
            if (c != ',') {
                return false;
            }
            file.get(c); // ','
        }

        dataRow.push_back(value);
    }

    dataset.data.push_back(dataRow);
    skipToNewline();
    return true;
}

/**
 * @brief Initializes parsing by opening the dataset file
 * 
 * @param filePath Path to the dataset file
 * 
 * @return `true` If file was opened successfully
 * @return `false` If file could not be opened
 */
bool DatasetParser::initParse(string filePath) {
    dataset = Dataset{};
    state = RELATION;
    
    try {
        file = openFile(filePath);
        return true;
    } catch (const exception& e) {
        return false;
    }
}

/**
 * @brief Parses the dataset file into Dataset structure
 * 
 * Main logic for dataset parsing
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool DatasetParser::parseFile() {
    long lineNum = 1;

    char c;
    string word;
    skipWhitespace();

    c = file.peek();
    while (c != EOF) {
        // beggining of line

        switch (state) {
            case RELATION:
                if (c == '@') {
                    file.get(c); // '@'
                    if (!parseRelation()) {
                        cerr << "ERROR: Could not parse dataset, failed to parse @RELATION at line " << lineNum << endl;
                        return false;
                    }
                } else if (c == '%') {
                    skipLineComment();
                } else if (c == '\n' || c == '\r') {
                    skipToNewline();
                } else {
                    cerr << "ERROR: Could not parse dataset, incorrect syntax, parsed '" << c << "' expected '@RELATION' at line " << lineNum << endl;
                    return false;
                }

                break;
            case ATTRIBUTE:
                if (c == '@') {
                    file.get(c); // '@'
                    if (!parseAttribute()) {
                        cerr << "ERROR: Could not parse dataset, failed to parse @ATTRIBUTE or @DATA at line " << lineNum << endl;
                        return false;
                    }
                } else if (c == '%') {
                    skipLineComment();
                } else if (c == '\n' || c == '\r') {
                    skipToNewline();
                } else {
                    cerr << "ERROR: Could not parse dataset, incorrect syntax, parsed '" << c << "' expected '@ATTRIBUTE' or '@DATA' at line " << lineNum << endl;
                    return false;
                }
                
                break;
            default:
                // DATA
                if (c == '%') {
                    skipLineComment();
                } else if (c == '\n' || c == '\r') {
                    skipToNewline();
                } else {
                    if (!parseData()) {
                        cerr << "ERROR: Could not parse dataset, failed to parse data row at line " << lineNum << endl;
                        return false;
                    }
                }

                break;
        }

        lineNum++;
        skipWhitespace();
        c = file.peek();
    }

    return true;
}

/**
 * @brief Parses the dataset file into Dataset structure
 * 
 * @param filePath Path to the dataset file
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool DatasetParser::parseDataset(string filePath) {
    if (!initParse(filePath)) {
        return false;
    }

    if (!parseFile()) {
        return false;
    }

    closeFile(file);
    return true;
}

/**
 * @brief Returns reference to parsed dataset
 * 
 * This function should be called after successful parsing of the dataset file,
 * otherwise returned dataset is empty (initialized empty struct)
 * 
 * @return Reference to parsed dataset struct
 */
Dataset& DatasetParser::getDataset() {
    return dataset;
}