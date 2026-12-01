#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export OMP_PROC_BIND=close
export OMP_PLACES=cores
REPEATS=${REPEATS:-5}
THREADS=${THREADS:-4}
BS=${BS:-32}
N_FIXED=${N_FIXED:-1024}
OUT=${OUT:-results.csv}
make
# Validate all methods, including non-divisible dimensions.
for m in 0 1 2 3; do ./matmul 65 16 "$THREADS" "$m" 1 1 >/dev/null; done
printf 'experiment,method,N,BS,threads,repeats,time,min_time,gflops,error,checksum\n' > "$OUT"
run() {
    local exp=$1; shift
    local line
    line=$(./matmul "$@" "$REPEATS" 0)
    printf '%s,%s\n' "$exp" "$line" | tee -a "$OUT"
}
for n in ${SIZES:-256 512 1024 2048}; do
    for m in 0 1 2 3; do run size "$n" "$BS" "$THREADS" "$m"; done
done
for p in ${THREAD_LIST:-1 2 4}; do
    for m in 1 3; do run threads "$N_FIXED" "$BS" "$p" "$m"; done
done
for bs in 8 16 32 64 128 256; do
    for m in 2 3; do run blocks "$N_FIXED" "$bs" "$THREADS" "$m"; done
done
