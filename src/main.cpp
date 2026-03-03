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

#include "argParser.hpp"
#include "dataset/fileHandler.hpp"
#include "dataset/datasetParser.hpp"
#include "dataConverter.hpp"
#include "debugPrints.hpp"
#include "cgp.hpp"

using namespace std;


void printHelp(string programName) {
    cout << "Usage: ./" << programName << " <dataset_file_path> [options]" << endl;
    cout << "Arguments can be specified in any order, dataset file path argument is mandatory and is expected to be in ARFF format." << endl;
    cout << "For more info, check README.md" << endl;
    cout << "Options:" << endl;
    cout << "  -h/--help,                     Show this help message and exit" << endl;
    cout << "  -b/--bitwidth <value>,         Set CGP bitwidth (1-64), default is 1" << endl;
    cout << "  -t/--ratio <value>             Set training data ratio (1-99), default is 80" << endl;
    cout << "  -ib/--bits-per-input <value>   Set max bits per input (1-8), default is 4" << endl;
    cout << "  -ob/--bits-per-output <value>  Set max bits per output (1-16), default is 8" << endl;
    cout << "  -ic/--input-coding <value>,    Set input encoding mode ('binary', 'gray', 'onehot'), default is gray" << endl;
    cout << "  -it--input-thres <value>,      Set input threshold mode ('quantization', 'quantiles'), default is quantiles" << endl;
    cout << "  -oc/--output-coding <value>,   Set output encoding mode ('binary', 'gray', 'onehot'), default is onehot" << endl;
    cout << "  -ot/--output-thres <value>,    Set output threshold mode ('quantization', 'quantiles'), default is quantiles" << endl;
    cout << "  -p/--population <value>,       Set CGP population count (positive integer), default is 5" << endl;
    cout << "  -g/--generations <value>,      Set CGP generation count (positive integer), default is 100000" << endl;
    cout << "  -c/--columns <value>,          Set number of CGP columns (positive integer), default is set based on dataset characteristics" << endl;
    cout << "  -r/--rows <value>,             Set number of CGP rows (positive integer), default is 1" << endl;
    cout << "  -l/--levels-back <value>,      Set CGP levels back (positive integer), default is set based on dataset characteristics" << endl;
    cout << "  -m/--mutation-rate <value>,    Set CGP mutation rate (0.0-1.0), default is 0.03" << endl;
}

/**
 * @brief Main function
 * 
 * Application should be run as ./cgp <dataset_file_path> [options]
 * 
 * Dataset filepath argument is mandatory and file is expected to be in ARFF format.
 * It is assumed that last attribute in the dataset is the output variable and all other
 * attributes are input variables
 */
int main(int argc, char** argv) {
    clock_t startTime = clock();
    cout << "Application started." << endl;

    // Parse command line arguments
    ArgParser argParser;
    Action action = argParser.parseArgs(argc, argv);
    if (action == ERROR_A) {
        printHelp(argv[0]);
        return 1;
    } else if (action == HELP_A) {
        printHelp(argv[0]);
        return 0;
    }
    // else RUN_A - continue with execution

    // Parse dataset
    clock_t parseStartTime = clock();
    DatasetParser datasetParser;
    if (!datasetParser.parseDataset(argParser.getDatasetFilePath())) {
        return 1;
    }

    Dataset& dataset = datasetParser.getDataset();

    cout << "Dataset parsed in " << TIME_ELAPSED(parseStartTime) << " s" << endl;
    cout << "Dataset '" << dataset.name << "' successfully parsed." << endl;
    cout << "Number of attributes: " << dataset.attribs.size() << endl;
    cout << "Number of data instances: " << dataset.data.size() << endl;

    // Convert dataset to CGP representation
    clock_t conversionStartTime = clock();
    DataConverterConfig dcConfig = argParser.getDataConverterConfig();
    DataConverter dataConverter = DataConverter(dcConfig.trainingDataRatio);
    // TODO QUANTIZATION doens't work - need data sorting
    if (!dataConverter.convertData(dataset, dcConfig.inputEncodMode, dcConfig.inputThresMode, dcConfig.outputEncodMode, dcConfig.outputThresMode)) {
        return 1;
    }

    CGPData& convertedData = dataConverter.getConvertedData();

    cout << "Data conversion completed in " << TIME_ELAPSED(conversionStartTime) << " s" << endl;
    cout << "Training data vectors: " << convertedData.trainingDataCnt << endl;
    cout << "Test data vectors: " << convertedData.testDataCnt << endl;

    // Initialize and run CGP
    CGPConfig cgpConfig = argParser.getCGPConfig();
    uint32_t columns = cgpConfig.columns > 0 ? cgpConfig.columns : (convertedData.trainingDataCnt + convertedData.testDataCnt) / 25; // heuristic for setting columns based on dataset size
    uint32_t rows = cgpConfig.rows > 0 ? cgpConfig.rows : convertedData.n_i + convertedData.n_o; // heuristic for setting rows based on number of inputs and outputs
    uint32_t levelsBack = cgpConfig.levelsBack > 0 ? cgpConfig.levelsBack : columns / 3; // heuristic for setting levels back based on number of columns

    CGP cgp(columns, rows, levelsBack, convertedData);

    if (!cgp.init(cgpConfig.mutationRate)) {
        return 1;
    }
    
    clock_t runStartTime = clock();
    cgp.run();
    cgp.assessAccuracy();
    cout << "CGP run completed in " << TIME_ELAPSED(runStartTime) << " s" << endl;
    cout << "Average time per generation: " << TIME_ELAPSED(runStartTime) / DEFAULT_GENERATION_CNT << " s" << endl;

    cgp.getResult("log.txt", dataset, dcConfig, dataConverter.getAttributeThresholds(), cgpConfig, TIME_ELAPSED(runStartTime));

    cout << "Application finished in " << TIME_ELAPSED(startTime) << " s" << endl;
    return 0;
}