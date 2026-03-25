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

#include "runSettings.hpp"

using namespace std;


struct RunResult_s {
    uint32_t runID;
    int retVal;
    uint32_t seed;
    double accuracy;
    double runTime;
    // TODO topFitness, used fitness func, active nodes, transistor count, gate count, avg active mutated par generation, used mutation func 
};

class CGPRunner {
    private:
        RunSettings settings;

        RunResult_s runCGP(uint32_t runID, bool disableOutput);

    public:
        CGPRunner(RunSettings settings);
        ~CGPRunner() = default;

        int singleRun();
        int batchRun();
};

#endif // CGP_RUNNER_HPP