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

#include "cgpRunner.hpp"
#include "fileHandler.hpp"
#include "datasetParser.hpp"
#include "dataConverter.hpp"
#include "debugPrints.hpp"
#include "cgp.hpp"

using namespace std;


CGPRunner::CGPRunner(RunSettings settings) : settings(settings) {}

RunResult_s CGPRunner::runCGP(uint32_t runID, bool disableOutput) {
    RunResult_s result{
        .runID = runID,
        .retVal = 0,
        .seed = random_device{}() + runID, // ensures different seeds for parallel runs that possibly start at the same time
        .accuracy = 0.0,
        .runTime = 0.0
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
        if (!dataConverter.convertData(dataset)) {
            result.retVal = 1;
            return result;
        }
        double conversionTime = TIME_ELAPSED(conversionStartTime);
        
        CGPData& convertedData = dataConverter.getConvertedData();
        
        LOG("Data conversion completed in " << conversionTime << " s");
        LOG("Training data vectors: " << convertedData.trainingDataCnt);
        LOG("Test data vectors: " << convertedData.testDataCnt);
        
        // Initialize and run CGP
        CGPConfig cgpConfig = settings.getCGPConfig();
        CGP cgp{cgpConfig, convertedData};
        
        auto runStartTime = chrono::steady_clock::now();
        cgp.run();
        // cgp.assessAccuracy();
        double CGPRunTime = TIME_ELAPSED(runStartTime);
        result.runTime = CGPRunTime;
        LOG("CGP run completed in " << CGPRunTime << " s");
        LOG("Average time per generation: " << CGPRunTime / cgpConfig.generationCnt << " s");
        
        // cgp.getResult("log.txt", dataset, dcConfig, dataConverter.getAttributeThresholds(), cgpConfig, TIME_ELAPSED(runStartTime));
        cgp.generateChFile(settings.getRunSettings(), CGPRunTime);
        
        return result;
    } catch (const exception& e) {
        cerr << "ERROR: " << e.what() << endl;
        result.retVal = 1;
        return result;
    } catch (...) {
        cerr << "ERROR: Run " << runID << " failed with unknown exception" << endl;
        result.retVal = 1;
        return result;
    }
}

int CGPRunner::singleRun() {
    return runCGP(0, false).retVal; // TODO make better
}

int CGPRunner::batchRun() {
    string experimentFileName = settings.getExperimentName() + ".csv";
    ofstream experimentResults = ofstream(experimentFileName, ios::app);

    if (!experimentResults.is_open()) {
        cerr << "ERROR: Failed to open experiment results file: " << experimentFileName << endl;
        return 1;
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
        }
        retVal |= result.retVal;
    }

    experimentResults.close();
    return retVal;
}