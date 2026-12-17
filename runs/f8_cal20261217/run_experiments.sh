#!/bin/bash
# Michalewicz island experiments with the 2026-12-17 calibration (bin/calibration, HO fixed at 60):
# HO 60, GWO 156, WOA 262, SHADE 178 iterations per generation; 24 islands of 30 agents;
# stagnation window 5, threshold 1e-7; 100 generations; migration and reconfiguration every 10.
# Two designs x two topologies x four choice rules x 30 repetitions.
set -u
R=/Users/mauricioayalarincon/hippo-metaheuristic
OUT=$R/runs/f8_cal20261217
COMMON="-f 8 --ho-iterations 60 --gwo-iterations 156 --woa-iterations 262 --shade-iterations 178
        --reconfiguration stagnated --stg-gen 5 --stg-threshold 1e-7 -q"
for design in 3opt 4opt; do
  if [ $design = 3opt ]; then ISL="--ho 8 --gwo 8 --woa 8"; else ISL="--ho 6 --gwo 6 --woa 6 --shade 6"; fi
  for topo in graph tree; do
    for choice in best worst diversity random; do
      for rep in $(seq 1 30); do
        d=$OUT/$design/${topo}_${choice}_r$rep; mkdir -p "$d"; cd "$d"
        $R/bin/parallel_islands $COMMON $ISL --topology $topo --reconfiguration-choice $choice \
          > run.log 2>&1 || echo "FAILED $d"
      done
    done
  done
done
