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
#include "dataset/dataset.hpp"
#include "dataset/fileHandler.hpp"
#include "debugPrints.hpp"

using namespace std;


/**
 * @brief Skips whitespace characters in the file stream
 * 
 * Skips only following whitespace characters: space, tab, vertical tab, form feed
 * (due to line counting is it necesary to not skip newlines)
 * 
 * @param file File stream object
 */
void skipWhitespace(ifstream& file) {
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
void skipToNewline(ifstream& file) {
    skipWhitespace(file);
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
 * 
 * @param file File stream object
 */
void skipLineComment(ifstream& file) {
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
 * @param file File stream object
 * @param str Reference to string where the parsed value will be stored
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool parseString(ifstream& file, string& str) {
    skipWhitespace(file);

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
 * @brief Transfroms string to uppercase
 * 
 * @param str Reference to string to be transformed
 */
void toUpper(string& str) {
    transform(str.begin(), str.end(), str.begin(), ::toupper);
}

/**
 * @brief Parses nominal values from the file stream
 * 
 * Values are expected in the following format: "{value1,value2,valueN}",
 * no whitespace characters between values are allowed
 * 
 * @param file File stream object
 * @param values Reference to vector where the parsed values will be stored, vector is cleared before parsing
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool parseNominal(ifstream& file, vector<string>& values) {
    values.clear();
    skipWhitespace(file);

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
 * @brief Parses @RELATION line from the dataset file
 * 
 * Parses the dataset name and updates the parse state to ATTRIBUTE
 * 
 * @param datasetName Reference to string where the parsed dataset name will be stored
 * @param file File stream object
 * @param state Reference to current parse state, will be updated to ATTRIBUTE on success
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool parseRelation( string& datasetName, ifstream& file, ParseState& state) {
    string word;

    if (!(file >> word)) {
        return false;
    }

    toUpper(word);
    if (word != "RELATION") {
        return false;
    }

    if (!parseString(file, datasetName)) {
        return false;
    }
    state = ATTRIBUTE;
    skipToNewline(file);
    return true;
}

/**
 * @brief Parses @ATTRIBUTE or @DATA line from the dataset file
 * 
 * If @ATTRIBUTE is parsed, the attribute is added to the dataset characteristics.
 * If @DATA is parsed, the parse state is updated to DATA
 * 
 * @param dataset Reference to DatasetCharacteristics where the parsed attribute will be added
 * @param file File stream object
 * @param state Reference to current parse state, will be updated to DATA on parsing @DATA
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool parseAttribute(vector<Attribute>& attribs, ifstream& file, ParseState& state) {
    string word;

    if (!(file >> word)) {
        return false;
    }

    toUpper(word);
    if (word == "ATTRIBUTE") {
        Attribute attr;

        if (!parseString(file, attr.name)) {
            return false;
        }

        skipWhitespace(file);
        char c = file.peek();
        if (c == '{') {
            attr.type = NOMINAL;

            if (!parseNominal(file, attr.nominalValues)) {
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

        attribs.push_back(attr);
    } else if (word == "DATA") {
        if (attribs.size() == 0) {
            cerr << "ERROR: No attributes defined before @DATA" << endl;
            return false;
        }
        state = DATA;
    } else {
        cerr << "ERROR: Incorrect keyword" << endl;
        return false;
    }

    skipToNewline(file);
    return true;
}

/**
 * @brief Parses a data row from the dataset file
 * 
 * Expected format: "value1,value2,valueN", no whitespace characters between values are allowed
 * 
 * @param attribs Reference to vector of Attributes defining the value types in every data row
 * @param data Reference to vector of Data where the parsed data row will be added
 * @param file File stream object
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed 
 */
bool parseData(vector<Attribute>& attribs, vector<Data>& data, ifstream& file) {
    Data dataRow;

    for (size_t i = 0; i < attribs.size(); i++) {
        char c;
        string numberStr;
        dataValue value;

        switch (attribs[i].type) {
            case NUMERIC:
                if (!(file >> value.numericValue)) {
                    return false;
                }

                if (value.numericValue < attribs[i].minValue) {
                    attribs[i].minValue = value.numericValue;
                }
                if (value.numericValue > attribs[i].maxValue) {
                    attribs[i].maxValue = value.numericValue;
                }
                break;
            case REAL:
                if (!(file >> value.realValue)) {
                    return false;
                }

                if (value.numericValue < attribs[i].minValue) {
                    attribs[i].minValue = value.numericValue;
                }
                if (value.numericValue > attribs[i].maxValue) {
                    attribs[i].maxValue = value.numericValue;
                }
                break;
            case INTEGER:
                if (!(file >> value.integerValue)) {
                    return false;
                }

                if (value.numericValue < attribs[i].minValue) {
                    attribs[i].minValue = value.numericValue;
                }
                if (value.numericValue > attribs[i].maxValue) {
                    attribs[i].maxValue = value.numericValue;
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
                for (size_t j = 0; j < attribs[i].nominalValues.size(); j++) {
                    if (attribs[i].nominalValues[j] == NomValue) {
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

        if (i < attribs.size() - 1) {
            c = file.peek();
            if (c != ',') {
                return false;
            }
            file.get(c); // ','
        }

        dataRow.values.push_back(value);
    }

    data.push_back(dataRow);
    skipToNewline(file);
    return true;
}

/**
 * @brief Initializes parsing by opening the dataset file
 * 
 * @param file Reference to ifstream object where the opened file will be stored
 * @param filePath Path to the dataset file
 * 
 * @return `true` If file was opened successfully
 * @return `false` If file could not be opened
 */
bool initParse(ifstream& file, string filePath) {
    try {
        file = openFile(filePath);
        return true;
    } catch (const exception& e) {
        return false;
    }
}

/**
 * @brief Parses the dataset file into DatasetCharacteristics structure
 * 
 * Main logic for dataset parsing
 * 
 * @param dataset Reference to DatasetCharacteristics where the parsed dataset will be stored
 * @param file Reference to ifstream object of the opened dataset file
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool parseFile(DatasetCharacteristics& dataset, ifstream& file) {
    ParseState state = RELATION;
    long lineNum = 1;

    char c;
    string word;
    skipWhitespace(file);

    c = file.peek();
    while (c != EOF) {
        // beggining of line

        switch (state) {
            case RELATION:
                if (c == '@') {
                    file.get(c); // '@'
                    if (!parseRelation(dataset.name, file, state)) {
                        cerr << "ERROR: Could not parse dataset, failed to parse @RELATION at line " << lineNum << endl;
                        return false;
                    }
                } else if (c == '%') {
                    skipLineComment(file);
                } else if (c == '\n' || c == '\r') {
                    skipToNewline(file);
                } else {
                    cerr << "ERROR: Could not parse dataset, incorrect syntax, parsed '" << c << "' expected '@RELATION' at line " << lineNum << endl;
                    return false;
                }

                break;
            case ATTRIBUTE:
                if (c == '@') {
                    file.get(c); // '@'
                    if (!parseAttribute(dataset.attribs, file, state)) {
                        cerr << "ERROR: Could not parse dataset, failed to parse @ATTRIBUTE or @DATA at line " << lineNum << endl;
                        return false;
                    }
                } else if (c == '%') {
                    skipLineComment(file);
                } else if (c == '\n' || c == '\r') {
                    skipToNewline(file);
                } else {
                    cerr << "ERROR: Could not parse dataset, incorrect syntax, parsed '" << c << "' expected '@ATTRIBUTE' or '@DATA' at line " << lineNum << endl;
                    return false;
                }
                
                break;
            default:
                // DATA
                if (c == '%') {
                    skipLineComment(file);
                } else if (c == '\n' || c == '\r') {
                    skipToNewline(file);
                } else {
                    if (!parseData(dataset.attribs, dataset.data, file)) {
                        cerr << "ERROR: Could not parse dataset, failed to parse data row at line " << lineNum << endl;
                        return false;
                    }
                }

                break;
        }

        lineNum++;
        skipWhitespace(file);
        c = file.peek();
    }

    return true;
}

/**
 * @brief Parses the dataset file into DatasetCharacteristics structure
 * 
 * @param dataset Reference to DatasetCharacteristics where the parsed dataset will be stored
 * @param filePath Path to the dataset file
 * 
 * @return `true` If parsing was successful
 * @return `false` If parsing failed
 */
bool parseDataset(DatasetCharacteristics& dataset, string filePath) {
    ifstream file;
    if (!initParse(file, filePath)) {
        return false;
    }

    if (!parseFile(dataset, file)) {
        return false;
    }

    closeFile(file);
    return true;
}