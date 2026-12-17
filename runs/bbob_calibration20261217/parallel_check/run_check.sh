#!/bin/bash
# Timed parallel check of iteration counts: 24 islands (6 per optimizer), reconfiguration off,
# 100 generations, per-island run time logged at debug level.
# Usage: run_check.sh <counts file: "f woa gwo shade" per line> <output dir>
set -u
B=/Users/mauricioayalarincon/hippo-metaheuristic/bin/parallel_islands
COUNTS=$1
OUT=$2
while read f woa gwo shade; do
  for rep in 1 2 3; do
    d=$OUT/f${f}_r$rep; mkdir -p "$d"; cd "$d"
    start=$(python3 -c 'import time; print(time.time())')
    $B -f bbob:f$f -d 10 --ho 6 --gwo 6 --woa 6 --shade 6 --ho-iterations 60 --woa-iterations $woa \
       --gwo-iterations $gwo --shade-iterations $shade --reconfiguration none --log-level debug \
       | grep "run time" > timing.log
    python3 -c "import time; print(time.time() - $start)" > wall.txt
  done
done < "$COUNTS"
echo DONE
