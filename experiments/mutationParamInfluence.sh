#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 05.05.2025

# run as ./experiments/mutationParamInfluence.sh <dataset.arff> <threadCnt>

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
    "--input-thres"       "kmeans"
    "--mutation-strategy" "untilactive"
    "--thread"            "$THREAD_CNT"
)

# time estimate:
#   Iris:          14 min 12 s
#   KC1:           20 min  5 s
#   Seismic Bumps: 21 min  2 s

for mutationRate in 0.003 0.006 0.009 0.012 0.015 0.018 0.021 0.024 0.027 0.030 0.033 0.036 0.039 0.042 0.045 0.048 0.051 0.054 0.057 0.060 0.063 0.066 0.069 0.072 0.075 0.078 0.081 0.084 0.087 0.090 0.093 0.096 0.099 0.102 0.105 0.108 0.111 0.114 0.117 0.120 0.123 0.126 0.129 0.132 0.135 0.138 0.141 0.144 0.147 0.150 0.153 0.156 0.159 0.162 0.165 0.168 0.171 0.174 0.177 0.180 0.183 0.186 0.189 0.192 0.195 0.198 0.201 0.204 0.207 0.210 0.213 0.216 0.219 0.222 0.225 0.228 0.231 0.234 0.237 0.240 0.243 0.246 0.249 0.252 0.255 0.258 0.261 0.264 0.267 0.270 0.273 0.276 0.279 0.282 0.285 0.288 0.291 0.294 0.297 0.300 ; do
    MUTATION_INFLUENCE=("$CGP_EXEC" "--experiment" "MutationParamInfluence_${DATASET_NAME}" "--mutation-rate" "$mutationRate" "${EXPERIMENT_SETTINGS[@]}")
    echo "${MUTATION_INFLUENCE[@]}"
    "${MUTATION_INFLUENCE[@]}"
done

HOURS=$(( SECONDS / 3600 ))
MINUTES=$(( (SECONDS % 3600) / 60 ))
SECS=$(( SECONDS % 60 ))

echo "Script $(basename "$0") finished in ${HOURS}h ${MINUTES}m ${SECS}s"