#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 13.04.2025

# run as ./experiments/thresholdModeComparison.sh <dataset.arff> <threadCnt>

# script can be only run from root directory of the project (CGP)
cd "$(dirname "$0")/.." || exit 1

# shellcheck source=experiments/common.sh
source experiments/common.sh

EXPERIMENT_SETTINGS=(
    "$DATASET_PATH"
    "--rows"              "25"
    "--columns"           "100"
    "--levels-back"       "20"
    "--input-thres"       "kmeans"
    "--mutation-rate"     "0.03"
    "--mutation-strategy" "untilactive"
    "-t"                  "$THREAD_CNT"
)

# time estimate:
# total evaluations: 12 * 400 000
# avg 0.0004375 seconds/evaluation
# 12 * 400 000 * 0.0004375 = 2100 seconds = 35 minutes

# populationCnt * generationCnt = 400 000
TOTAL_EVALUATIONS=400000

for population in 4 8 10 16 20 25 32 40 50 100 200 400; do
    generations=$((TOTAL_EVALUATIONS / population))

    POPULATION_VS_GENERATION=("$CGP_EXEC" "--experiment" "PopulationVsGeneration_${DATASET_NAME}" "-g" "$generations" "-p" "$population" "${EXPERIMENT_SETTINGS[@]}")
    echo "${POPULATION_VS_GENERATION[@]}"
    "${POPULATION_VS_GENERATION[@]}"
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"