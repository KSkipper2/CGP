#!/bin/bash

# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 13.04.2025

set -eu

if [ $# -ne 2 ]; then
    echo "Usage: $0 <dataset.arff> <threadCnt>"
    exit 1
fi

DATASET_PATH=$1
THREAD_CNT=$2

if [[ ! -f "$DATASET_PATH" ]]; then
    echo "Error: Dataset '$DATASET_PATH' does not exist."
    exit 1
fi

if ! [[ "$THREAD_CNT" =~ ^[1-9][0-9]*$ ]]; then
    echo "Error: Thread count '$THREAD_CNT' is not a valid number, thread count must be a positive integer."
    exit 1
fi

FILENAME=$(basename -- "$DATASET_PATH")
DATASET_NAME="${FILENAME%.*}"

case "$(uname -s)" in
    CYGWIN*|MINGW32*|MSYS*|MINGW*) CGP_EXEC="./cgp.exe" ;;
    *) CGP_EXEC="./cgp" ;;
esac