#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 11.04.2025

# IMPORTANT: run script from root directory of the project (CGP)

set -eu

if [ $# -ne 1 ]; then
    echo "Usage: $0 <dataset.arff>"
    exit 1
fi

DATASET_PATH=$1

if [ ! -f "$DATASET_PATH" ]; then
    echo "Error: Dataset '$DATASET_PATH' does not exist."
    exit 1
fi

FILENAME=$(basename -- "$DATASET_PATH")
DATASET_NAME="${FILENAME%.*}"

EXPERIMENT_SETTINGS=(
    "--generations" "10000"  # 50 000
    "-t" "20"                # 10
)

case "$(uname -s)" in
    CYGWIN*|MINGW32*|MSYS*|MINGW*)
        # Windows environments
        CGP_EXEC="./cgp.exe"
        ;;
    *)
        # Linux, macOS, or other UNIX-like systems
        CGP_EXEC="./cgp"
        ;;
esac

calibrate_rows() {
    local rows=$1
    "$CGP_EXEC" "$DATASET_PATH" "${EXPERIMENT_SETTINGS[@]}" "--experiment" "RowCalibration_${DATASET_NAME}" "-r" "$rows" "-c" "50" "-l" "50"
}

calibrate_columns(){
    local columns=$1
    "$CGP_EXEC" "$DATASET_PATH" "${EXPERIMENT_SETTINGS[@]}" "--experiment" "ColumnCalibration_${DATASET_NAME}" "-c" "$columns" "-r" "50" "-l" "75"
}

calibrate_lback() {
    local lback=$1
    "$CGP_EXEC" "$DATASET_PATH" "${EXPERIMENT_SETTINGS[@]}" "--experiment" "LBackCalibration_${DATASET_NAME}" "-l" "$lback" "-r" "100" "-c" "100"
}


make

for rows in 5 10 20 40 50 60 70 90 100 120 150 200; do
    calibrate_rows "$rows"
done

for columns in 5 10 20 40 50 60 70 90 100 120 150 200; do
    calibrate_columns "$columns"
done

for lback in 5 10 15 20 30 40 50 75 80 90 95 100; do
    calibrate_lback "$lback"
done