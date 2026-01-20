/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 21.11.2025
 */

#include <iostream>
#include <fstream>
#include <cstdint>
#include <time.h>

#include "dataset/fileHandler.hpp"
#include "dataset/dataset.hpp"
#include "dataset/datasetParser.hpp"
#include "debugPrints.hpp"
#include "cgp.hpp"

using namespace std;


bool checkArguments(int argc, char **argv) {
    string help = "Usage: ./" + string(argv[0]) + " <dataset_file_path>\nDataset file is expected to be in ARFF format\n";
    if (argc < 2) {
        cerr << "ERROR: Missing dataset file path argument" << endl;
        cerr << help;
        return false;
    } else if (argc > 2) {
        cerr << "ERROR: Too many arguments provided" << endl;
        cerr << help;
        return false;
    }

    return true;
}

/**
 * @brief Main function
 * 
 * Application should be run as ./cgp <dataset_file_path>
 * 
 * Dataset filepath argument is mandatory and file is expected to be in ARFF format.
 * It is assumed that last attribute in the dataset is the output variable and all other
 * attributes are input variables
 */
int main(int argc, char** argv) {
    clock_t startTime = clock();
    cout << "Application started." << endl;

    if (!checkArguments(argc, argv)) {
        return 1;
    }

    clock_t parseStartTime = clock();
    DatasetCharacteristics dataset;
    if (!parseDataset(dataset, argv[1])) {
        return 1;
    }

    cout << "Dataset parsed in " << TIME_ELAPSED(parseStartTime) << " s" << endl;

    uint32_t columns = 10;
    uint32_t rows = 5;
    uint32_t levelsBack = 2;

    CGP cgp(columns, rows, levelsBack);
    // cgp.init(dataset);
    clock_t conversionStartTime = clock();
    cgp.init(dataset, BINARY, QUANTIZATION);
    cout << "Data conversion completed in " << TIME_ELAPSED(conversionStartTime) << " s" << endl;
    //cgp.run();

    cout << "Application finished in " << TIME_ELAPSED(startTime) << " s" << endl;
    return 0;
}