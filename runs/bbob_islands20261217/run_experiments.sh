#!/bin/bash
# Island experiments on hard BBOB functions (D = 10, instance 1), four optimizers (6 islands each),
# counts refined under parallel load (counts.txt: "f woa gwo shade", HO = 60).
# Factors: topology {graph, tree, ring} x migration {base, pbwr, pbest}; choice rule best;
# stagnated reconfiguration (window 5, threshold 1e-7); 100 generations; 30 repetitions.
#   base  = --migration-policy all --selection bwr --replacement worst
#   pbwr  = --migration-policy probabilistic --selection bwr --replacement worst
#   pbest = --migration-policy probabilistic --selection best --replacement worst-if-better
set -u
R=/Users/mauricioayalarincon/hippo-metaheuristic
OUT=$R/runs/bbob_islands20261217
while read f woa gwo shade; do
  for topo in graph tree ring; do
    for mig in base pbwr pbest; do
      case $mig in
        base)  MIG="--migration-policy all --selection bwr --replacement worst";;
        pbwr)  MIG="--migration-policy probabilistic --selection bwr --replacement worst";;
        pbest) MIG="--migration-policy probabilistic --selection best --replacement worst-if-better";;
      esac
      for rep in $(seq 1 30); do
        d=$OUT/f$f/${topo}_${mig}_r$rep
        [ -s "$d/results.csv" ] && continue
        mkdir -p "$d"; cd "$d"
        $R/bin/parallel_islands -f bbob:f$f -d 10 --instance 1 --ho 6 --gwo 6 --woa 6 --shade 6 \
          --ho-iterations 60 --woa-iterations $woa --gwo-iterations $gwo --shade-iterations $shade \
          --topology $topo $MIG --reconfiguration stagnated --stg-gen 5 --stg-threshold 1e-7 \
          --reconfiguration-choice best -q > run.log 2>&1 || echo "FAILED $d"
      done
    done
  done
  echo "done f$f $(date +%H:%M:%S)"
done < $OUT/counts.txt
echo ALLDONE
