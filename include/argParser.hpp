/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 24.02.2026
 */

#ifndef ARG_PARSER_HPP
#define ARG_PARSER_HPP

#include <cstdint>
#include <string>

#include "runSettings.hpp"
#include "constants.hpp"

using namespace std;


/**
 * @brief Actions returned by ArgParser::parseArgs function
 * 
 * Actions:
 * 
 *  - `SINGLE_RUN_A`: arguments parsed successfully and help flag is not set
 * 
 *  - `BATCH_RUN_A`: arguments parsed successfully, help flag not set, thread cnt > 1 or experiment flag set
 * 
 *  - `HELP_A`: help flag is set
 * 
 *  - `ERROR_A`: error occured during argument parsing
 */
enum Action {
    SINGLE_RUN_A,
    BATCH_RUN_A,
    HELP_A,
    ERROR_A
};

/**
 * @brief Class for parsing command line arguments
 * 
 * Both short and long opts are supported, arguments can be specified in any order, but duplicate arguments are not allowed.
 * Detailed info about supported arguments can be found in `ArgParser::parse` description.
 */
class ArgParser {
    private:
        // flags
        bool help_f = false;
        bool seed_f = false;
        bool thread_f = false;
        bool experimentResultFileName_f = false;
        bool cgpBitwidth_f = false;
        bool trainingDataRatio_f = false;
        bool maxBitsPerInput_f = false;
        bool maxBitsPerOutput_f = false;
        bool inputEncodMode_f = false;
        bool inputThresMode_f = false;
        bool outputEncodMode_f = false;
        bool outputThresMode_f = false;
        bool populationCnt_f = false;
        bool generationCnt_f = false;
        bool columns_f = false;
        bool rows_f = false;
        bool levelsBack_f = false;
        bool mutationRate_f = false;
        bool mutationStrategy_f = false;
        bool fitnessFunction_f = false;
        bool datasetFilePath_f = false;

        // arguments
        RunSettings settings;

        void parse(int argc, char** argv);

    public:
        ArgParser() = default;
        ~ArgParser() = default;

        Action parseArgs(int argc, char** argv);
        uint32_t getSeed() const;
        uint32_t getThreadCnt() const;
        string getExperimentName() const;
        string getDatasetFilePath() const;
        DataConverterConfig getDataConverterConfig() const;
        CGPConfig getCGPConfig() const;
        RunSettings_s getRunSettingsStruct() const;
        RunSettings getRunSettingsObj() const;
};

#endif // ARG_PARSER_HPP