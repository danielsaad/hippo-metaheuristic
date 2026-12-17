#!/bin/bash
# Ring topology on Michalewicz, four optimizers (6 islands each), same settings as runs/f8_cal20261217.
# Migration variants: base = all + bwr + worst; pbwr = probabilistic + bwr + worst;
# pbest = probabilistic + best + worst-if-better.
set -u
R=/Users/mauricioayalarincon/hippo-metaheuristic
OUT=$R/runs/f8_ring20261217
COMMON="-f 8 --ho-iterations 60 --gwo-iterations 156 --woa-iterations 262 --shade-iterations 178
        --reconfiguration stagnated --stg-gen 5 --stg-threshold 1e-7 -q --topology ring
        --ho 6 --gwo 6 --woa 6 --shade 6"
for variant in base pbwr pbest; do
  case $variant in
    base)  MIG="--migration-policy all --selection bwr --replacement worst";;
    pbwr)  MIG="--migration-policy probabilistic --selection bwr --replacement worst";;
    pbest) MIG="--migration-policy probabilistic --selection best --replacement worst-if-better";;
  esac
  for choice in best random; do
    for rep in $(seq 1 30); do
      d=$OUT/${variant}_${choice}_r$rep; mkdir -p "$d"; cd "$d"
      $R/bin/parallel_islands $COMMON $MIG --reconfiguration-choice $choice > run.log 2>&1 || echo "FAILED $d"
    done
  done
done
echo DONE
