/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 24.02.2026
 */

#include <iostream>
#include <cstdint>
#include <string>

#include "argParser.hpp"

using namespace std;


/**
 * @brief Parses command line arguments and sets corresponding flags and argument values
 * 
 * Function parses arguments in any order, but it does not allow duplicate arguments.
 * 
 * Arguments:
 * - `--help` or `-h`: shows help message
 * - `--ratio <value>`: sets training data ratio, value should be between 1 and 99, default is 80
 * - `-ic <value>`: sets input encoding mode, value should be 'binary', 'gray' or 'onehot', default is 'gray'
 * - `-it <value>`: sets input threshold mode, value should be 'quantization' or 'quantiles', default is 'quantiles'
 * - `-oc <value>`: sets output encoding mode, value should be 'binary', 'gray' or 'onehot', default is 'onehot'
 * - `-ot <value>`: sets output threshold mode, value should be 'quantization' or 'quantiles', default is 'quantiles'
 * - `-c <value>`: sets number of CGP columns, value should be positive integer, default is set later based on dataset characteristics
 * - `-r <value>`: sets number of CGP rows, value should be positive integer, default is set later based on dataset characteristics
 * - `-l <value>`: sets CGP levels back, value should be positive integer, default is set later based on dataset characteristics
 * - `-m <value>`: sets CGP mutation rate, value should be between 0 and 1, default is 0.03
 * - `<dataset_file_path>`: sets dataset file path, argument is mandatory, file is expected to be in ARFF format
 * 
 * @param argc Argument count
 * @param argv Argument values
 * 
 * @return `true` if arguments are parsed successfully
 * @return `false` otherwise
 */
bool ArgParser::parse(int argc, char** argv) {
    if (argc < 2) {
        cerr << "ERROR: No arguments specified" << endl;
        return false;
    }

    if (argc > 20) {
        cerr << "ERROR: Too many arguments" << endl;
        return false;
    }

    for (int i = 1; i < argc; i++) {
        if ((string)argv[i] == "--help" || (string)argv[i] == "-h") {
            help_f = true;
            return true;
        } else if ((string)argv[i] == "--ratio") {
            if (trainingDataRatio_f) {
                cerr << "ERROR: Duplicate argument --ratio" << endl;
                return false;
            }

            trainingDataRatio_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument --ratio" << endl;
                return false;
            }

            int ratio = stoi(argv[i]);
            if (ratio < 1 || ratio > 99) {
                cerr << "ERROR: Training data ratio should be between 1 and 99" << endl;
                return false;
            }

            dataConverterConfig.trainingDataRatio = static_cast<uint32_t>(ratio);
        } else if ((string)argv[i] == "-ic") {
            if (inputEncodMode_f) {
                cerr << "ERROR: Duplicate argument -ic" << endl;
                return false;
            }

            inputEncodMode_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -ic" << endl;
                return false;
            }

            string ieMode = argv[i];
            if (ieMode == "binary") {
                dataConverterConfig.inputEncodMode = BINARY;
            } else if (ieMode == "gray") {
                dataConverterConfig.inputEncodMode = GRAY_CODE;
            } else if (ieMode == "onehot") {
                dataConverterConfig.inputEncodMode = ONE_HOT;
            } else {
                cerr << "ERROR: Invalid value for argument -ic, expected 'binary', 'gray' or 'onehot'" << endl;
                return false;
            }
        } else if ((string)argv[i] == "-it") {
            if (inputThresMode_f) {
                cerr << "ERROR: Duplicate argument -it" << endl;
                return false;
            }

            inputThresMode_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -it" << endl;
                return false;
            }

            string itMode = argv[i];
            if (itMode == "quantization") {
                dataConverterConfig.inputThresMode = QUANTIZATION;
            } else if (itMode == "quantiles") {
                dataConverterConfig.inputThresMode = QUANTILES;
            } else {
                cerr << "ERROR: Invalid value for argument -it, expected 'quantization' or 'quantiles'" << endl;
                return false;
            }
        } else if ((string)argv[i] == "-oc") {
            if (outputEncodMode_f) {
                cerr << "ERROR: Duplicate argument -oc" << endl;
                return false;
            }

            outputEncodMode_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -oc" << endl;
                return false;
            }

            string oeMode = argv[i];
            if (oeMode == "binary") {
                dataConverterConfig.outputEncodMode = BINARY;
            } else if (oeMode == "gray") {
                dataConverterConfig.outputEncodMode = GRAY_CODE;
            } else if (oeMode == "onehot") {
                dataConverterConfig.outputEncodMode = ONE_HOT;
            } else {
                cerr << "ERROR: Invalid value for argument -oc, expected 'binary', 'gray' or 'onehot'" << endl;
                return false;
            }
        } else if ((string)argv[i] == "-ot") {
            if (outputThresMode_f) {
                cerr << "ERROR: Duplicate argument -ot" << endl;
                return false;
            }

            outputThresMode_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -ot" << endl;
                return false;
            }

            string otMode = argv[i];
            if (otMode == "quantization") {
                dataConverterConfig.outputThresMode = QUANTIZATION;
            } else if (otMode == "quantiles") {
                dataConverterConfig.outputThresMode = QUANTILES;
            } else {
                cerr << "ERROR: Invalid value for argument -ot, expected 'quantization' or 'quantiles'" << endl;
                return false;
            }
        } else if ((string)argv[i] == "-c") {
            if (columns_f) {
                cerr << "ERROR: Duplicate argument -c" << endl;
                return false;
            }

            columns_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -c" << endl;
                return false;
            }

            int columns = stoi(argv[i]);
            if (columns < 1) {
                cerr << "ERROR: Number of columns must be positive" << endl;
                return false;
            }

            cgpConfig.columns = static_cast<uint32_t>(columns);
        } else if ((string)argv[i] == "-r") {
            if (rows_f) {
                cerr << "ERROR: Duplicate argument -r" << endl;
                return false;
            }

            rows_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -r" << endl;
                return false;
            }

            int rows = stoi(argv[i]);
            if (rows < 1) {
                cerr << "ERROR: Number of rows must be positive" << endl;
                return false;
            }

            cgpConfig.rows = static_cast<uint32_t>(rows);
        } else if ((string)argv[i] == "-l") {
            if (levelsBack_f) {
                cerr << "ERROR: Duplicate argument -l" << endl;
                return false;
            }

            levelsBack_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -l" << endl;
                return false;
            }

            int levelsBack = stoi(argv[i]);
            if (levelsBack < 1) {
                cerr << "ERROR: Levels back must be positive" << endl;
                return false;
            }

            cgpConfig.levelsBack = static_cast<uint32_t>(levelsBack);
        } else if ((string)argv[i] == "-m") {
            if (mutationRate_f) {
                cerr << "ERROR: Duplicate argument -m" << endl;
                return false;
            }

            mutationRate_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -m" << endl;
                return false;
            }
            double mutationRate = stod(argv[i]);
            if (mutationRate < 0.0 || mutationRate > 1.0) {
                cerr << "ERROR: Mutation rate must be between 0.0 and 1.0" << endl;
                return false;
            }

            cgpConfig.mutationRate = mutationRate;
        } else {
            if (datasetFilePath_f) {
                cerr << "ERROR: Duplicate dataset file path argument" << endl;
                return false;
            }

            datasetFilePath_f = true;
            datasetFilePath = argv[i];
        }
    }

    if (!datasetFilePath_f) {
        cerr << "ERROR: Missing dataset file path argument" << endl;
        return false;
    }

    return true;
}

/**
 * @brief Parses command line arguments and returns corresponding action
 * 
 * Function calls `parse` function to parse arguments and returns corresponding action based on parsed flags.
 * 
 * @return `HELP_A` if help flag is set
 * @return `RUN_A` if arguments are parsed successfully and help flag is not set
 * @return `ERROR_A` if error occurs during argument parsing
 */
Action ArgParser::parseArgs(int argc, char** argv) {
    if (!parse(argc, argv)) {
        return ERROR_A;
    }

    if (help_f) {
        return HELP_A;
    }

    return RUN_A;
}

string ArgParser::getDatasetFilePath() {
    return datasetFilePath;
}

DataConverterConfig ArgParser::getDataConverterConfig() {
    return dataConverterConfig;
}

CGPConfig ArgParser::getCGPConfig() {
    return cgpConfig;
}