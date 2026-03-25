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
 * Function parses arguments in any order, but it does not allow duplicate arguments. Both
 * short and long opts are supported.
 *
 * Arguments:
 * 
 * - `--help`                    or `-h`: shows help message
 * 
 * - `--thread`                  or `-t`: sets thread count, value should be positive integer, default is 1, it is advised to set thread count to number of available CPU cores for optimal performance
 * 
 * - `--experiment <file_name>`  or `-e`: sets the name of experiment result file, program results are written in this file if this flag is specified, or automatically if thread cnt is greater than 1; file format is .csv, default file name is "cgp_experiment_results"; if flag is specified, argument must be provided
 * 
 * - `--bitwidth <value>`        or `-b <value>`:  sets CGP bitwidth, value should be between 1 and 64, default is 1
 * 
 * - `--ratio <value>`           or `-t <value>`:  sets training data ratio, value should be between 1 and 99, default is 80
 * 
 * - `--bits-per-input <value>`  or `-ib <value>`: sets max bits per input, value should be between 1 and 8, default is 4
 * 
 * - `--bits-per-output <value>` or `-ob <value>`: sets max bits per output, value should be between 1 and 16, default is 8
 * 
 * - `--input-coding <value>`    or `-ic <value>`: sets input encoding mode, value should be 'binary', 'gray' or 'onehot', default is 'gray'
 * 
 * - `--input-thres <value>`     or `-it <value>`: sets input threshold mode, value should be 'quantization' or 'quantiles', default is 'quantiles'
 * 
 * - `--output-coding <value>`   or `-oc <value>`: sets output encoding mode, value should be 'binary', 'gray' or 'onehot', default is 'onehot'
 * 
 * - `--output-thres <value>`    or `-ot <value>`: sets output threshold mode, value should be 'quantization' or 'quantiles', default is 'quantiles'
 * 
 * - `--population <value>`      or `-p <value>`:  sets CGP population count, value should be positive integer, default is 5
 * 
 * - `--generations <value>`     or `-g <value>`:  sets CGP generation count, value should be positive integer, default is 100000
 * 
 * - `--columns <value>`         or `-c <value>`:  sets number of CGP columns, value should be positive integer, default is set later based on dataset characteristics
 * 
 * - `--rows <value>`            or `-r <value>`:  sets number of CGP rows, value should be positive integer, default is 1
 * 
 * - `--levels-back <value>`     or `-l <value>`:  sets CGP levels back, value should be positive integer, default is set later based on dataset characteristics
 * 
 * - `--mutation-rate <value>`   or `-m <value>`:  sets CGP mutation rate, value should be between 0 and 1, default is 0.03
 * 
 * - `<dataset_file_path>`: sets dataset file path, argument is mandatory, file is expected to be in ARFF format
 *
 * @param argc Argument count
 * @param argv Argument values
 *
 * @return `true` if arguments are parsed successfully/help flag is set
 * @return `false` otherwise
 */
bool ArgParser::parse(int argc, char** argv) {
    if (argc < 2) {
        cerr << "ERROR: No arguments specified" << endl;
        return false;
    }

    if (argc > 35) { // program_name + dataset_name + 16 * (flag + arg) + optional help flag = 33
        cerr << "ERROR: Too many arguments" << endl;
        return false;
    }

    for (int i = 1; i < argc; i++) {
        if ((string)argv[i] == "-h" || (string)argv[i] == "--help") {
            help_f = true;
            return true;
        } else if ((string)argv[i] == "-t" || (string)argv[i] == "--thread") {
            if (thread_f) {
                cerr << "ERROR: Duplicate argument -t/--thread" << endl;
                return false;
            }

            thread_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -t/--thread" << endl;
                return false;
            }

            int threads = stoi(argv[i]);
            if (threads < 1 || threads > MAX_THREAD_CNT) {
                cerr << "ERROR: Thread count must be between 1 and " << MAX_THREAD_CNT << endl;
                return false;
            }

            settings.setThreadCnt(static_cast<uint32_t>(threads));
        } else if ((string)argv[i] == "-e" || (string)argv[i] == "--experiment") {
            if (experimentResultFileName_f) {
                cerr << "ERROR: Duplicate argument -e/--experiment" << endl;
                return false;
            }

            experimentResultFileName_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -e/--experiment" << endl;
                return false;
            }

            string experimentFileName = argv[i];
            if (experimentFileName.empty()) {
                cerr << "ERROR: Experiment result file name cannot be empty" << endl;
                return false;
            }

            settings.setExperimentFileName(experimentFileName);
        } else if ((string)argv[i] == "-b" || (string)argv[i] == "--bitwidth") {
            if (cgpBitwidth_f) {
                cerr << "ERROR: Duplicate argument -b/--bitwidth" << endl;
                return false;
            }

            cgpBitwidth_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -b/--bitwidth" << endl;
                return false;
            }

            int bitwidth = stoi(argv[i]);
            if (bitwidth < 1 || bitwidth > MAX_CGP_BITWIDTH) {
                cerr << "ERROR: Bitwidth argument must be between 1 and " << MAX_CGP_BITWIDTH << endl;
                return false;
            }

            settings.setCGPBitwidth(static_cast<uint32_t>(bitwidth));
        } else if ((string)argv[i] == "-R" || (string)argv[i] == "--ratio") {
            if (trainingDataRatio_f) {
                cerr << "ERROR: Duplicate argument -t/--ratio" << endl;
                return false;
            }

            trainingDataRatio_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -t/--ratio" << endl;
                return false;
            }

            int ratio = stoi(argv[i]);
            if (ratio < 1 || ratio > 99) {
                cerr << "ERROR: Training data ratio must be between 1 and 99" << endl;
                return false;
            }

            settings.setTrainingDataRatio(static_cast<uint32_t>(ratio));
        } else if ((string)argv[i] == "-ib" || (string)argv[i] == "--bits-per-input") {
            if (maxBitsPerInput_f) {
                cerr << "ERROR: Duplicate argument -ib/--bits-per-input" << endl;
                return false;
            }

            maxBitsPerInput_f = true;
            i++;
            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -ib/--bits-per-input" << endl;
                return false;
            }

            int inputBits = stoi(argv[i]);
            if (inputBits < 1 || inputBits > MAX_MAX_BITS_PER_INPUT) {
                cerr << "ERROR: Max bits per input must be between 1 and " << MAX_MAX_BITS_PER_INPUT << endl;
                return false;
            }

            settings.setMaxBitsPerInput(static_cast<uint32_t>(inputBits));
        } else if ((string)argv[i] == "-ob" || (string)argv[i] == "--bits-per-output") {
            if (maxBitsPerOutput_f) {
                cerr << "ERROR: Duplicate argument -ob/--bits-per-output" << endl;
                return false;
            }

            maxBitsPerOutput_f = true;
            i++;
            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -ob/--bits-per-output" << endl;
                return false;
            }

            int outputBits = stoi(argv[i]);
            if (outputBits < 1 || outputBits > MAX_MAX_BITS_PER_OUTPUT) {
                cerr << "ERROR: Max bits per output must be between 1 and " << MAX_MAX_BITS_PER_OUTPUT << endl;
                return false;
            }

            settings.setMaxBitsPerOutput(static_cast<uint32_t>(outputBits));
        } else if ((string)argv[i] == "-ic" || (string)argv[i] == "--input-coding") {
            if (inputEncodMode_f) {
                cerr << "ERROR: Duplicate argument -ic/--input-coding" << endl;
                return false;
            }

            inputEncodMode_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -ic/--input-coding" << endl;
                return false;
            }

            string ieMode = argv[i];
            if (ieMode == "binary") {
                settings.setInputEncodMode(BINARY);
            } else if (ieMode == "gray") {
                settings.setInputEncodMode(GRAY_CODE);
            } else if (ieMode == "onehot") {
                settings.setInputEncodMode(ONE_HOT);
            } else {
                cerr << "ERROR: Invalid value for argument -ic/--input-coding, expected 'binary', 'gray' or 'onehot'" << endl;
                return false;
            }
        } else if ((string)argv[i] == "-it" || (string)argv[i] == "--input-thres") {
            if (inputThresMode_f) {
                cerr << "ERROR: Duplicate argument -it/--input-thres" << endl;
                return false;
            }

            inputThresMode_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -it/--input-thres" << endl;
                return false;
            }

            string itMode = argv[i];
            if (itMode == "quantization") {
                settings.setInputThresMode(QUANTIZATION);
            } else if (itMode == "quantiles") {
                settings.setInputThresMode(QUANTILES);
            } else {
                cerr << "ERROR: Invalid value for argument -it/--input-thres, expected 'quantization' or 'quantiles'" << endl;
                return false;
            }
        } else if ((string)argv[i] == "-oc" || (string)argv[i] == "--output-coding") {
            if (outputEncodMode_f) {
                cerr << "ERROR: Duplicate argument -oc/--output-coding" << endl;
                return false;
            }

            outputEncodMode_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -oc/--output-coding" << endl;
                return false;
            }

            string oeMode = argv[i];
            if (oeMode == "binary") {
                settings.setOutputEncodMode(BINARY);
            } else if (oeMode == "gray") {
                settings.setOutputEncodMode(GRAY_CODE);
            } else if (oeMode == "onehot") {
                settings.setOutputEncodMode(ONE_HOT);
            } else {
                cerr << "ERROR: Invalid value for argument -oc/--output-coding, expected 'binary', 'gray' or 'onehot'" << endl;
                return false;
            }
        } else if ((string)argv[i] == "-ot" || (string)argv[i] == "--output-thres") {
            if (outputThresMode_f) {
                cerr << "ERROR: Duplicate argument -ot/--output-thres" << endl;
                return false;
            }

            outputThresMode_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -ot/--output-thres" << endl;
                return false;
            }

            string otMode = argv[i];
            if (otMode == "quantization") {
                settings.setOutputThresMode(QUANTIZATION);
            } else if (otMode == "quantiles") {
                settings.setOutputThresMode(QUANTILES);
            } else {
                cerr << "ERROR: Invalid value for argument -ot/--output-thres, expected 'quantization' or 'quantiles'" << endl;
                return false;
            }
        } else if ((string)argv[i] == "-p" || (string)argv[i] == "--population") {
            if (populationCnt_f) {
                cerr << "ERROR: Duplicate argument -p/--population" << endl;
                return false;
            }

            populationCnt_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -p/--population" << endl;
                return false;
            }

            int population = stoi(argv[i]);
            if (population < 1) {
                cerr << "ERROR: Population count must be positive" << endl;
                return false;
            }

            settings.setPopulationCnt(static_cast<uint32_t>(population));
        } else if ((string)argv[i] == "-g" || (string)argv[i] == "--generations") {
            if (generationCnt_f) {
                cerr << "ERROR: Duplicate argument -g/--generations" << endl;
                return false;
            }

            generationCnt_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -g/--generations" << endl;
                return false;
            }

            int generations = stoi(argv[i]);
            if (generations < 1) {
                cerr << "ERROR: Generation count must be positive" << endl;
                return false;
            }

            settings.setGenerationCnt(static_cast<uint64_t>(generations));
        } else if ((string)argv[i] == "-c" || (string)argv[i] == "--columns") {
            if (columns_f) {
                cerr << "ERROR: Duplicate argument -c/--columns" << endl;
                return false;
            }

            columns_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -c/--columns" << endl;
                return false;
            }

            int columns = stoi(argv[i]);
            if (columns < 1) {
                cerr << "ERROR: Number of columns must be positive" << endl;
                return false;
            }

            settings.setColumns(static_cast<uint32_t>(columns));
        } else if ((string)argv[i] == "-r" || (string)argv[i] == "--rows") {
            if (rows_f) {
                cerr << "ERROR: Duplicate argument -r/--rows" << endl;
                return false;
            }

            rows_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -r/--rows" << endl;
                return false;
            }

            int rows = stoi(argv[i]);
            if (rows < 1) {
                cerr << "ERROR: Number of rows must be positive" << endl;
                return false;
            }

            settings.setRows(static_cast<uint32_t>(rows));
        } else if ((string)argv[i] == "-l" || (string)argv[i] == "--levels-back") {
            if (levelsBack_f) {
                cerr << "ERROR: Duplicate argument -l/--levels-back" << endl;
                return false;
            }

            levelsBack_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -l/--levels-back" << endl;
                return false;
            }

            int levelsBack = stoi(argv[i]);
            if (levelsBack < 1) {
                cerr << "ERROR: Levels back must be positive" << endl;
                return false;
            }

            settings.setLevelsBack(static_cast<uint32_t>(levelsBack));
        } else if ((string)argv[i] == "-m" || (string)argv[i] == "--mutation-rate") {
            if (mutationRate_f) {
                cerr << "ERROR: Duplicate argument -m/--mutation-rate" << endl;
                return false;
            }

            mutationRate_f = true;
            i++;

            if (i >= argc) {
                cerr << "ERROR: Missing value for argument -m/--mutation-rate" << endl;
                return false;
            }
            double mutationRate = stod(argv[i]);
            if (mutationRate < 0.0 || mutationRate > 1.0) {
                cerr << "ERROR: Mutation rate must be between 0.0 and 1.0" << endl;
                return false;
            }

            settings.setMutationRate(mutationRate);
        } else {
            if (datasetFilePath_f) {
                cerr << "ERROR: Duplicate dataset file path argument" << endl;
                return false;
            }

            datasetFilePath_f = true;
            settings.setDatasetFilePath(argv[i]);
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
 * @return `RUN_EXPERIMENT_A` if arguments are parsed successfully, help flag not set, and either thread count is greater than 1 or experiment result file name flag is set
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

    if (settings.getThreadCnt() > 1 || experimentResultFileName_f) {
        return BATCH_RUN_A;
    }
    
    return SINGLE_RUN_A;
}

uint32_t ArgParser::getThreadCnt() const {
    return settings.getThreadCnt();
}

string ArgParser::getExperimentName() const {
    return settings.getExperimentName();
}

string ArgParser::getDatasetFilePath() const {
    return settings.getDatasetFilePath();
}

DataConverterConfig ArgParser::getDataConverterConfig() const {
    return settings.getDataConverterConfig();
}

CGPConfig ArgParser::getCGPConfig() const {
    return settings.getCGPConfig();
}

RunSettings_s ArgParser::getRunSettingsStruct() const {
    return settings.getRunSettings();
}

RunSettings ArgParser::getRunSettingsObj() const {
    return settings;
}