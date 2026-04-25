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
#include "helperFunctions.hpp"

using namespace std;


void printHelp(string programName) {
    cout << "Usage: ./" << programName << " <dataset_file_path> [options]" << endl;
    cout << "Arguments can be specified in any order, dataset file path argument is mandatory and is expected to be in ARFF format." << endl;
    cout << "For more info, check README.md" << endl;
    cout << "Options:" << endl;
    cout << "  -h/--help,                       Show this help message and exit" << endl;
    cout << "  -s/--seed <value>,               Set seed for random generators (positive integer), default is generated randomly; if used with multiple threads, thread seed is set to seed + threadID" << endl;
    cout << "  -t/--thread <value>,             Set thread count (1-64), default is " << DEFAULT_THREAD_CNT << ", it is advised to set thread count to number of available CPU cores for optimal performance" << endl;
    cout << "  -e/--experiment <file_name>,     Set name of experiment result file (CSV format), default is '" << DEFAULT_EXPERIMENT_RESULTS_FILE_NAME << "'; if flag is specified, argument must be provided" << endl;
    cout << "  -b/--bitwidth <value>,           Set CGP bitwidth (1-64), default is " << DEFAULT_CGP_BITWIDTH << endl;
    cout << "  -R/--ratio <value>               Set training data ratio (1-99), default is " << DEFAULT_TRAINING_DATA_RATIO << endl;
    cout << "  -ib/--bits-per-input <value>     Set max bits per input (1-8), default is " << DEFAULT_MAX_BITS_PER_INPUT << endl;
    cout << "  -ob/--bits-per-output <value>    Set max bits per output (1-16), default is " << DEFAULT_MAX_BITS_PER_OUTPUT << endl;
    cout << "  -ic/--input-coding <value>,      Set input encoding mode ('binary', 'gray', 'onehot'), default is " << getEncodingModeName(DEFAULT_INPUT_ENCODING_MODE) << endl;
    cout << "  -it/--input-thres <value>,       Set input threshold mode ('quantization', 'quantiles', 'kmeans'), default is " << getThresholdModeName(DEFAULT_INPUT_THRESHOLD_MODE) << endl;
    cout << "  -oc/--output-coding <value>,     Set output encoding mode ('binary', 'gray', 'onehot'), default is " << getEncodingModeName(DEFAULT_OUTPUT_ENCODING_MODE) << endl;
    cout << "  -ot/--output-thres <value>,      Set output threshold mode ('quantization', 'quantiles', 'kmeans'), default is " << getThresholdModeName(DEFAULT_OUTPUT_THRESHOLD_MODE) << endl;
    cout << "  -p/--population <value>,         Set CGP population count (positive integer), default is " << DEFAULT_POPULATION_CNT << endl;
    cout << "  -g/--generations <value>,        Set CGP generation count (positive integer), default is "  << DEFAULT_GENERATION_CNT << endl;
    cout << "  -c/--columns <value>,            Set number of CGP columns (positive integer), default is set based on dataset characteristics" << endl;
    cout << "  -r/--rows <value>,               Set number of CGP rows (positive integer), default is set based on dataset characteristics" << endl;
    cout << "  -l/--levels-back <value>,        Set CGP levels back (positive integer), default is set based on dataset characteristics" << endl;
    cout << "  -m/--mutation-rate <value>,      Set CGP mutation rate (0.0-1.0), default is " << DEFAULT_MUTATION_RATE << endl;
    cout << "  -M/--mutation-strategy <value>,  Set CGP mutation strategy ('any', 'noduplicate', 'untilactive', 'activestatic', 'activeupdate'), default is " << getMutationStrategyName(DEFAULT_MUTATION_STRATEGY) << endl;
    cout << "  -f/--fitness-function <value>,   Set CGP fitness function ('bits', 'vectors', 'percentage'), default is " << getFitnessFunctionName(DEFAULT_FITNESS_FUNCTION) << endl;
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