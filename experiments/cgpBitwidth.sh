#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 15.04.2025

# run as ./experiments/cgpBitwidth.sh <dataset.arff> <threadCnt>

# script can be only run from root directory of the project (CGP)
cd "$(dirname "$0")/.." || exit 1

# shellcheck source=experiments/common.sh
source experiments/common.sh

EXPERIMENT_SETTINGS=(
    "$DATASET_PATH"
    "--generations"       "50000"
    "--rows"              "25"
    "--columns"           "100"
    "--levels-back"       "20"
    "--input-thres"       "kmeans"
    "--mutation-rate"     "0.03"
    "--mutation-strategy" "untilactive"
    "--thread"            "$THREAD_CNT"
)

# time estimate:
# 3 runs
# generations: 50000, population: 4 -> 150 seconds/run
# 150s * 3 = 450s = 7.5 minutes

for bitwidth in 1 2 4; do
    CGP_BITWIDTH=("$CGP_EXEC" "--experiment" "CGPBitwidth_${bitwidth}_${DATASET_NAME}" "--bitwidth" "$bitwidth" "${EXPERIMENT_SETTINGS[@]}")
    echo "${CGP_BITWIDTH[@]}"
    "${CGP_BITWIDTH[@]}"
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"