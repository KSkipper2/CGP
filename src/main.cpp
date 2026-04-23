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
#include <chrono>

#include "argParser.hpp"
#include "cgpRunner.hpp"
#include "debugPrints.hpp"

using namespace std;


void printHelp(string programName) {
    cout << "Usage: ./" << programName << " <dataset_file_path> [options]" << endl;
    cout << "Arguments can be specified in any order, dataset file path argument is mandatory and is expected to be in ARFF format." << endl;
    cout << "For more info, check README.md" << endl;
    cout << "Options:" << endl;
    cout << "  -h/--help,                       Show this help message and exit" << endl;
    cout << "  -s/--seed <value>,               Set seed for random generators (positive integer), default is generated randomly; if used with multiple threads, thread seed is set to seed + threadID" << endl;
    cout << "  -t/--thread <value>,             Set thread count (1-64), default is 1, it is advised to set thread count to number of available CPU cores for optimal performance" << endl;
    cout << "  -e/--experiment <file_name>,     Set name of experiment result file (CSV format), default is '" << DEFAULT_EXPERIMENT_RESULTS_FILE_NAME << "'; if flag is specified, argument must be provided" << endl;
    cout << "  -b/--bitwidth <value>,           Set CGP bitwidth (1-64), default is 1" << endl;
    cout << "  -R/--ratio <value>               Set training data ratio (1-99), default is 80" << endl;
    cout << "  -ib/--bits-per-input <value>     Set max bits per input (1-8), default is 4" << endl;
    cout << "  -ob/--bits-per-output <value>    Set max bits per output (1-16), default is 8" << endl;
    cout << "  -ic/--input-coding <value>,      Set input encoding mode ('binary', 'gray', 'onehot'), default is gray" << endl;
    cout << "  -it--input-thres <value>,        Set input threshold mode ('quantization', 'quantiles', 'kmeans'), default is quantization" << endl;
    cout << "  -oc/--output-coding <value>,     Set output encoding mode ('binary', 'gray', 'onehot'), default is onehot" << endl;
    cout << "  -ot/--output-thres <value>,      Set output threshold mode ('quantization', 'quantiles', 'kmeans'), default is quantization" << endl;
    cout << "  -p/--population <value>,         Set CGP population count (positive integer), default is 5" << endl;
    cout << "  -g/--generations <value>,        Set CGP generation count (positive integer), default is 100000" << endl;
    cout << "  -c/--columns <value>,            Set number of CGP columns (positive integer), default is set based on dataset characteristics" << endl;
    cout << "  -r/--rows <value>,               Set number of CGP rows (positive integer), default is 1" << endl;
    cout << "  -l/--levels-back <value>,        Set CGP levels back (positive integer), default is set based on dataset characteristics" << endl;
    cout << "  -m/--mutation-rate <value>,      Set CGP mutation rate (0.0-1.0), default is 0.03" << endl;
    cout << "  -M/--mutation-strategy <value>,  Set CGP mutation strategy ('any', 'noduplicate', 'untilactive', 'activestatic', 'activeupdate'), default is 'untilactive'" << endl;
    cout << "  -f/--fitness-function <value>,   Set CGP fitness function ('bits', 'vectors', 'percentage'), default is 'vectors'" << endl;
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
    ArgParser argParser{};
    Action action = argParser.parseArgs(argc, argv);

    switch(action) {
        case ERROR_A:
            printHelp(argv[0]);
            return 1;
        case HELP_A:
            printHelp(argv[0]);
            return 0;
        case BATCH_RUN_A: {
            CGPRunner runner = CGPRunner(argParser.getRunSettingsObj());
            return runner.batchRun();
        }
        default: {
            // SINGLE_RUN_A
            CGPRunner runner = CGPRunner(argParser.getRunSettingsObj());
            return runner.singleRun();
        }
    }
}