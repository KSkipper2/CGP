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
#include "dataset/datasetParser.hpp"
#include "dataConverter.hpp"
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
    DatasetParser datasetParser;
    if (!datasetParser.parseDataset(argv[1])) {
        return 1;
    }

    Dataset& dataset = datasetParser.getDataset();

    cout << "Dataset parsed in " << TIME_ELAPSED(parseStartTime) << " s" << endl;
    cout << "Dataset '" << dataset.name << "' successfully parsed." << endl;
    cout << "Number of attributes: " << dataset.attribs.size() << endl;
    cout << "Number of data instances: " << dataset.data.size() << endl;

    clock_t conversionStartTime = clock();
    DataConverter dataConverter;
    if (!dataConverter.convertData(dataset, BINARY, QUANTIZATION, ONE_HOT, QUANTIZATION)) {
        return 1;
    }

    CGPData& convertedData = dataConverter.getConvertedData();

    cout << "Data conversion completed in " << TIME_ELAPSED(conversionStartTime) << " s" << endl;

    uint32_t columns = 100;
    uint32_t rows = 10;
    uint32_t levelsBack = 40;

    CGP cgp(columns, rows, levelsBack, convertedData);

    cgp.init();
    
    clock_t runStartTime = clock();
    cgp.run();
    cgp.assessAccuracy();
    cout << "CGP run completed in " << TIME_ELAPSED(runStartTime) << " s" << endl;
    cout << "Average time per generation: " << TIME_ELAPSED(runStartTime) / MAX_GENERATIONS << " s" << endl;

    // cgp.getResult();

    cout << "Application finished in " << TIME_ELAPSED(startTime) << " s" << endl;
    return 0;
}