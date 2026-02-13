#!/bin/bash

PYTHON="$HOME/anaconda3/bin/python3.12"
SCRIPT="progs/ListTransformer.py"

# Check if at least one argument is provided
if [ "$#" -lt 1 ]; then
    echo "Usage: $0 <file1> <file2> ..."
    exit 1
fi

"$PYTHON" "$SCRIPT" "$@"