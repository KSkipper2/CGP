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
#include <exception>
#include <limits>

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
 * - `--help`                       or `-h`: shows help message
 * 
 * - `--seed <value>`               or `-s`: sets <value> as seed for all random generators, value should be a positive integer, default is generated randomly; if used with multiple threads, thread seed is set to seed + threadID
 * 
 * - `--thread <value>`             or `-t`: sets thread count, value should be positive integer, default is 1, it is advised to set thread count to number of available CPU cores for optimal performance
 * 
 * - `--experiment <file_name>`     or `-e`: sets the name of experiment result file, program results are written in this file if this flag is specified, or automatically if thread cnt is greater than 1; file format is .csv, default file name is "cgp_experiment_results"; if flag is specified, argument must be provided
 * 
 * - `--bitwidth <value>`           or `-b <value>`:  sets CGP bitwidth, value should be between 1 and 64, default is 1
 * 
 * - `--ratio <value>`              or `-t <value>`:  sets training data ratio, value should be between 1 and 99, default is 80
 * 
 * - `--bits-per-input <value>`     or `-ib <value>`: sets max bits per input, value should be between 1 and 8, default is 4
 * 
 * - `--bits-per-output <value>`    or `-ob <value>`: sets max bits per output, value should be between 1 and 16, default is 8
 * 
 * - `--input-coding <value>`       or `-ic <value>`: sets input encoding mode, value should be 'binary', 'gray' or 'onehot', default is 'gray'
 * 
 * - `--input-thres <value>`        or `-it <value>`: sets input threshold mode, value should be 'quantization', 'quantiles' or 'kmeans', default is 'quantization'
 * 
 * - `--output-coding <value>`      or `-oc <value>`: sets output encoding mode, value should be 'binary', 'gray' or 'onehot', default is 'onehot'
 * 
 * - `--output-thres <value>`       or `-ot <value>`: sets output threshold mode, value should be 'quantization', 'quantiles' or 'kmeans', default is 'quantization'
 * 
 * - `--population <value>`         or `-p <value>`:  sets CGP population count, value should be positive integer, default is 5
 * 
 * - `--generations <value>`        or `-g <value>`:  sets CGP generation count, value should be positive integer, default is 100000
 * 
 * - `--columns <value>`            or `-c <value>`:  sets number of CGP columns, value should be positive integer, default is set later based on dataset characteristics
 * 
 * - `--rows <value>`               or `-r <value>`:  sets number of CGP rows, value should be positive integer, default is 1
 * 
 * - `--levels-back <value>`        or `-l <value>`:  sets CGP levels back, value should be positive integer, default is set later based on dataset characteristics
 * 
 * - `--mutation-rate <value>`      or `-m <value>`:  sets CGP mutation rate, value should be between 0 and 1, default is 0.03
 * 
 * - `--mutation-strategy <value>`  or `-M <value>`:  sets CGP mutation strategy, value should be 'any', 'noduplicate', 'untilactive', 'activestatic' or 'activeupdate', default is 'untilactive'
 * 
 * - `--fitness-function <value>`   or `-f <value>`:  sets CGP fitness function, value should be 'bits', 'vectors' or 'percentage', default is 'vectors'
 * 
 * - `<dataset_file_path>`: sets dataset file path, argument is mandatory, file is expected to be in ARFF format
 *
 * @param argc Argument count
 * @param argv Argument values
 *
 * @throw `invalid_argument` if error occurs during argument parsing (e.g. missing argument value, invalid argument value, duplicate argument)
 */
void ArgParser::parse(int argc, char** argv) {
    if (argc < 2) {
        throw invalid_argument("No arguments specified");
    }

    if (argc > 41) { // program_name + dataset_name + 19 * (flag + arg) + optional help flag = 41
        throw invalid_argument("Too many arguments");
    }

    for (int i = 1; i < argc; i++) {
        if ((string)argv[i] == "-h" || (string)argv[i] == "--help") {
            help_f = true;
            return;
        } else if ((string)argv[i] == "-s" || (string)argv[i] == "--seed") {
            if (seed_f) {
                throw invalid_argument("Duplicate argument -s/--seed");
            }

            seed_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -s/--seed");
            }

            unsigned long long seedValue;
            try {
                seedValue = stoull(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -s/--seed, expected a positive integer");
            }
            if (seedValue > numeric_limits<uint32_t>::max()) {
                throw invalid_argument("Seed value must be a positive integer between 0 and " + to_string(numeric_limits<uint32_t>::max()));
            }

            settings.setSeed(static_cast<uint32_t>(seedValue));

        } else if ((string)argv[i] == "-t" || (string)argv[i] == "--thread") {
            if (thread_f) {
                throw invalid_argument("Duplicate argument -t/--thread");
            }

            thread_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -t/--thread");
            }

            int threads;
            try {
                threads = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -t/--thread, expected a positive integer");
            }
            if (threads < 1 || threads > MAX_THREAD_CNT) {
                throw invalid_argument("Thread count must be between 1 and " + to_string(MAX_THREAD_CNT));
            }

            settings.setThreadCnt(static_cast<uint32_t>(threads));
        } else if ((string)argv[i] == "-e" || (string)argv[i] == "--experiment") {
            if (experimentResultFileName_f) {
                throw invalid_argument("Duplicate argument -e/--experiment");
            }

            experimentResultFileName_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -e/--experiment");
            }

            string experimentFileName = argv[i];
            if (experimentFileName.empty()) {
                throw invalid_argument("Experiment result file name cannot be empty");
            }

            settings.setExperimentFileName(experimentFileName);
        } else if ((string)argv[i] == "-b" || (string)argv[i] == "--bitwidth") {
            if (cgpBitwidth_f) {
                throw invalid_argument("Duplicate argument -b/--bitwidth");
            }

            cgpBitwidth_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -b/--bitwidth");
            }

            int bitwidth;
            try {
                bitwidth = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -b/--bitwidth, expected a positive integer between 1 and " + to_string(MAX_CGP_BITWIDTH));
            }
            if (bitwidth < 1 || bitwidth > MAX_CGP_BITWIDTH) {
                throw invalid_argument("CGP bitwidth must be between 1 and " + to_string(MAX_CGP_BITWIDTH));
            }

            settings.setCGPBitwidth(static_cast<uint32_t>(bitwidth));
        } else if ((string)argv[i] == "-R" || (string)argv[i] == "--ratio") {
            if (trainingDataRatio_f) {
                throw invalid_argument("Duplicate argument -R/--ratio");
            }

            trainingDataRatio_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -R/--ratio");
            }

            int ratio;
            try {
                ratio = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -R/--ratio, expected a positive integer between 1 and 99");
            }
            if (ratio < 1 || ratio > 99) {
                throw invalid_argument("Training data ratio must be between 1 and 99");
            }

            settings.setTrainingDataRatio(static_cast<uint32_t>(ratio));
        } else if ((string)argv[i] == "-ib" || (string)argv[i] == "--bits-per-input") {
            if (maxBitsPerInput_f) {
                throw invalid_argument("Duplicate argument -ib/--bits-per-input");
            }

            maxBitsPerInput_f = true;
            i++;
            if (i >= argc) {
                throw invalid_argument("Missing value for argument -ib/--bits-per-input");
            }

            int inputBits;
            try {
                inputBits = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -ib/--bits-per-input, expected a positive integer between 1 and " + to_string(MAX_MAX_BITS_PER_INPUT));
            }
            if (inputBits < 1 || inputBits > MAX_MAX_BITS_PER_INPUT) {
                throw invalid_argument("Max bits per input must be between 1 and " + to_string(MAX_MAX_BITS_PER_INPUT));
            }

            settings.setMaxBitsPerInput(static_cast<uint32_t>(inputBits));
        } else if ((string)argv[i] == "-ob" || (string)argv[i] == "--bits-per-output") {
            if (maxBitsPerOutput_f) {
                throw invalid_argument("Duplicate argument -ob/--bits-per-output");
            }

            maxBitsPerOutput_f = true;
            i++;
            if (i >= argc) {
                throw invalid_argument("Missing value for argument -ob/--bits-per-output");
            }

            int outputBits;
            try {
                outputBits = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -ob/--bits-per-output, expected a positive integer between 1 and " + to_string(MAX_MAX_BITS_PER_OUTPUT));
            }
            if (outputBits < 1 || outputBits > MAX_MAX_BITS_PER_OUTPUT) {
                throw invalid_argument("Max bits per output must be between 1 and " + to_string(MAX_MAX_BITS_PER_OUTPUT));
            }

            settings.setMaxBitsPerOutput(static_cast<uint32_t>(outputBits));
        } else if ((string)argv[i] == "-ic" || (string)argv[i] == "--input-coding") {
            if (inputEncodMode_f) {
                throw invalid_argument("Duplicate argument -ic/--input-coding");
            }

            inputEncodMode_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -ic/--input-coding");
            }

            string ieMode = argv[i];
            if (ieMode == "binary") {
                settings.setInputEncodMode(BINARY);
            } else if (ieMode == "gray") {
                settings.setInputEncodMode(GRAY_CODE);
            } else if (ieMode == "onehot") {
                settings.setInputEncodMode(ONE_HOT);
            } else {
                throw invalid_argument("Invalid value for argument -ic/--input-coding, expected 'binary', 'gray' or 'onehot'");
            }
        } else if ((string)argv[i] == "-it" || (string)argv[i] == "--input-thres") {
            if (inputThresMode_f) {
                throw invalid_argument("Duplicate argument -it/--input-thres");
            }

            inputThresMode_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -it/--input-thres");
            }

            string itMode = argv[i];
            if (itMode == "quantization") {
                settings.setInputThresMode(QUANTIZATION);
            } else if (itMode == "quantiles") {
                settings.setInputThresMode(QUANTILES);
            } else if (itMode == "kmeans") {
                settings.setInputThresMode(K_MEANS);
            } else {
                throw invalid_argument("Invalid value for argument -it/--input-thres, expected 'quantization', 'quantiles' or 'kmeans'");
            }
        } else if ((string)argv[i] == "-oc" || (string)argv[i] == "--output-coding") {
            if (outputEncodMode_f) {
                throw invalid_argument("Duplicate argument -oc/--output-coding");
            }

            outputEncodMode_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -oc/--output-coding");
            }

            string oeMode = argv[i];
            if (oeMode == "binary") {
                settings.setOutputEncodMode(BINARY);
            } else if (oeMode == "gray") {
                settings.setOutputEncodMode(GRAY_CODE);
            } else if (oeMode == "onehot") {
                settings.setOutputEncodMode(ONE_HOT);
            } else {
                throw invalid_argument("Invalid value for argument -oc/--output-coding, expected 'binary', 'gray' or 'onehot'");
            }
        } else if ((string)argv[i] == "-ot" || (string)argv[i] == "--output-thres") {
            if (outputThresMode_f) {
                throw invalid_argument("Duplicate argument -ot/--output-thres");
            }

            outputThresMode_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -ot/--output-thres");
            }

            string otMode = argv[i];
            if (otMode == "quantization") {
                settings.setOutputThresMode(QUANTIZATION);
            } else if (otMode == "quantiles") {
                settings.setOutputThresMode(QUANTILES);
            } else if (otMode == "kmeans") {
                settings.setOutputThresMode(K_MEANS);
            } else {
                throw invalid_argument("Invalid value for argument -ot/--output-thres, expected 'quantization', 'quantiles', or 'kmeans'");
            }
        } else if ((string)argv[i] == "-p" || (string)argv[i] == "--population") {
            if (populationCnt_f) {
                throw invalid_argument("Duplicate argument -p/--population");
            }

            populationCnt_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -p/--population");
            }

            int population;
            try {
                population = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -p/--population, expected a positive integer");
            }
            if (population < 1) {
                throw invalid_argument("Population count must be positive");
            }

            settings.setPopulationCnt(static_cast<uint32_t>(population));
        } else if ((string)argv[i] == "-g" || (string)argv[i] == "--generations") {
            if (generationCnt_f) {
                throw invalid_argument("Duplicate argument -g/--generations");
            }

            generationCnt_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -g/--generations");
            }

            uint64_t generations;
            try {
                generations = stoull(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -g/--generations, expected a positive integer");
            }

            settings.setGenerationCnt(generations);
        } else if ((string)argv[i] == "-c" || (string)argv[i] == "--columns") {
            if (columns_f) {
                throw invalid_argument("Duplicate argument -c/--columns");
            }

            columns_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -c/--columns");
            }

            int columns;
            try {
                columns = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -c/--columns, expected a positive integer");
            }
            if (columns < 1) {
                throw invalid_argument("Number of columns must be positive");
            }

            settings.setColumns(static_cast<uint32_t>(columns));
        } else if ((string)argv[i] == "-r" || (string)argv[i] == "--rows") {
            if (rows_f) {
                throw invalid_argument("Duplicate argument -r/--rows");
            }

            rows_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -r/--rows");
            }

            int rows;
            try {
                rows = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -r/--rows, expected a positive integer");
            }
            if (rows < 1) {
                throw invalid_argument("Number of rows must be positive");
            }

            settings.setRows(static_cast<uint32_t>(rows));
        } else if ((string)argv[i] == "-l" || (string)argv[i] == "--levels-back") {
            if (levelsBack_f) {
                throw invalid_argument("Duplicate argument -l/--levels-back");
            }

            levelsBack_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -l/--levels-back");
            }

            int levelsBack;
            try {
                levelsBack = stoi(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -l/--levels-back, expected a positive integer");
            }
            if (levelsBack < 1) {
                throw invalid_argument("Levels back must be positive");
            }

            settings.setLevelsBack(static_cast<uint32_t>(levelsBack));
        } else if ((string)argv[i] == "-m" || (string)argv[i] == "--mutation-rate") {
            if (mutationRate_f) {
                throw invalid_argument("Duplicate argument -m/--mutation-rate");
            }

            mutationRate_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -m/--mutation-rate");
            }

            double mutationRate;
            try {
                mutationRate = stod(argv[i]);
            } catch (const exception&) {
                throw invalid_argument("Invalid value for argument -m/--mutation-rate, expected a number between 0.0 and 1.0");
            }
            if (mutationRate < 0.0 || mutationRate > 1.0) {
                throw invalid_argument("Mutation rate must be between 0.0 and 1.0");
            }

            settings.setMutationRate(mutationRate);
        } else if ((string)argv[i] == "-M" || (string)argv[i] == "--mutation-strategy") {
            if (mutationStrategy_f) {
                throw invalid_argument("Duplicate argument -M/--mutation-strategy");
            }

            mutationStrategy_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -M/--mutation-strategy");
            }

            string msMode = argv[i];
            if (msMode == "any") {
                settings.setMutationStrategy(ANY);
            } else if (msMode == "noduplicate") {
                settings.setMutationStrategy(ANY_NO_DUPLICATE);
            } else if (msMode == "untilactive") {
                settings.setMutationStrategy(UNTIL_ACTIVE_CHANGED);
            } else if (msMode == "activestatic") {
                settings.setMutationStrategy(ONLY_ACTIVE_STATIC);
            } else if (msMode == "activeupdate") {
                settings.setMutationStrategy(ONLY_ACTIVE_UPDATING);
            } else {
                throw invalid_argument("Invalid value for argument -M/--mutation-strategy, expected 'any', 'noduplicate', 'untilactive', 'activestatic' or 'activeupdate'");
            }
        } else if ((string)argv[i] == "-f" || (string)argv[i] == "--fitness-function") {
            if (fitnessFunction_f) {
                throw invalid_argument("Duplicate argument -f/--fitness-function");
            }

            fitnessFunction_f = true;
            i++;

            if (i >= argc) {
                throw invalid_argument("Missing value for argument -f/--fitness-function");
            }

            string ffMode = argv[i];
            if (ffMode == "bits") {
                settings.setFitnessFunction(WRONG_BITS);
            } else if (ffMode == "vectors") {
                settings.setFitnessFunction(WRONG_VECTORS);
            } else if (ffMode == "percentage") {
                settings.setFitnessFunction(PERCENTAGE_OF_WV);
            } else {
                throw invalid_argument("Invalid value for argument -f/--fitness-function, expected 'bits', 'vectors' or 'percentage'");
            }
        } else {
            if (datasetFilePath_f) {
                throw invalid_argument("Duplicate dataset file path argument");
            }

            datasetFilePath_f = true;
            settings.setDatasetFilePath(argv[i]);
        }
    }

    if (!datasetFilePath_f) {
        throw invalid_argument("Missing dataset file path argument");
    }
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
    try {
        parse(argc, argv);
        
        if (help_f) {
            return HELP_A;
        }
    
        if (settings.getThreadCnt() > 1 || experimentResultFileName_f) {
            return BATCH_RUN_A;
        }
        
        return SINGLE_RUN_A;
    } catch (const exception& e) {
        cerr << "ERROR: " << e.what() << endl;
        return ERROR_A;
    }
}

uint32_t ArgParser::getSeed() const {
    return settings.getSeed();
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