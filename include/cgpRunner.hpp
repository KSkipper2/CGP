/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 24.03.2026
 */

#ifndef CGP_RUNNER_HPP
#define CGP_RUNNER_HPP

#include <cstdint>
#include <string>
#include <map>
#include <vector>

#include "runSettings.hpp"

using namespace std;


struct ModelAccuracy_s {
    double training;
    double test;
    double whole;
};

struct ModelPrecision_s {
    vector<double> training;
    vector<double> test;
    vector<double> whole;
};

struct ModelRecall_s {
    vector<double> training;
    vector<double> test;
    vector<double> whole;
};

struct ModelF1_s {
    vector<double> training;
    vector<double> test;
    vector<double> whole;
};

struct RunResult_s {
    int retVal;
    
    uint32_t runID;
    uint32_t seed;
    
    double runTime;
    
    ModelAccuracy_s accuracy;
    ModelPrecision_s precision;
    ModelRecall_s recall;
    ModelF1_s f1;
    uint32_t topFitness;
    uint32_t activeNodesCnt;
    uint32_t transistorCnt;
    map<string, uint32_t> gateCnt;
    double chipArea;
    string usedMutationFunc;
    string usedFitnessFunc;
    // double avgActiveMutatedPerGen; // TODO
};


/**
 * @brief Class for running CGP according to specified settings
 */
class CGPRunner {
    private:
        RunSettings settings;

        void makeCSVheader(ofstream& file, uint32_t classCnt);
        void makeCSVentry(ofstream& file, uint32_t classCnt, const RunResult_s& result);

        RunResult_s runCGP(uint32_t runID, bool disableOutput);

    public:
        CGPRunner(RunSettings settings);
        ~CGPRunner() = default;

        int singleRun();
        int batchRun();
};

#endif // CGP_RUNNER_HPP