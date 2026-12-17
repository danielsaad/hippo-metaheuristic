# Hippo Metaheuristic

## Cloning

```bash
git clone --recursive git@github.com:danielsaad/hippo-metaheuristic.git
```


## Compilation

To compile the source into its executables, do:

```bash
make
```

This also builds the optimizer timing calibration program (`apps/calibration.cpp`, backed by
`src/calibration/`). Run it with:

```bash
./bin/calibration
```

By default, it benchmarks HO, WOA, GWO, and SHADE on Sphere (`--function 1`) using 30 agents
(`--agents 30`) and 60 base iterations (`--iterations 60`, median of `--runs 5` steady-state runs),
and outputs the load-balanced iteration count for each optimizer scaled relative to the slowest one
along with ready-to-use `--*-iterations` flags for `./bin/parallel_islands`. Use `./bin/calibration --help`
to inspect all options.

## Testing

To build and run the GoogleTest unit test suite (`test/test_benchmark_suites.cpp`, linked against the
vendored GoogleTest under `third_party/googletest/`), run:

```bash
make test
```

This compiles test executables into `build/test/` (cleaned by `make clean`) and verifies benchmark
specification parsing/validation, bounds, cloning, determinism, and known optima (`f(x*) == f*`)
across all 49 classical functions, CEC 2017 (`F1`–`F30`), CEC 2022 (`F1`–`F12`), and BBOB/COCO
(`f1`–`f24`). Individual test binaries also accept standard GoogleTest flags (for example,
`./build/test/test_benchmark_suites --gtest_filter=Bbob*`).

## Execution

### Parallel islands

Build the executables first:

```bash
make
```

Run the parallel-islands application with defaults:

```bash
./bin/parallel_islands
```

The default run uses Sphere (function 1), 30 agents per island, 100 generations, migration and
reconfiguration every 10 generations, one island for each optimizer, and 60 optimizer iterations
for each type. Since this runs an
optimization, it may take a while. Use `--help` to see the command-line options.

For example, to run Rastrigin with four GWO islands, two HO islands, and one WOA island:

```bash
./bin/parallel_islands --function 3 --gwo-agents 40 --ho-agents 30 --woa-agents 20 --generations 50 \
  --migration-rate 5 --reconfiguration-rate 15 --gwo 4 --ho 2 --woa 1 \
  --gwo-iterations 100 --ho-iterations 80 --woa-iterations 120
```

Each option is described below. Function and optimizer counts are numeric; policy values are
case-sensitive strings.

| Option | Default | Description |
|---|---:|---|
| `--function`, `-f` | `1` | Benchmark function spec: `1`–`49` or `classic:<1-49>`, `cec2017:f<1-30>`, `cec2022:f<1-12>`, or `bbob:f<1-24>`. See the benchmark suites section below. |
| `--dimension`, `-d` | `10` (suites) | Problem dimension for CEC 2017, CEC 2022, and BBOB (default `10`). Classic functions have fixed dimensions. |
| `--instance` | `1` | Deterministic problem instance ID (`>= 1`) for BBOB/COCO functions. |
| `--cec-data-dir` | `""` | Optional override path to CEC `input_data/` (defaults to vendored `third_party/cec2017/input_data` and `third_party/cec2022/input_data`). |
| `--generations`, `-g` | `100` | Number of parallel-island generations to run. |
| `--migration-rate` | `10` | Migration interval in generations. For example, `10` migrates at generations 10, 20, and so on. |
| `--reconfiguration-rate` | `10` | Reconfiguration interval in generations. Reconfiguration is attempted at each interval when the selected policy allows it. |
| `--gwo` | `1` | Number of islands initialized with Grey Wolf Optimizer (GWO). |
| `--ho` | `1` | Number of islands initialized with Hippo Optimizer (HO). |
| `--shade` | `0` | Number of islands initialized with Success-History based Adaptive Differential Evolution (SHADE). |
| `--woa` | `1` | Number of islands initialized with Whale Optimization Algorithm (WOA). |
| `--shade-agents` | `30` | Number of candidate solutions (agents) in each SHADE island. Must be at least 4. |
| `--gwo-agents` | `30` | Number of candidate solutions (agents) in each GWO island. |
| `--ho-agents` | `30` | Number of candidate solutions (agents) in each HO island. |
| `--woa-agents` | `30` | Number of candidate solutions (agents) in each WOA island. |
| `--shade-iterations` | `60` | Maximum optimizer iterations (DE generations) for each SHADE island. |
| `--gwo-iterations` | `60` | Maximum optimizer iterations for each GWO island. |
| `--ho-iterations` | `60` | Maximum optimizer iterations for each HO island. |
| `--woa-iterations` | `60` | Maximum optimizer iterations for each WOA island. |
| `--topology` | `graph` | Island connections: `graph` connects every island to every other island; `tree` connects islands in a binary-tree arrangement; `ring` connects each island to its two neighbors on a ring (islands are placed in shuffled order); `k-partite` connects two islands if and only if they run different optimizers (and dynamically updates after reconfiguration). |
| `--migration-policy` | `all` | Island migration eligibility policy: `all` allows migration between any pair of neighboring islands; `different-optimizer` allows migration only between neighboring islands running different optimizer types; `probabilistic` uses each directed edge with a probability computed from fitness gain, receiver stagnation and spatial distance (see [Probabilistic migration](#probabilistic-migration)). |
| `--p-max` | `0.6` | Upper bound $P_{\max} \in (0, 1]$ of the `probabilistic` migration policy. Ignored by the other policies. |
| `--selection` | `bwr` | Migrant selection policy. `bwr` selects the best, worst, and one random candidate from the pool of all permitted senders; `best` sends the best individual of every permitted sender (one migrant per active edge). |
| `--replacement` | `worst` | Island replacement policy. `worst` replaces the receiving island's worst candidates with migrants; `worst-if-better` pairs migrants (best first) with the worst residents (worst first) and replaces a resident only when the migrant is strictly better. |
| `--reconfiguration` | `stagnated` | Reconfiguration policy: `stagnated` changes an island's optimizer when it stagnates; `none` disables optimizer reconfiguration. |
| `--stg-gen` | `5` | Stagnation window for the `stagnated` policy: number of most recent generations inspected. Must be at least 2. |
| `--stg-threshold` | `1e-6` | Stagnation threshold for the `stagnated` policy: an island is stagnated when its best fitness improved by less than this value over the last `--stg-gen` generations. Must be non-negative. |
| `--reconfiguration-choice` | `best` | Chooses the optimizer to use for reconfiguration. `best` takes it from the island with the best fitness; `diversity` takes it from the island whose population is most spread out, measured as the mean Euclidean distance of its agents from the population centroid; `worst` takes it from the island with the worst fitness; `random` applies `best`, `worst`, or `diversity`, chosen with equal probability at each reconfiguration. |
| `--log-level` | `info` | Logging verbosity: `off`, `error`, `warn`, `info`, or `debug`. |
| `--quiet`, `-q` | `false` | Shorthand for `--log-level off` (suppresses all progress logging to `stdout`). |

At least one optimizer island is required. For each optimizer type with a nonzero island count,
its agent count must be positive, and SHADE needs at least 4 agents. `--generations` and all four
optimizer iteration values must also be positive. Agent counts set the population size in each island of the corresponding type.
`--generations` controls how many times the island runner advances the islands; each
`--*-iterations` option sets the maximum-iteration value used to create islands of that optimizer
type.

#### Probabilistic migration

`--migration-policy probabilistic` implements the policy proposed by Carlos Eduardo da Silva Santos
in the technical report *Probabilistic Migration Policy Based on Centroid Diversity and Fitness
Differential for Heterogeneous Island Models* (with a Python prototype). At every migration step, each directed edge $i \to j$ of the topology is used
independently with probability

$$P(i \to j) = P_{\max}\,\bigl(w_1(\tau)\,\Delta F_{i\to j} + w_2\,\mathrm{Stag}_j + w_3(\tau)\,\mathrm{Dist}_{i,j}\bigr),$$

where $L_{\max} = \lVert ub - lb \rVert$, and

- $\Delta F_{i\to j} = \max\bigl(0, (f^*_j - f^*_i)/(|f^*_j| + |f^*_i| + 10^{-12})\bigr)$ is the relative
  gain of the sender's best over the receiver's best;
- $\mathrm{Stag}_j = 1 - \min(1, D_j / D_0)$, with $D_j$ the mean distance of island $j$'s agents to
  their centroid divided by $L_{\max}$;
- $\mathrm{Dist}_{i,j} = \lVert x^*_i - c_j \rVert / L_{\max}$ is the distance from the sender's best to the
  receiver's centroid;
- $w_1 = 0.20 + 0.50\tau$, $w_2 = 0.30$, $w_3 = 0.50 - 0.50\tau$.

Two adaptations to this code base: the progress $\tau$ is `generation / --generations` rather than a
ratio of function evaluations, and $D_0 = 1/\sqrt{12}$, the expected normalized diversity of a
uniformly initialized population, because islands initialize inside their first generation. The
report pairs this policy with sending each sender's best individual and elitist replacement, which
corresponds to `--selection best --replacement worst-if-better`; the policy also works with the
other selection and replacement options. Example:

```sh
./bin/parallel_islands -f 8 --ho 6 --gwo 6 --woa 6 --shade 6 --migration-policy probabilistic \
  --p-max 0.6 --selection best --replacement worst-if-better
```

### Benchmark functions

The `--function` / `-f` option (and positional `<function_spec>` in `./bin/benchmark`) selects the
objective function to minimize. Four benchmark suites are supported:

| Suite | Spec format | Functions | Search bounds | Dimensions | Notes |
|---|---|---|---|---|---|
| Classical | `<1-49>` or `classic:<1-49>` | 49 | Function-specific | Fixed per function | Backward-compatible numeric IDs `1`–`49` |
| CEC 2017 | `cec2017:f<1-30>` (or `cec2017:<1-30>`) | 30 | `[-100, 100]^D` | `10, 30, 50, 100` (`2` for F1–F10, F21–F28; `20` for F1–F10, F20–F28) | Uses vendored `third_party/cec2017/input_data/`. F2 is included with a runtime deprecation warning (officially excluded due to instability). $f_i^* = 100 \cdot i$. |
| CEC 2022 | `cec2022:f<1-12>` (or `cec2022:<1-12>`) | 12 | `[-100, 100]^D` | `10, 20` (`2` for non-hybrid F1–F5, F9–F12) | Uses vendored `third_party/cec2022/input_data/`. $f^* \in \{300, 400, 600, 800, 900, 1800, 2000, 2200, 2300, 2400, 2600, 2700\}$. |
| BBOB / COCO | `bbob:f<1-24>` (or `bbob:<1-24>`) | 24 | `[-5, 5]^D` | Any $D \ge 2$ (standard: `2, 3, 5, 10, 20, 40`) | Native C++ port matching official COCO deterministic instances (`--instance >= 1`). |

Use `--dimension` / `-d` (default `10` for CEC 2017, CEC 2022, and BBOB) and `--instance` (default
`1`, BBOB only) to configure suite instances across `parallel_islands`, `benchmark`, and `calibration`.

#### Classical functions (`1`–`49`)

Each classical function has a fixed dimension and search bounds in the implementation; the
`--gwo-agents`, `--ho-agents`, `--woa-agents`, and `--shade-agents` options set population size,
not the function dimension.

| Number | Function | Dimensions and search bounds | Description |
|---:|---|---|---|
| 1 | Sphere | 30; each coordinate in `[-100, 100]` | Sum of squared coordinates. Smooth, convex, and minimized at the origin with value 0. |
| 2 | Rosenbrock | 5; each coordinate in `[-30, 30]` | A narrow curved valley formed by adjacent-coordinate terms. Its minimum is at `(1, 1, 1, 1, 1)`, with value 0. |
| 3 | Rastrigin | 30; each coordinate in `[-5.12, 5.12]` | A quadratic bowl with many cosine-generated local minima. The global minimum is at the origin with value 0. |
| 4 | Goldstein–Price | 2; each coordinate in `[-2, 2]` | A multimodal two-variable test function. Its global minimum is at `(0, -1)`, with value 3. |
| 5 | Schwefel | 30; each coordinate in `[-500, 500]` | A highly multimodal function with a broad search range. In this implementation it is the standard shifted form, whose global minimum is 0 near coordinates `420.9687`. |
| 6 | Schwefel 2.22 | 30; each coordinate in `[-100, 100]` | Combines the sum of absolute coordinate values and their product; this implementation rounds coordinates to the nearest integer before squaring and summing. Minimum: origin, value 0. |
| 7 | Eason | 2; each coordinate in `[-100, 100]` | A negative cosine product with an exponential well centered at `(π, π)`. Minimum: value `-1` at `(π, π)`. |
| 8 | Michalewicz | 10; each coordinate in `[0, π]` | A rugged multimodal function with sharp valleys; its formula uses exponent `m = 10`. The objective is negative, and the global minimum depends on dimension. |
| 9 | Hyper-Ellipsoid | 30; each coordinate in `[-5.12, 5.12]` | Weighted sum of squared coordinates, with larger weights on later coordinates. Minimum: origin, value 0. |
| 10 | Rotated Hyper-Ellipsoid | 30; each coordinate in `[-65.536, 65.536]` | Sum of cumulative squared-coordinate terms, creating coupled variables. Minimum: origin, value 0. |
| 11 | Ackley | 30; each coordinate in `[-32.768, 32.768]` | Combines an exponential distance term with a cosine term to create a nearly flat outer region and many local optima. Minimum: origin, value 0. |
| 12 | Griewank | 30; each coordinate in `[-600, 600]` | Combines a sum of squares with a product of cosine terms, producing many regularly spaced local minima. Minimum: origin, value 0. |
| 13 | Branin | 2; `x` in `[-5, 10]`, `y` in `[0, 15]` | A two-variable multimodal function with three global minima, each approximately `0.398`. |
| 14 | Six-Hump Camel | 2; `x` in `[-3, 3]`, `y` in `[-2, 2]` | A two-variable multimodal function with two global minima, each approximately `-1.032`. |
| 15 | Bukin N. 6 | 2; `x` in `[-15, -5]`, `y` in `[-3, 3]` | Narrow curved valley; minimum 0 at `(-10, 1)`. |
| 16 | Cross-in-Tray | 2; each coordinate in `[-10, 10]` | Multimodal function with four global minima, approximately `-2.0626`. |
| 17 | Drop-Wave | 2; each coordinate in `[-5.12, 5.12]` | Oscillatory function with minimum `-1` at the origin. |
| 18 | Eggholder | 2; each coordinate in `[-512, 512]` | Highly multimodal function with a global minimum near `-959.6407`. |
| 19 | Gramacy & Lee (2012) | 1; `x` in `[0.5, 2.5]` | One-dimensional multimodal test function. |
| 20 | Holder Table | 2; each coordinate in `[-10, 10]` | Four global minima, approximately `-19.2085`. |
| 21 | Langermann | 2; each coordinate in `[0, 10]` | Multimodal function with five weighted centers. |
| 22 | Levy | 30; each coordinate in `[-10, 10]` | Multimodal function with global minimum 0 at the all-ones vector. |
| 23 | Levy N. 13 | 2; each coordinate in `[-10, 10]` | Multimodal function with global minimum 0 at `(1, 1)`. |
| 24 | Schaeffer N. 2 | 2; each coordinate in `[-100, 100]` | Multimodal radial function with minimum 0. |
| 25 | Schaeffer N. 4 | 2; each coordinate in `[-100, 100]` | Multimodal radial function with minimum 0. |
| 26 | Shubert | 2; each coordinate in `[-10, 10]` | Highly multimodal product function. |
| 27 | Bohachevsky | 2; each coordinate in `[-100, 100]` | Smooth multimodal surface with minimum 0 at the origin. |
| 28 | Perm 0,d,beta | 4; each coordinate in `[-4, 4]` | Permutation-invariant polynomial benchmark, using `beta = 10`. |
| 29 | Sum of Different Powers | 30; each coordinate in `[-1, 1]` | Sum of increasing absolute powers; minimum 0 at the origin. |
| 30 | Sum Squares | 30; each coordinate in `[-10, 10]` | Weighted sum of squares; minimum 0 at the origin. |
| 31 | Trid | 6; each coordinate in `[-36, 36]` | Nonseparable polynomial function with dimension-dependent minimum. |
| 32 | Booth | 2; each coordinate in `[-10, 10]` | Quadratic function with minimum 0 at `(1, 3)`. |
| 33 | Matyas | 2; each coordinate in `[-10, 10]` | Quadratic function with minimum 0 at the origin. |
| 34 | McCormick | 2; `x` in `[-1.5, 4]`, `y` in `[-3, 4]` | Multimodal function with minimum near `-1.9133`. |
| 35 | Power Sum | 4; each coordinate in `[0, 4]` | Polynomial moment matching function with constants `(8, 18, 44, 114)`. |
| 36 | Zakharov | 30; each coordinate in `[-5, 10]` | Unimodal nonseparable function with minimum 0 at the origin. |
| 37 | Three-Hump Camel | 2; each coordinate in `[-5, 5]` | Polynomial function with minimum 0 at the origin. |
| 38 | Dixon-Price | 30; each coordinate in `[-10, 10]` | Nonseparable function with a dimension-dependent global minimizer. |
| 39 | De Jong N. 5 | 2; each coordinate in `[-65.536, 65.536]` | Multimodal Foxholes function. |
| 40 | Beale | 2; each coordinate in `[-4.5, 4.5]` | Function with minimum 0 at `(3, 0.5)`. |
| 41 | Colville | 4; each coordinate in `[-10, 10]` | Four-dimensional nonseparable function with minimum 0 at `(1, 1, 1, 1)`. |
| 42 | Forrester et al. (2008) | 1; `x` in `[0, 1]` | One-dimensional surrogate modeling test function. |
| 43 | Hartmann 3-D | 3; each coordinate in `[0, 1]` | Multimodal function with standard Hartmann coefficients. |
| 44 | Hartmann 4-D | 4; each coordinate in `[0, 1]` | Multimodal function with standard Hartmann coefficients. |
| 45 | Hartmann 6-D | 6; each coordinate in `[0, 1]` | Multimodal function with standard Hartmann coefficients. |
| 46 | Perm d,beta | 4; each coordinate in `[-4, 4]` | Permutation-invariant polynomial benchmark, using `beta = 10`. |
| 47 | Shekel | 4; each coordinate in `[0, 10]` | Multimodal function with ten weighted centers. |
| 48 | Powell | 4; each coordinate in `[-4, 5]` | Nonseparable quartic function with minimum 0 at the origin. |
| 49 | Styblinski-Tang | 30; each coordinate in `[-5, 5]` | Separable multimodal function with a negative global minimum. |

### Single-optimizer benchmark

The standalone benchmark application is also available:

```bash
./bin/benchmark <optimizer_type> <function_spec> <n_agents> <max_iterations> [-d <dim>] [--instance <id>] [--cec-data-dir <path>]
```

Optimizer types are `1` for HO, `2` for WOA, `3` for GWO, and `4` for SHADE. Examples:

```bash
./bin/benchmark 4 3 30 100
./bin/benchmark 4 cec2017:f5 30 200 -d 30
./bin/benchmark 4 cec2022:f1 30 200 -d 20
./bin/benchmark 4 bbob:f15 30 200 -d 10 --instance 3
```

## Experiments

The following functions were tested:
| Function                         | Optimal | Best Minima   | Solution                                                                                                                                                                                                                                                                                                                                                                                                               |
|----------------------------------|---------|---------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| Sphere Function                  |✅         | 0             | (0,0,0,0,0,0,-0,0,0,-0,0,0,0,0,0,0,0,0,0,0,0,0,0,-0,-0,-0,0,0,0,-0)                                                                                                                                                                                                                                                                                                                                                    |
| Rosenbrock Function              |✅         | 0.219         | (0.960851,0.901244,0.812426,0.66611,0.434319)                                                                                                                                                                                                                                                                                                                                                                          |
| Rastrigin Function               |✅         | 0             | (0,-0,-0,0,0,-0,0,0,-0,0,-0,0,-0,0,-0,-0,0,0,-0,-0,-0,0,0,-0,0,0,0,0,-0,0)                                                                                                                                                                                                                                                                                                                                             |
| Goldstein-Price Function         |✅         | 3             | (5.87454e-06,-1)                                                                                                                                                                                                                                                                                                                                                                                                       |
| Schwefel Function                |❌ (does not converge)         | -8.74622E+244 | (-2.81614e+228,-2.4708e+221,3.83191e+210,5.62555e+229,2.85279e+242,2.41675e+232,-2.62003e+230,-2.47156e+245,1.11419e+214,-4.78965e+228,2.39734e+218,1.24641e+242,2.78008e+210,-9.31727e+215,1.72572e+196,2.80313e+237,-1.66616e+224,-2.87912e+237,-1.39116e+235,-4.7085e+216,-3.58266e+231,-1.10607e+221,-1.43632e+218,5.04397e+216,-7.40358e+216,-3.7996e+221,-1.21677e+218,3.70466e+221,-1.02694e+232,-1.69978e+202) |
| Schwefel's Problem 2.22 Function |✅         | 0             | (0,0,0,-0,0,-0,0,0,0,0,0,0,-0,-0,0,0,0,0,0,-0,0,0,-0,0,0,0,0,0,0,0)                                                                                                                                                                                                                                                                                                                                                    |
| Eason's Function                 |✅         | -1            | (3.14188,3.1416)                                                                                                                                                                                                                                                                                                                                                                                                       |
| Michalewicz Function             |❌ (d=10)         | -6.47         | (2.03214,1.99323,1.28921,1.58296,1.7275,1.57643,2.51778,2.07823,0.739648,1.85955)                                                                                                                                                                                                                                                                                                                                      |
| Hyper-Ellipsoid Function         |✅         | 0             | (0,0,-0,0,0,-0,0,0,-0,0,-0,0,0,-0,0,0,0,0,0,0,-0,0,0,0,0,0,0,0,0,0)                                                                                                                                                                                                                                                                                                                                                    |
| Rotated Hyper-Ellipsoid Function |✅         | 0             | (0,0,-0,0,-0,0,0,0,0,-0,0,-0,0,0,0,0,-0,0,-0,0,0,0,0,-0,0,-0,-0,0,0,0)                                                                                                                                                                                                                                                                                                                                                 |
| Ackley Function                  |✅         | 0             | (0,0,0,0,0,0,-0,0,0,-0,0,0,-0,0,0,0,0,0,0,0,0,0,0,-0,0,0,0,0,-0,0)                                                                                                                                                                                                                                                                                                                                                     |
| Griewank Function                |✅         | 0             | (0,0,0,0,-0,-0,-0,0,-0,0,-0,0,-0,0,0,0,-0,-0,0,0,-0,-0,-0,0,-0,-0,0,-0,0,0)                                                                                                                                                                                                                                                                                                                                            |
| Branin Function                  |✅         | 0.398         | (9.42482,2.47501)                                                                                                                                                                                                                                                                                                                                                                                                      |
## Summary

Michalewicz: Works for `d=2` and `d=5`. For `d=10` it does not find the optimum solution.
Schwefel: does not converge.
