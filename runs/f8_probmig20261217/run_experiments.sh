#!/bin/bash
# Probabilistic migration on Michalewicz, same settings as runs/f8_cal20261217 (the baseline:
# --migration-policy all --selection bwr --replacement worst).
# Variants: pbwr = probabilistic + bwr + worst; pbest = probabilistic + best + worst-if-better (P_max 0.6).
set -u
R=/Users/mauricioayalarincon/hippo-metaheuristic
OUT=$R/runs/f8_probmig20261217
COMMON="-f 8 --ho-iterations 60 --gwo-iterations 156 --woa-iterations 262 --shade-iterations 178
        --reconfiguration stagnated --stg-gen 5 --stg-threshold 1e-7 -q --migration-policy probabilistic"
for design in 3opt 4opt; do
  if [ $design = 3opt ]; then ISL="--ho 8 --gwo 8 --woa 8"; else ISL="--ho 6 --gwo 6 --woa 6 --shade 6"; fi
  for variant in pbwr pbest; do
    if [ $variant = pbwr ]; then MIG="--selection bwr --replacement worst"; else MIG="--selection best --replacement worst-if-better"; fi
    for topo in graph tree; do
      for choice in best random; do
        for rep in $(seq 1 30); do
          d=$OUT/$design/${variant}_${topo}_${choice}_r$rep; mkdir -p "$d"; cd "$d"
          $R/bin/parallel_islands $COMMON $MIG $ISL --topology $topo --reconfiguration-choice $choice \
            > run.log 2>&1 || echo "FAILED $d"
        done
      done
    done
  done
done
echo DONE
