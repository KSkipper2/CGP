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
#include <chrono>
#include <sstream>
#include <iomanip>

#include "fileHandler.hpp"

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

// initialized at application start
static time_t appStart = chrono::system_clock::to_time_t(chrono::system_clock::now());

/**
 * @brief Generates a unique string in format ("_YYYYMMDDHHMMSS") based on current date and time
 * 
 * Function for generating unique file names - one unique value is returned per application run,
 * but throughout the application run, generated string is the same.
 * 
 * @return Unique string
 */
string getUniqueStr() {
    stringstream str;
    str << "_" << put_time(localtime(&appStart), "%Y%m%d%H%M%S");

    return str.str();
}