/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 29.12.2025
 */

#include <fstream>
#include <iostream>
#include <exception>

#include "dataset/fileHandler.hpp"

using namespace std;


/**
 * @brief Opens a file
 * 
 * @param filePath Path to the file
 * 
 * @return File stream object
 * 
 * @throws `runtime_error` If the file cannot be opened
 */
ifstream openFile(const string& filePath) {
    ifstream file(filePath);
    if (!file) {
        cerr << "ERROR: Unable to open file: " << filePath << endl;
        throw runtime_error("Unable to open file");
    }

    return file;
}

/**
 * @brief Closes a file
 * 
 * @param file File stream object
 */
void closeFile(ifstream& file) {
    if (file.is_open()) {
        file.close();
    }
}