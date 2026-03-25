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

#include "datasetParser.hpp"
#include "fileHandler.hpp"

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
 * @throws `runtime_error` If expected string token cannot be parsed
 */
void DatasetParser::parseString(string& str) {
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
                throw runtime_error("Failed to read expected string token from file");
            }
        }

        nextChar = file.get();
    } else if (file >> str) {
        return;
    } else {
        throw runtime_error("Failed to read expected string token from file");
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
 * @throws `runtime_error` If expected nominal values cannot be parsed (missing '{' or '}', empty values, etc.)
 */
void DatasetParser::parseNominal(vector<string>& values) {
    values.clear();
    skipWhitespace();

    char c = file.peek();
    if (c != '{') {
        throw runtime_error("Expected '{' at the start of nominal values list");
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
            throw runtime_error("Empty nominal value is not allowed");
        }

        values.push_back(value);

        c = file.peek();
    }
    if (c != '}') {
        throw runtime_error("Expected '}' at the end of nominal values list");
    }
    file.get(c); // '}'
    
    if (values.empty()) { // {}
        throw runtime_error("Empty nominal values list is not allowed");
    }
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
 * @throws `runtime_error` If expected @RELATION line cannot be parsed (missing @RELATION keyword, missing dataset name, etc.)
 */
void DatasetParser::parseRelation() {
    string word;

    if (!(file >> word)) {
        throw runtime_error("Failed to read expected @RELATION keyword from file");
    }

    toUpper(word);
    if (word != "RELATION") {
        throw runtime_error("Expected @RELATION keyword at the beginning of the file");
    }

    parseString(dataset.name);
    state = ATTRIBUTE;
    skipToNewline();
}

/**
 * @brief Parses @ATTRIBUTE or @DATA line from the dataset file
 * 
 * If @ATTRIBUTE is parsed, the attribute is added to the dataset struct.
 * If @DATA is parsed, the parse state is updated to DATA
 * 
 * @throws `runtime_error` If expected @ATTRIBUTE or @DATA line cannot be parsed (missing @ATTRIBUTE or @DATA keyword, missing attribute name or type, etc.)
 */
void DatasetParser::parseAttribute() {
    string word;

    if (!(file >> word)) {
        throw runtime_error("Failed to read expected @ATTRIBUTE or @DATA keyword from file");
    }

    toUpper(word);
    if (word == "ATTRIBUTE") {
        Attribute attr;

        parseString(attr.name);

        skipWhitespace();
        char c = file.peek();
        if (c == '{') {
            attr.type = NOMINAL;
            parseNominal(attr.nominalValues);
        } else {
            if (!(file >> word)) {
                throw runtime_error("Failed to read expected attribute type from file");
            }
    
            toUpper(word);
            if (word == "NUMERIC") {
                attr.type = NUMERIC;
            } else if (word == "REAL") {
                attr.type = REAL;
            } else if (word == "INTEGER") {
                attr.type = INTEGER;
            } else if (word == "STRING") {
                // NOTE: String is not supported, because for this application this argument type cannot be represented
                throw runtime_error("STRING attribute type is not supported");
            } else {
                throw runtime_error("Unknown attribute type: " + word);
            }
        }

        dataset.attribs.push_back(attr);
    } else if (word == "DATA") {
        if (dataset.attribs.size() == 0) {
            throw runtime_error("No attributes defined before @DATA");
        }
        state = DATA;
    } else {
        throw runtime_error("Expected @ATTRIBUTE or @DATA keyword");
    }

    skipToNewline();
}

/**
 * @brief Parses a data row from the dataset file
 * 
 * Expected format: "value1,value2,valueN", no whitespace characters between values are allowed
 * 
 * @throws `runtime_error` If expected data row cannot be parsed (missing values, incorrect value format, unknown nominal value, etc.)
 */
void DatasetParser::parseData() {
    DataRow dataRow;

    for (size_t i = 0; i < dataset.attribs.size(); i++) {
        char c;
        string numberStr;
        DataValue value;

        switch (dataset.attribs[i].type) {
            case NUMERIC:
                if (!(file >> value.numericValue)) {
                    throw runtime_error("Failed to read expected numeric value from file");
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
                    throw runtime_error("Failed to read expected real value from file");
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
                    throw runtime_error("Failed to read expected integer value from file");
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
                    throw runtime_error("Unknown nominal value: " + NomValue + " for attribute: " + dataset.attribs[i].name);
                }
                
                value.nominalValue = NomValue;
                break;
            }
            default:
                throw runtime_error("Unknown attribute type");
        }

        if (i < dataset.attribs.size() - 1) {
            c = file.peek();
            if (c != ',') {
                throw runtime_error("Expected ',' between values in data row");
            }
            file.get(c); // ','
        }

        dataRow.push_back(value);
    }

    dataset.data.push_back(dataRow);
    skipToNewline();
}

/**
 * @brief Parses the dataset file into Dataset structure
 * 
 * Main logic for dataset parsing
 * 
 * @throws `runtime_error` If expected syntax is not met at any point during parsing (missing keywords, missing values, incorrect value format, etc.)
 */
void DatasetParser::parseFile() {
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
                    parseRelation();
                } else if (c == '%') {
                    skipLineComment();
                } else if (c == '\n' || c == '\r') {
                    skipToNewline();
                } else {
                    throw runtime_error("Incorrect syntax, expected '@RELATION' at line " + to_string(lineNum));
                }

                break;
            case ATTRIBUTE:
                if (c == '@') {
                    file.get(c); // '@'
                    parseAttribute();
                } else if (c == '%') {
                    skipLineComment();
                } else if (c == '\n' || c == '\r') {
                    skipToNewline();
                } else {
                    throw runtime_error("Incorrect syntax, expected '@ATTRIBUTE' or '@DATA' at line " + to_string(lineNum));
                }
                
                break;
            default:
                // DATA
                if (c == '%') {
                    skipLineComment();
                } else if (c == '\n' || c == '\r') {
                    skipToNewline();
                } else {
                    parseData();
                }

                break;
        }

        lineNum++;
        skipWhitespace();
        c = file.peek();
    }
}

/**
 * @brief Parses the dataset file into Dataset structure
 * 
 * @param filePath Path to the dataset file
 * 
 * @throws `runtime_error` If file cannot be opened or if expected syntax is not met at any point during parsing (missing keywords, missing values, incorrect value format, etc.)
 */
void DatasetParser::parseDataset(string filePath) {
    dataset = Dataset{};
    state = RELATION;
    file = openFile(filePath);

    parseFile();

    closeFile(file);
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