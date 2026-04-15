/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 24.03.2026
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <future>
#include <chrono>
#include <filesystem>
#include <mutex>

#include "cgpRunner.hpp"
#include "fileHandler.hpp"
#include "datasetParser.hpp"
#include "dataConverter.hpp"
#include "debugPrints.hpp"
#include "cgp.hpp"

using namespace std;

static mutex printMutex;

CGPRunner::CGPRunner(RunSettings settings) : settings(settings) {}

RunResult_s CGPRunner::runCGP(uint32_t runID, bool disableOutput) {
    uint32_t seed = settings.getSeed() != 0 ? settings.getSeed() + runID : random_device{}() + runID; // ensures different seeds for parallel runs that possibly start at the same time
    
    if (!disableOutput) {
        // single run
        cout << "Seed: " << seed << endl;
    } else {
        // batch run
        {
            lock_guard<mutex> lock(printMutex);
            cout << "Thread " << runID << " started with seed " << seed << endl;
        }
    }


    RunResult_s result{
        .retVal = 0,
        .runID = runID,
        .seed = seed,
        .runTime = 0.0,
        .accuracy = 0.0,
        .topFitness = numeric_limits<uint32_t>::max(),
        .activeNodesCnt = 0,
        .transistorCnt = 0,
        .gateCnt = {}
    };

    try {
        // Parse dataset
        DatasetParser datasetParser{};

        auto parseStartTime = chrono::steady_clock::now();
        datasetParser.parseDataset(settings.getDatasetFilePath());
        double parseTime = TIME_ELAPSED(parseStartTime);

        Dataset& dataset = datasetParser.getDataset();
        
        LOG("Dataset parsed in " << parseTime << " s");
        LOG("Dataset '" << dataset.name << "' successfully parsed.");
        LOG("Number of attributes: " << dataset.attribs.size());
        LOG("Number of data instances: " << dataset.data.size());
        
        // Convert dataset to CGP representation
        DataConverterConfig dcConfig = settings.getDataConverterConfig();
        DataConverter dataConverter{dcConfig};

        auto conversionStartTime = chrono::steady_clock::now();
        dataConverter.convertData(dataset, result.seed);
        double conversionTime = TIME_ELAPSED(conversionStartTime);
        
        CGPData& convertedData = dataConverter.getConvertedData();
        
        LOG("Data conversion completed in " << conversionTime << " s");
        LOG("Training data vectors: " << convertedData.trainingDataCnt);
        LOG("Test data vectors: " << convertedData.testDataCnt);
        
        // Initialize and run CGP
        CGPConfig cgpConfig = settings.getCGPConfig();
        CGP cgp{cgpConfig, convertedData, result.seed};
        
        auto runStartTime = chrono::steady_clock::now();
        cgp.run();
        double CGPRunTime = TIME_ELAPSED(runStartTime);

        result.runTime = CGPRunTime;
        result.accuracy = cgp.getAccuracy();
        result.topFitness = cgp.getTopFitness();
        result.activeNodesCnt = cgp.getActiveNodesCnt();
        result.transistorCnt = cgp.getTransistorCnt();
        result.gateCnt = cgp.getGateCnt();

        LOG("CGP run completed in " << CGPRunTime << " s");
        LOG("Accuracy: " << (result.accuracy * 100.0) << " %");
        LOG("Top fitness: " << result.topFitness);
        LOG("Average time per generation: " << CGPRunTime / cgpConfig.generationCnt << " s");
        
        // cgp.getResult("logNew.txt", dataset, dcConfig, dataConverter.getAttributeThresholds(), cgpConfig, CGPRunTime); // TODO eventually REMOVE
        cgp.generateChFile(settings.getRunSettings(), CGPRunTime, runID);
    } catch (const exception& e) {
        cerr << "ERROR: " << e.what() << endl;
        result.retVal = 1;
    } catch (...) {
        cerr << "ERROR: Run " << runID << " failed with unknown exception" << endl;
        result.retVal = 1;
    }

    return result;
}

int CGPRunner::singleRun() {
    cout << "Application started." << endl;
    
    auto startTime = chrono::steady_clock::now();
    RunResult_s result = runCGP(0, false);
    double runTime = TIME_ELAPSED(startTime);

    // TODO function for this
    long long totalSeconds = static_cast<long long>(runTime);
    long long hours = totalSeconds / 3600;
    long long minutes = (totalSeconds % 3600) / 60;
    long long seconds = totalSeconds % 60;

    cout << "Application finished in "
           << std::setfill('0') << std::setw(2) << hours << ":"
           << std::setfill('0') << std::setw(2) << minutes << ":"
           << std::setfill('0') << std::setw(2) << seconds << " \n";
    return result.retVal;
}

int CGPRunner::batchRun() {
    cout << "Application started." << endl;
    auto startTime = chrono::steady_clock::now();

    string resultsDir = "results";
    filesystem::create_directories(resultsDir);

    string experimentFileName = resultsDir + "/" + settings.getExperimentName() + ".csv";
    bool isNewFile = !filesystem::exists(experimentFileName);
    ofstream experimentResults = ofstream(experimentFileName, ios::app);

    if (!experimentResults.is_open()) {
        cerr << "ERROR: Failed to open experiment results file: " << experimentFileName << endl;
        return 1;
    }

    // Write CSV header if file is new
    if (isNewFile) {
        experimentResults << "seed,runTime,accuracy,topFitness,activeNodesCnt,transistorCnt,"
                          << "andGate:cnt,orGate:cnt,xorGate:cnt,bufGate:cnt,notGate:cnt,addGate:cnt,"
                          << "cgpBitwidth,trainingDataRatio,maxBitsPerInput,maxBitsPerOutput,inputEncodMode,inputThresMode,outputEncodMode,outputThresMode,populationCnt,generationCnt,columns,rows,levelsBack,mutationRate\n";
    }

    vector<future<RunResult_s>> threads;
    uint32_t threadCnt = settings.getThreadCnt();

    for (uint32_t i = 0; i < threadCnt; i++) {
        threads.push_back(async(launch::async, &CGPRunner::runCGP, this, i, true));
    }

    int retVal = 0;

    for (uint32_t i = 0; i < threadCnt; i++) {
        RunResult_s result = threads[i].get();

        if (result.retVal != 0) {
            cerr << "ERROR: Thread " << i << " run failed" << endl;
            retVal |= result.retVal;
            continue;
        }

        cout << "Thread " << i << " completed. Accuracy: " << (result.accuracy * 100.0) << " %, Run time: " << result.runTime << " s" << endl;

        experimentResults << result.seed << ","
                          << result.runTime << ","
                          << result.accuracy << ","
                          << result.topFitness << ","
                          << result.activeNodesCnt << ","
                          << result.transistorCnt << ",";
        
        for (const auto& [gateName, gateCount] : result.gateCnt) {
            experimentResults << gateName << ":" << gateCount << "," ;
        }

        // TODO make function elsewhere
        auto getTMName = [](ThresholdMode mode) -> string {
            if (mode == QUANTIZATION) return "Quantization";
            else if (mode == QUANTILES) return "Quantiles";
            else return "K-Means";
        };

        auto getEMName = [] (EncodingMode mode) -> string {
            if (mode == BINARY) return "Binary";
            else if (mode == GRAY_CODE) return "Gray code";
            else return "One-hot";
        };

        RunSettings_s runSettings = settings.getRunSettings();
        experimentResults << runSettings.cgpBitwidth << ","
                          << runSettings.trainingDataRatio << ","
                          << runSettings.maxBitsPerInput << ","
                          << runSettings.maxBitsPerOutput << ","
                          << getEMName(runSettings.inputEncodMode) << ","
                          << getTMName(runSettings.inputThresMode) << ","
                          << getEMName(runSettings.outputEncodMode) << ","
                          << getTMName(runSettings.outputThresMode) << ","
                          << runSettings.populationCnt << ","
                          << runSettings.generationCnt << ","
                          << runSettings.columns << ","
                          << runSettings.rows << ","
                          << runSettings.levelsBack << ","
                          << runSettings.mutationRate;

        experimentResults << "\n";
    }

    experimentResults.close();

    double runTime = TIME_ELAPSED(startTime);
    // TODO function for this
    long long totalSeconds = static_cast<long long>(runTime);
    long long hours = totalSeconds / 3600;
    long long minutes = (totalSeconds % 3600) / 60;
    long long seconds = totalSeconds % 60;

    cout << "Application finished in "
           << std::setfill('0') << std::setw(2) << hours << ":"
           << std::setfill('0') << std::setw(2) << minutes << ":"
           << std::setfill('0') << std::setw(2) << seconds << " \n";

    return retVal;
}