#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 11.04.2025

# run as ./experiments/calibration.sh <dataset.arff> <threadCnt>

# script can be only run from root directory of the project (CGP)
cd "$(dirname "$0")/.." || exit 1

# shellcheck source=experiments/common.sh
source experiments/common.sh

EXPERIMENT_SETTINGS=(
    "$DATASET_PATH"
    "--generations"       "10000"  # 50 000
    "--mutation-rate"     "0.03"
    "--mutation-strategy" "untilactive"
    "-t"                  "$THREAD_CNT"
)

# time estimate:
# 42 runs
# generations: 10000, population: 4 -> 30 seconds/run
# 30s * 42 = 1260s = 21 minutes 

for rows in 5 10 20 40 50 60 70 90 100 120 150 200; do
    ROW_CALIBRATION=("$CGP_EXEC" "--experiment" "RowCalibration_${DATASET_NAME}" "-r" "$rows" "-c" "50" "-l" "50" "${EXPERIMENT_SETTINGS[@]}")
    echo "${ROW_CALIBRATION[@]}"
    "${ROW_CALIBRATION[@]}"
done

for columns in 5 10 20 40 50 60 70 90 100 120 150 200; do
    COLUMN_CALIBRATION=("$CGP_EXEC" "--experiment" "ColumnCalibration_${DATASET_NAME}" "-c" "$columns" "-r" "70" "-l" "75" "${EXPERIMENT_SETTINGS[@]}")
    echo "${COLUMN_CALIBRATION[@]}"
    "${COLUMN_CALIBRATION[@]}"
done

for lback in 5 10 20 50 100 500; do
    for columns in 20 50 100; do
        LBACK_CALIBRATION=("$CGP_EXEC" "--experiment" "LBackCalibration_${DATASET_NAME}" "-l" "$lback" "-c" "$columns" "-r" "50" "${EXPERIMENT_SETTINGS[@]}")
        echo "${LBACK_CALIBRATION[@]}"
        "${LBACK_CALIBRATION[@]}"
    done
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"