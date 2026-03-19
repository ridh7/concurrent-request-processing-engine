#!/bin/bash
# Run benchmark across a matrix of worker/producer configurations.
# Usage: ./scripts/run_matrix.sh (run from project root, after building)

set -e

WORKERS=(1 2 4 8)
PRODUCERS=(2 4 8 16)
REQUESTS=100000
OUTPUT_DIR="benchmarks/matrix"

mkdir -p "$OUTPUT_DIR"

echo "=== Matrix Benchmark ==="
echo "Workers: ${WORKERS[*]}"
echo "Producers: ${PRODUCERS[*]}"
echo "Requests per producer: $REQUESTS"
echo ""

# Summary CSV
SUMMARY="$OUTPUT_DIR/summary.csv"
echo "workers,producers,total_tasks,time_ms,throughput" > "$SUMMARY"

for w in "${WORKERS[@]}"; do
  for p in "${PRODUCERS[@]}"; do
    total=$((p * REQUESTS))
    outfile="$OUTPUT_DIR/w${w}_p${p}.csv"
    echo -n "workers=$w producers=$p ... "

    output=$(build/benchmark --workers "$w" --producers "$p" --requests "$REQUESTS" --output "$outfile" 2>&1)

    # Extract time and throughput from output
    time_ms=$(echo "$output" | grep "tasks in" | sed 's/.*in \([0-9]*\) ms/\1/')
    throughput=$(echo "$output" | grep "Overall throughput" | sed 's/.*: \([0-9]*\) tasks.*/\1/')

    echo "${time_ms}ms, ${throughput} tasks/sec"
    echo "$w,$p,$total,$time_ms,$throughput" >> "$SUMMARY"
  done
done

echo ""
echo "Summary written to $SUMMARY"
echo "Per-run CSVs in $OUTPUT_DIR/"
