# BBOB calibration, D = 10, 30 agents, HO fixed at 60 iterations (2026-12-17)

Procedure: `bin/calibration -f bbob:fN -d 10 -a 30 -i 600 -r 11`, two repetitions, mean of the two
corrected counts divided by 10 (raw output: `calibration_raw.txt`). For f19 the two repetitions
differed by 35% for SHADE, so it was re-run three times with `-i 1200` (`calibration_f19_long.txt`);
repetition 1 had an outlier HO time (30.9 ms vs ~20 ms), so repetitions 2 and 3 were averaged and
divided by 20. HO is the slowest optimizer on every function.

| Function | HO | WOA | GWO | SHADE | max diff between reps |
|---|---|---|---|---|---|
| bbob:f15 Rastrigin rotated     | 60 | 194 | 153 | 172 | 11% |
| bbob:f16 Weierstrass           | 60 | 185 | 174 | 157 | 12% |
| bbob:f18 Schaffer F7 ill-cond. | 60 | 203 | 164 | 239 | 6% |
| bbob:f19 Griewank-Rosenbrock   | 60 | 215 | 165 | 152 | 2% (long window) |
| bbob:f23 Katsuura              | 60 | 195 | 177 | 172 | 4% |
| bbob:f24 Lunacek bi-Rastrigin  | 60 | 209 | 172 | 172 | 1% |

## Refinement under parallel load (final counts)

`bin/calibration` times each optimizer alone. To check the balance in the real setting, the runner now
logs each island's run time per generation (debug level). `parallel_check/run_check.sh` runs 24
islands (6 per optimizer), reconfiguration off, 100 generations, 3 repetitions per function;
`parallel_check/analyze.py` reports the median island run time per optimizer (generation 0 excluded).
Counts were corrected once (new = old x HO time / optimizer time) and checked again.

Ratio of each optimizer's island time to HO's (1.00 = balanced):

| Function | initial WOA / GWO / SHADE | refined WOA / GWO / SHADE |
|---|---|---|
| f15 | 1.01 / 0.92 / 0.93 | 0.99 / 0.95 / 0.99 |
| f16 | 1.00 / 1.01 / 0.89 | 1.10 / 1.01 / 1.01 |
| f18 | 1.04 / 0.94 / 1.08 | 1.04 / 0.99 / 1.09 |
| f19 | 0.81 / 0.90 / 0.86 | 0.99 / 0.95 / 1.00 |
| f23 | 1.04 / 0.98 / 0.96 | 0.98 / 1.01 / 1.02 |
| f24 | 0.99 / 1.00 / 0.97 | 1.07 / 0.97 / 1.03 |

Final iteration counts per generation (HO = 60):

| Function | HO | WOA | GWO | SHADE |
|---|---|---|---|---|
| bbob:f15 | 60 | 192 | 166 | 185 |
| bbob:f16 | 60 | 185 | 172 | 176 |
| bbob:f18 | 60 | 196 | 174 | 222 |
| bbob:f19 | 60 | 264 | 183 | 176 |
| bbob:f23 | 60 | 187 | 181 | 180 |
| bbob:f24 | 60 | 212 | 172 | 178 |
