#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 13.04.2025

# run as ./experiments/generationParamInfluence.sh <dataset.arff> <threadCnt>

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
# 1 666 660 generations
# avg 0.003 seconds/generation
# 1 666 660 * 0.003 = 5000 seconds = 83 minutes = 1 hour and 23 minutes

for generations in 10 50 100 500 1000 5000 10000 50000 100000 500000 1000000; do
    GENERATION_INFLUENCE=("$CGP_EXEC" "--experiment" "GenerationInfluence_${DATASET_NAME}" "-g" "$generations" "${EXPERIMENT_SETTINGS[@]}")
    echo "${GENERATION_INFLUENCE[@]}"
    "${GENERATION_INFLUENCE[@]}"
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"