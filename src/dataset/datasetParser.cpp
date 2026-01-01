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
#include "dataset.hpp"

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
    char c;
    char p = file.peek();
    while ((p == ' ' || p == '\t' || p == '\v' || p == '\f') && file.get(c)) {
        p = file.peek();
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
    skipToNewline(file);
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
 * however whitespace characters around values and delimiters are allowed and are ignored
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
    if (c == '{') {
        file.get(c); // '{'
        
        string value;

        skipWhitespace(file);
        c = file.peek();

        while (c != EOF || c != '}') {
            // read value
            while (c != ',' || c == '}' || c != ' ' || c == '\t' || c == '\v' || c == '\f') {
                c = file.get();
                value.push_back(c);
                c = file.peek();
            }

            values.push_back(value);
            value.clear();

            skipWhitespace(file);
            c = file.peek();
        }

        file.get(c); // '}'
        return true;
    } else {
        return false;
    }
}

bool parseDataset(ifstream& file, DatasetCharacteristics& dataset) {
    char c;
    string word;
    ParseState state = RELATION;

    long lineNum = 0;

    skipWhitespace(file);

    while (file.get(c)) {
        // beggining of line

        switch (state) {
            case RELATION:
                if (c == '@') {
                    if (file >> word) {
                        toUpper(word);
                        if (word == "RELATION") {
                            if (parseString(file, dataset.name)) {
                                state = ATTRIBUTE;
                            } else {
                                cerr << "ERROR: Could not parse dataset, missing @RELATION parameter, expected relation name after @RELATION at line " << lineNum << endl;
                                return false;
                            }
                        } else {
                            cerr << "ERROR: Could not parse dataset, incorrect keyword, expected RELATION after '@' at line " << lineNum << endl;
                            return false;
                        }
                    } else {
                        cerr << "ERROR: Could not parse dataset, missing @RELATION keyword, at line " << lineNum << endl;
                        return false;
                    }
                } else if (c == '%') {
                    skipLineComment(file);
                } else if (isspace(c)) {
                    skipToNewline(file);
                } else {
                    cerr << "ERROR: Could not parse dataset, incorrect syntax, parsed '" << c << "' expected '@RELATION' at line " << lineNum << endl;
                    return false;
                }

                break;
            case ATTRIBUTE: {
                if (c == '@') {
                    if (file >> word) {
                        toUpper(word);

                        if (word == "ATTRIBUTE") {
                            Attribute attr;

                            if (parseString(file, attr.name)) {
                                if (file >> word) {
                                    toUpper(word);

                                    if (word == "NUMERIC") {
                                        attr.type = NUMERIC;
                                    } else if (word == "REAL") {
                                        attr.type = REAL;
                                    } else if (word == "INTEGER") {
                                        attr.type = INTEGER;
                                    } else if (word == "NOMINAL") {
                                        attr.type = NOMINAL;

                                        if (parseNominal(file, attr.nominalValues.values)) {
                                            attr.nominalValues.count = static_cast<int>(attr.nominalValues.values.size());
                                        } else {
                                            cerr << "ERROR: Could not parse dataset, invalid syntax for nominal values of attribute '" << attr.name << "' at line " << lineNum << endl;
                                            return false;
                                        }
                                    } else if (word == "STRING") {
                                        attr.type = STRING;
                                    } else {
                                        cerr << "ERROR: Could not parse dataset, unknown attribute type '" << word << "' at line " << lineNum << endl;
                                        return false;
                                    }

                                    dataset.attribs.push_back(attr);
                                    dataset.attribCnt++;
                                } else {
                                    cerr << "ERROR: Could not parse dataset, missing attribute type for attribute '" << attr.name << "' at line " << lineNum << endl;
                                    return false;
                                }
                            } else {
                                cerr << "ERROR: Could not parse dataset, missing attribute name after @ATTRIBUTE at line " << lineNum << endl;
                                return false;
                            }
                        } else if (word == "DATA") {
                            if (dataset.attribCnt == 0) {
                                cerr << "ERROR: Could not parse dataset, no attributes defined before @DATA at line " << lineNum << endl;
                                return false;
                            }
                            state = DATA;
                        } else {
                            cerr << "ERROR: Could not parse dataset, incorrect keyword, expected ATTRIBUTE or DATA after '@' at line " << lineNum << endl;
                            return false;
                        }
                    } else {
                        cerr << "ERROR: Could not parse dataset, missing @ATTRIBUTE or @DATA keyword, at line " << lineNum << endl;
                        return false;
                    }
                } else if (c == '%') {
                    skipLineComment(file);
                } else if (isspace(c)) {
                    skipToNewline(file);
                } else {
                    cerr << "ERROR: Could not parse dataset, incorrect syntax, parsed '" << c << "' expected '@ATTRIBUTE' or '@DATA' at line " << lineNum << endl;
                    return false;
                }

                break;
            }
            default: {
                // DATA
                // expected format: "value1,value2,valueN", no whitespace characters between values are allowed

                skipWhitespace(file);

                Data dataRow;

                for (int i = 0; i < dataset.attribCnt; i++) {
                    dataValue value;

                    switch (dataset.attribs[i].type) {
                        case NUMERIC:
                            if (file >> value.numericValue) {
                                dataRow.values.push_back(value);
                            } else {
                                cerr << "ERROR: Could not parse dataset, invalid/missing numeric value for attribute '" << dataset.attribs[i].name << "' at line " << lineNum << endl;
                                return false;
                            }
                            break;
                        case REAL:
                            if (file >> value.realValue) {
                                dataRow.values.push_back(value);
                            } else {
                                cerr << "ERROR: Could not parse dataset, invalid/missing real value for attribute '" << dataset.attribs[i].name << "' at line " << lineNum << endl;
                                return false;
                            }
                            break;
                        case INTEGER:
                            if (file >> value.integerValue) {
                                dataRow.values.push_back(value);
                            } else {
                                cerr << "ERROR: Could not parse dataset, invalid/missing integer value for attribute '" << dataset.attribs[i].name << "' at line " << lineNum << endl;
                                return false;
                            }
                            break;
                        case NOMINAL:
                            if (parseString(file, value.nominalValue)) {
                                if (find(dataset.attribs[i].nominalValues.values.begin(), dataset.attribs[i].nominalValues.values.end(), value.nominalValue) != dataset.attribs[i].nominalValues.values.end()) {
                                    dataRow.values.push_back(value);
                                } else {
                                    cerr << "ERROR: Could not parse dataset, invalid nominal value '" << value.nominalValue << "' for attribute '" << dataset.attribs[i].name << "' at line " << lineNum << endl;
                                    return false;
                                }
                            } else {
                                cerr << "ERROR: Could not parse dataset, missing nominal value for attribute '" << dataset.attribs[i].name << "' at line " << lineNum << endl;
                                return false;
                            }
                            break;
                        case STRING:
                            if (file >> value.stringValue) {
                                dataRow.values.push_back(value);
                            } else {
                                cerr << "ERROR: Could not parse dataset, missing string value for attribute '" << dataset.attribs[i].name << "' at line " << lineNum << endl;
                                return false;
                            }
                            break;
                        default:
                            cerr << "ERROR: Could not parse dataset, unknown attribute type for attribute '" << dataset.attribs[i].name << "' at line " << lineNum << endl;
                            return false;
                    }
                }

                break;
            }
        }

        lineNum++;
    }

    return true;
}