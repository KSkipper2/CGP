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

nohup nice taskset -c 0-9 ./experiments/calibration.sh "$arg" 10 > exp1.log &
nohup nice taskset -c 10-19 ./experiments/thresholdModeComparison.sh "$arg" 10 > exp2.log &
nohup nice taskset -c 20-29 ./experiments/generationParamInfluence.sh "$arg" 10 > exp3.log &
nohup nice taskset -c 30-39 ./experiments/populationVsGeneration.sh "$arg" 10 > exp4.log &