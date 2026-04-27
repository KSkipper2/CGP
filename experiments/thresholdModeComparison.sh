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
    "--rows"              "70"
    "--columns"           "50"
    "--levels-back"       "50"
    "--mutation-rate"     "0.03"
    "--mutation-strategy" "untilactive"
    "-t"                  "$THREAD_CNT"
)

# time estimate:
# 3 * 160 000 generations
# avg 0.00175 seconds/generation
# 480 000 * 0.00175 = 840 seconds = 14 minutes

for generations in 10000 50000 100000; do
    QUANTIZATION=("$CGP_EXEC" "--experiment" "ThresholdModeComparison_${generations}_${DATASET_NAME}" "-g" "$generations" "--input-thres" "quantization" "${EXPERIMENT_SETTINGS[@]}")
    QUANTILES=("$CGP_EXEC" "--experiment" "ThresholdModeComparison_${generations}_${DATASET_NAME}" "-g" "$generations" "--input-thres" "quantiles" "${EXPERIMENT_SETTINGS[@]}")
    KMEANS=("$CGP_EXEC" "--experiment" "ThresholdModeComparison_${generations}_${DATASET_NAME}" "-g" "$generations" "--input-thres" "kmeans" "${EXPERIMENT_SETTINGS[@]}")

    echo "${QUANTIZATION[@]}"
    "${QUANTIZATION[@]}"
    echo "${QUANTILES[@]}"
    "${QUANTILES[@]}"
    echo "${KMEANS[@]}"
    "${KMEANS[@]}"
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"