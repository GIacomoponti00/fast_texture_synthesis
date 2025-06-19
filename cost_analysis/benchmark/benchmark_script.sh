#!/bin/bash
VERSIONS=(v8 v16 v32 v64)
SIZES=(64 128 256 512 1024)
OUT=benchmark_results2.csv

echo "version,size,cycles,seconds" > $OUT

for v in "${VERSIONS[@]}"; do
  for s in "${SIZES[@]}"; do
    echo "Benchmarking $v at size $s"
    gcc -mavx2 -mfma -D${v^^} -O3 benchmark.c -o bench -lm
    ./bench $s >> $OUT
  done
done

