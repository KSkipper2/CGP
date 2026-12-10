/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 24.03.2026
 */

#include <cstdint>
#include <iostream>
#include <fstream>
#include <vector>
#include <future>
#include <chrono>
#include <filesystem>
#include <mutex>
#include <string>

#include "cgpRunner.hpp"
#include "fileHandler.hpp"
#include "datasetParser.hpp"
#include "dataConverter.hpp"
#include "debugPrints.hpp"
#include "cgp.hpp"
#include "helperFunctions.hpp"

using namespace std;


static mutex printMutex;

CGPRunner::CGPRunner(RunSettings settings) : settings(settings) {}


/**
 * @brief Generates CSV header for experiment results file
 * 
 * @param file Output file stream of experiment results file, file is expected to be open in append mode
 */
void CGPRunner::makeCSVheader(ofstream& file, uint32_t classCnt) {
    file << "seed,"
         << "runTime,"
         << "testAccuracy,"
         << "trainingAccuracy,"
         << "wholeAccuracy,";
    for (uint32_t cls = 0; cls < classCnt; cls++) {
        file << "testPrecisionClass" << to_string(cls) << ","
             << "testRecallClass" << to_string(cls) << ","
             << "testF1Class" << to_string(cls) << ","
             << "trainingPrecisionClass" << to_string(cls) << ","
             << "trainingRecallClass" << to_string(cls) << ","
             << "trainingF1Class" << to_string(cls) << ","
             << "wholePrecisionClass" << to_string(cls) << ","
             << "wholeRecallClass" << to_string(cls) << ","
             << "wholeF1Class" << to_string(cls) << ",";
    }
    file << "topFitness,"
         << "activeNodesCnt,"
         << "transistorCnt,"
         << "andGate:cnt,"
         << "orGate:cnt,"
         << "xorGate:cnt,"
         << "bufGate:cnt,"
         << "notGate:cnt,"
         << "addGate:cnt,"
         << "chipArea,"
         << "cgpBitwidth,"
         << "trainingDataRatio,"
         << "maxBitsPerInput,"
         << "maxBitsPerOutput,"
         << "inputEncodMode,"
         << "inputThresMode,"
         << "outputEncodMode,"
         << "outputThresMode,"
         << "populationCnt,"
         << "generationCnt,"
         << "columns,"
         << "rows,"
         << "levelsBack,"
         << "mutationRate,"
         << "mutationStrategy,"
         << "fitnessFunction" << endl;
}

/**
 * @brief Generates CSV entry for a single run result and appends it to experiment results file
 * 
 * @param file Output file stream of experiment results file, file is expected to be open in append mode
 * @param result Run result to be written as a CSV entry
 */
void CGPRunner::makeCSVentry(ofstream& file, uint32_t classCnt, const RunResult_s& result){
    file << result.seed << ","
         << result.runTime << ","
         << result.accuracy.test << ","
         << result.accuracy.training << ","
         << result.accuracy.whole << ",";
    for (uint32_t cls = 0; cls < classCnt; cls++) {
        file << to_string(result.precision.test[cls]) << ","
             << to_string(result.recall.test[cls]) << ","
             << to_string(result.f1.test[cls]) << ","
             << to_string(result.precision.training[cls]) << ","
             << to_string(result.recall.training[cls]) << ","
             << to_string(result.f1.training[cls]) << ","
             << to_string(result.precision.whole[cls]) << ","
             << to_string(result.recall.whole[cls]) << ","
             << to_string(result.f1.whole[cls]) << ",";
    }
    file << result.topFitness << ","
         << result.activeNodesCnt << ","
         << result.transistorCnt << ",";

    for (const char* gate : {"AND", "OR", "XOR", "BUF", "NOT", "ADD"}) {
        file << gate << ':' << result.gateCnt.at(gate) << ',';
    }
    // for (const auto& [gateName, gateCount] : result.gateCnt) {
    //     file << gateName << ":" << gateCount << "," ;
    // }

    file << result.chipArea << ",";

    RunSettings_s runSettings = settings.getRunSettings();
    file << runSettings.cgpBitwidth << ","
         << runSettings.trainingDataRatio << ","
         << runSettings.maxBitsPerInput << ","
         << runSettings.maxBitsPerOutput << ","
         << getEncodingModeName(runSettings.inputEncodMode) << ","
         << getThresholdModeName(runSettings.inputThresMode) << ","
         << getEncodingModeName(runSettings.outputEncodMode) << ","
         << getThresholdModeName(runSettings.outputThresMode) << ","
         << runSettings.populationCnt << ","
         << runSettings.generationCnt << ","
         << runSettings.columns << ","
         << runSettings.rows << ","
         << runSettings.levelsBack << ","
         << runSettings.mutationRate << ","
         << result.usedMutationFunc << ","
         << result.usedFitnessFunc << endl;
}

/**
 * @brief Executes a single CGP run with given settings and returns the result
 * 
 * Generated .ch file is saved into `results/chFiles` directory (if not present, it is created)
 * 
 * @param runID ID of the run, used for generating unique seed and for identifying the run in batch mode
 * @param disableOutput If true, run doesn't print any output to console
 * 
 * @return RunResult_s struct containing results of the run
 */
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
        .accuracy = {},
        .precision = {},
        .recall = {},
        .f1 = {},
        .topFitness = numeric_limits<uint32_t>::max(),
        .activeNodesCnt = 0,
        .transistorCnt = 0,
        .gateCnt = {},
        .chipArea = 0.0,
        .usedMutationFunc = "",
        .usedFitnessFunc = ""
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
        result.precision = cgp.getPrecision();
        result.recall = cgp.getRecall();
        result.f1 = cgp.getF1();
        result.topFitness = cgp.getTopFitness();
        result.activeNodesCnt = cgp.getActiveNodesCnt();
        result.transistorCnt = cgp.getTransistorCnt();
        result.gateCnt = cgp.getGateCnt();
        result.chipArea = cgp.getChipArea();
        result.usedMutationFunc = cgp.getUsedMutationFunc();
        result.usedFitnessFunc = cgp.getUsedFitnessFunc();

        LOG("CGP run completed in " << CGPRunTime << " s");
        LOG("Accuracy: " << (result.accuracy.test * 100.0) << " %");
        LOG("Top fitness: " << result.topFitness);
        LOG("Average time per generation: " << CGPRunTime / cgpConfig.generationCnt << " s");
        
        // cgp.getResult("logNew.txt", dataset, dcConfig, dataConverter.getAttributeThresholds(), cgpConfig, CGPRunTime); // TODO eventually REMOVE
        RunSettings_s runSettings = settings.getRunSettings();
        runSettings.seed = result.seed; // update seed
        cgp.generateChFile(runSettings, CGPRunTime, runID);
    } catch (const exception& e) {
        cerr << "ERROR: " << e.what() << endl;
        result.retVal = 1;
    } catch (...) {
        cerr << "ERROR: Run " << runID << " failed with unknown exception" << endl;
        result.retVal = 1;
    }

    return result;
}

/**
 * @brief Executes a single CGP run with given settings
 * 
 * @return 0 if run completed successfully
 * @return 1 if run failed with an error
 */
int CGPRunner::singleRun() {
    cout << "Application started." << endl;
    
    auto startTime = chrono::steady_clock::now();
    RunResult_s result = runCGP(0, false);
    double runTime = TIME_ELAPSED(startTime);

    cout << "Application finished in ";
    printFormatedTime(cout, runTime);
    cout << " \n";

    return result.retVal;
}

/**
 * @brief Executes multiple CGP runs in parallel according to settings and saves results to CSV file
 * 
 * Generated .csv file is saved into `results` directory (if not present, it is created)
 * 
 * @return 0 if all runs completed successfully
 * @return 1 if any run failed with an error
 */
int CGPRunner::batchRun() {
    cout << "Application started." << endl;
    auto startTime = chrono::steady_clock::now();

    string resultsDir = "results";
    filesystem::create_directories(resultsDir);

    string experimentFileName = resultsDir + "/" + settings.getExperimentName() + ".csv";
    bool needsHeader = !filesystem::exists(experimentFileName) || filesystem::file_size(experimentFileName) == 0;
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
            retVal |= result.retVal;
            continue;
        }

        cout << "Thread " << i << " completed. Accuracy: " << (result.accuracy.test * 100.0) << " %, Run time: " << result.runTime << " s" << endl;


        // Write CSV header if file is new or empty; necessary after first run, due to header needing classCnt (= result.metric.anything.size())
        uint32_t classCnt = result.precision.whole.size();
        if (needsHeader) {
            makeCSVheader(experimentResults, classCnt);
            needsHeader = false;
        }

        makeCSVentry(experimentResults, classCnt, result);
    }

    experimentResults.close();

    double runTime = TIME_ELAPSED(startTime);

    cout << "Application finished in ";
    printFormatedTime(cout, runTime);
    cout << " \n";

    return retVal;
}