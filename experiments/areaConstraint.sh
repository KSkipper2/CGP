#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 05.05.2025

# run as ./experiments/areaConstraint.sh <dataset.arff> <threadCnt>

# script can be only run from root directory of the project (CGP)
cd "$(dirname "$0")/.." || exit 1

# shellcheck source=experiments/common.sh
source experiments/common.sh

EXPERIMENT_SETTINGS=(
    "$DATASET_PATH"
    "--generations"       "10000"
    "--rows"              "1"
    "--mutation-rate"     "0.03"
    "--mutation-strategy" "untilactive"
    "--thread"            "$THREAD_CNT"
)

# time estimate:
#   Iris:          17 s
#   KC1:           31 s
#   Seismic Bumps: 35 s

for nodeCnt in 10 25 50 75 100 250 500 750 1000 2500 5000; do
    AREA_CONSTRAINT=("$CGP_EXEC" "--experiment" "AreaConstraint_${DATASET_NAME}" "--columns" "$nodeCnt" "--levels-back" "$nodeCnt" "${EXPERIMENT_SETTINGS[@]}")
    echo "${AREA_CONSTRAINT[@]}"
    "${AREA_CONSTRAINT[@]}"
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"