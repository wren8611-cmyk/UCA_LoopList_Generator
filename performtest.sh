#!/bin/bash

# Number of repetitions per thread count
NREP=20

# Thread counts to test
THREADS_LIST=(16 20 24 28 32 36 40)

echo "Benchmarking ./run"
echo "Repetitions per case: $NREP"
echo ""

for t in "${THREADS_LIST[@]}"; do
  echo "=============================="
  echo "Threads: $t"

  total=0

  for ((i=1; i<=NREP; i++)); do
    # Run and capture output
    out=$(OMP_NUM_THREADS=$t ./run)

    # Extract time (assumes your print format)
    time=$(echo "$out" | grep "Elapsed time" | awk '{print $4}')

    echo "Run $i: $time sec"

    # Accumulate
    total=$(echo "$total + $time" | bc -l)
  done

  # Compute average
  avg=$(echo "$total / $NREP" | bc -l)

  echo "Average: $avg sec"
  echo ""
done

echo "Done."