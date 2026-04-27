#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 27.04.2025

# run as ./experiments/graphTopologies.sh <dataset.arff> <threadCnt>

# script can be only run from root directory of the project (CGP)
cd "$(dirname "$0")/.." || exit 1

# shellcheck source=experiments/common.sh
source experiments/common.sh

EXPERIMENT_SETTINGS=(
    "$DATASET_PATH"
    "--generations"       "10000"
    "--input-thres"       "kmeans"
    "--mutation-rate"     "0.03"
    "--mutation-strategy" "untilactive"
    "-t"                  "$THREAD_CNT"
)

# time estimate:
# 13 runs
# generations: 10000, population: 4 -> 30 seconds/run
# 30s * 13 = 390s = 6.5 minutes
#
# 7 runs
# generations: 10000, population: 4 ->  30 seconds/run
# 30s * 7 = 210s = 3.5 minutes 

TALL_THIN1=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "1200" "--columns" "2" "--levels-back" "2" "${EXPERIMENT_SETTINGS[@]}")
TALL_THIN2=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "800" "--columns" "3" "--levels-back" "4" "${EXPERIMENT_SETTINGS[@]}")
TALL_THIN3=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "600" "--columns" "4" "--levels-back" "6" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_1_1=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "4" "--columns" "600" "--levels-back" "1" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_1_2=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "4" "--columns" "600" "--levels-back" "2" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_1_3=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "4" "--columns" "600" "--levels-back" "3" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_2_1=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "3" "--columns" "800" "--levels-back" "1" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_2_2=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "3" "--columns" "800" "--levels-back" "2" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_2_3=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "3" "--columns" "800" "--levels-back" "3" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_3_1=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "2" "--columns" "1200" "--levels-back" "1" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_3_2=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "2" "--columns" "1200" "--levels-back" "2" "${EXPERIMENT_SETTINGS[@]}")
WIDE_LAYERED_3_3=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "2" "--columns" "1200" "--levels-back" "3" "${EXPERIMENT_SETTINGS[@]}")
BOUNDED_DIRECTED_1=("$CGP_EXEC" "--experiment" "GraphTopologies_${DATASET_NAME}" "--rows" "1" "--columns" "2400" "--levels-back" "2400" "${EXPERIMENT_SETTINGS[@]}")

EXPERIMENT_SETTING_1=(
    "TALL_THIN1"
    "TALL_THIN2"
    "TALL_THIN3"
    "WIDE_LAYERED_1_1"
    "WIDE_LAYERED_1_2"
    "WIDE_LAYERED_1_3"
    "BOUNDED_DIRECTED_1"
)

EXPERIMENT_SETTING_2=(
    "TALL_THIN1"
    "TALL_THIN2"
    "TALL_THIN3"
    "WIDE_LAYERED_1_1"
    "WIDE_LAYERED_2_1"
    "WIDE_LAYERED_3_1"
    "BOUNDED_DIRECTED_1"
)

EXPERIMENT_SETTING_ALL=(
    "TALL_THIN1"
    "TALL_THIN2"
    "TALL_THIN3"
    "WIDE_LAYERED_1_1"
    "WIDE_LAYERED_1_2"
    "WIDE_LAYERED_1_3"
    "WIDE_LAYERED_2_1"
    "WIDE_LAYERED_2_2"
    "WIDE_LAYERED_2_3"
    "WIDE_LAYERED_3_1"
    "WIDE_LAYERED_3_2"
    "WIDE_LAYERED_3_3"
    "BOUNDED_DIRECTED_1"
)

for experiment_name in "${EXPERIMENT_SETTING_2[@]}"; do
    declare -n experiment="$experiment_name"
    echo "${experiment[*]}"
    "${experiment[@]}"
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"