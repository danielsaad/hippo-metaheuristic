#!/bin/bash
# Runs every topology x reconfiguration-choice combination 5 times with four optimizers.
R=/Users/mauricioayalarincon/hippo-metaheuristic
for topo in graph tree; do
  for choice in best worst diversity random; do
    for rep in 1 2 3 4 5; do
      d=$R/runs/f8_4opt_24isl/${topo}_${choice}_r${rep}; mkdir -p $d; cd $d
      $R/bin/parallel_islands -f 8 --ho 6 --gwo 6 --woa 6 --shade 6 \
        --ho-iterations 60 --gwo-iterations 1000 --woa-iterations 2100 --shade-iterations 1250 \
        --topology $topo --reconfiguration stagnated --stg-gen 5 --stg-threshold 1e-7 \
        --reconfiguration-choice $choice > run.log 2>&1 || echo "FAILED $d"
    done
    echo "done $topo $choice"
  done
done
