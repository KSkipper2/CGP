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

#include "runSettings.hpp"

using namespace std;


struct RunResult_s {
    int retVal;
    
    uint32_t runID;
    uint32_t seed;
    
    double runTime;
    
    double accuracy;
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

        void makeCSVheader(ofstream& file);
        void makeCSVentry(ofstream& file, const RunResult_s& result);

        RunResult_s runCGP(uint32_t runID, bool disableOutput);

    public:
        CGPRunner(RunSettings settings);
        ~CGPRunner() = default;

        int singleRun();
        int batchRun();
};

#endif // CGP_RUNNER_HPP