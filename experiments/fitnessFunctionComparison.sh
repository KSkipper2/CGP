#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 05.05.2025

# run as ./experiments/fitnessFunctionComparison.sh <dataset.arff> <threadCnt>

# script can be only run from root directory of the project (CGP)
cd "$(dirname "$0")/.." || exit 1

# shellcheck source=experiments/common.sh
source experiments/common.sh

EXPERIMENT_SETTINGS=(
    "$DATASET_PATH"
    "--generations"       "10000"
    "--rows"              "1"
    "--columns"           "2500"
    "--levels-back"       "2500"
    "--mutation-rate"     "0.03"
    "--mutation-strategy" "untilactive"
    "--thread"            "$THREAD_CNT"
)

# time estimate:
#   Iris:          12 s
#   KC1:           17 s
#   Seismic Bumps: 22 s

for fitnessFunction in "bits" "vectors" "percentage"; do
    FITNESS_FUNCTION_COMPARISON=("$CGP_EXEC" "--experiment" "FitnessFunctionComparison_${DATASET_NAME}" "--fitness-function" "$fitnessFunction" "${EXPERIMENT_SETTINGS[@]}")
    echo "${FITNESS_FUNCTION_COMPARISON[@]}"
    "${FITNESS_FUNCTION_COMPARISON[@]}"
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"