#!/bin/bash
VERSIONS=(v6)
SIZES=(64 128 256 1024)
OUT=benchmark_results.csv

echo "version,size,cycles,seconds" > $OUT

for v in "${VERSIONS[@]}"; do
  for s in "${SIZES[@]}"; do
    echo "Benchmarking $v at size $s"
    gcc -mavx2 -mfma -D${v^^} -o bench benchmark.c -lm
    ./bench $s >> $OUT
  done
done
