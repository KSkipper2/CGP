#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 11.04.2025

for dataset in datasets/*.arff; do
    # echo "Running experiments for dataset: $dataset"

    dn=$(basename "$dataset" .arff)

    for ((run=0; run<4; run++)); do
        ./experiments/areaConstraint.sh             "$dataset" 16 >> logs/areaConstraint_"$dn".log              2>&1
        ./experiments/cgpBitwidth.sh                "$dataset" 16 >> logs/cgpBitwidth_"$dn".log                 2>&1
        ./experiments/encodingModeComparison.sh     "$dataset" 16 >> logs/encodingModeComparison_"$dn".log      2>&1
        ./experiments/fitnessFunctionComparison.sh  "$dataset" 16 >> logs/fitnessFunctionComparison_"$dn".log   2>&1
        ./experiments/generationParamInfluence.sh   "$dataset" 16 >> logs/generationParamInfluence_"$dn".log    2>&1
        ./experiments/mutationParamInfluence.sh     "$dataset" 16 >> logs/mutationParamInfluence_"$dn".log      2>&1
        ./experiments/populationVsGeneration.sh     "$dataset" 16 >> logs/populationVsGeneration_"$dn".log      2>&1
        ./experiments/thresholdModeComparison.sh    "$dataset" 16 >> logs/thresholdModeComparison_"$dn".log     2>&1
    done
done