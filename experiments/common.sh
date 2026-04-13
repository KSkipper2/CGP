#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 13.04.2025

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

case "$(uname -s)" in
    CYGWIN*|MINGW32*|MSYS*|MINGW*) CGP_EXEC="./cgp.exe" ;;
    *) CGP_EXEC="./cgp" ;;
esac