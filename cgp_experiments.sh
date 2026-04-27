#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 11.04.2025

# for dataset in datasets/*.arff; do
#     echo "Running experiments for dataset: $dataset"
#     ./experiments/calibration.sh "$dataset"
#     ./experiments/thresholdModeComparison.sh "$dataset"
#     ./experiments/generationParamInfluence.sh "$dataset"
#     ./experiments/populationVsGeneration.sh "$dataset"
# done

arg=datasets/kc1.arff

for ((run=0; run<4; run++)); do
    # taskset -c 0-15 ./experiments/calibration.sh "$arg" 16 > exp1.log              # 12 min
    # taskset -c 0-15 ./experiments/thresholdModeComparison.sh "$arg" 16 > exp2.log   # 14 min
    # taskset -c 0-15 ./experiments/generationParamInfluence.sh "$arg" 16 > exp3.log  # 48 min
    # taskset -c 0-15 ./experiments/populationVsGeneration.sh "$arg" 16 > exp4.log    # 35 min
    taskset -c 0-15 ./experiments/cgpBitwidth.sh "$arg" 16 > exp5.log               # 4  min
    taskset -c 0-15 ./experiments/graphTopologies.sh "$arg" 16 > exp6.log           # 2  min
done