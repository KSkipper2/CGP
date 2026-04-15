#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 13.04.2025

# script can be only run from root directory of the project (CGP)
cd "$(dirname "$0")/.." || exit 1

# shellcheck source=experiments/common.sh
source experiments/common.sh

EXPERIMENT_SETTINGS=(
    "$DATASET_PATH"
    "--rows" "25"               # TODO as per calibration
    "--columns" "100"           # TODO as per calibration
    "--levels-back" "20"        # TODO as per calibration
    "--input-thres" "kmeans"    # TODO as per experiment results
    "--mutation-rate" "0.003"
    "-t" "10"                   # 20
)

# time estimate:
# total evaluations: 12 * 400 000
# avg 0.003/4 seconds/evaluation
# 12 * 400 000 * 0.00075 = 3600 seconds = 1 hour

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