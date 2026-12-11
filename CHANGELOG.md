# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.3.0] - 2026-12-10

### Added
- **Benchmark specification parser & factory (`src/benchmark/benchmark_spec.*`, `src/benchmark/benchmark_function_factory.*`):** Added `BenchmarkSuite`, `BenchmarkSpec`, `parse_benchmark_spec()`, `format_benchmark_spec()`, and `BenchmarkFunctionFactory::create(const BenchmarkSpec &)` supporting `classic:<1-49>` (plus backward-compatible numeric `1`–`49`), `cec2017:f<1-30>`, `cec2022:f<1-12>`, and `bbob:f<1-24>` (with `coco:` alias), along with per-suite dimension and instance validation.
- **CEC 2017 & CEC 2022 benchmark suites (`src/benchmark/cec/*`, `third_party/cec2017/`, `third_party/cec2022/`):** Implemented all 30 CEC 2017 functions (F1–F30, with a runtime deprecation warning for F2) and all 12 CEC 2022 functions (F1–F12) covering basic, hybrid, and composition functions, thread-safe cached data loading (`load_cec_transform_data`), and vendored `input_data/` files.
- **BBOB / COCO noiseless benchmark suite (`src/benchmark/bbob/*`):** Added native C++23 implementations of all 24 BBOB/COCO noiseless functions (f1–f24) with deterministic COCO RNG, rotation, shift, and conditioning transforms for arbitrary dimensions $D \ge 2$ and instances $\ge 1$.
- **Known optimum metadata across all suites (`src/benchmark/benchmark_functions.*`, `src/benchmark/cec/*`, `src/benchmark/bbob/*`):** Added `optimum_value()` and `optimum_position()` to `BenchmarkFunctionBase` and populated exact known optimum values and positions for all 49 classical functions as well as CEC 2017, CEC 2022, and BBOB.
- **Island migration eligibility policy (`src/parallel-islands/island_migration_*`, `src/parallel-islands/parallel_island_manager.*`, `src/parallel-islands/parallel_island_runner.cpp`, `apps/parallel_islands.cpp`, `readme.md`):** Added `IslandMigrationPolicyInterface`, `IslandMigrationAllowAll`, and `IslandMigrationDifferentOptimizer`, integrated into `ParallelIslandRunner` and exposed via `--migration-policy <all|different-optimizer>` (default `all`).
- **GoogleTest unit test suite & `make test` target (`test/test_benchmark_suites.cpp`, `test/test_island_migration_policy.cpp`, `Makefile`, `readme.md`):** Added GoogleTest-based verification (using vendored `third_party/googletest/`) covering benchmark spec parsing, bounds, determinism, `clone()` parity, `evaluate(x*) == f*` across all four benchmark suites, and `IslandMigrationPolicy` behavior, wired into `make test`.

### Changed
- **Unified benchmark CLI options (`apps/benchmark.cpp`, `apps/calibration.cpp`, `apps/parallel_islands.cpp`, `src/calibration/optimizer_calibrator.*`, `readme.md`):** Migrated `apps/benchmark.cpp` to `argparse`, added `--dimension` / `-d`, `--instance`, and `--cec-data-dir` across all three CLI applications, updated `OptimizerCalibrator` to accept `BenchmarkSpec` and clone a single prototype problem, and reported known optimum and error in `./bin/benchmark`.

### Removed
- **Legacy scratch test files (`test/test_random.cpp`, `test/test_woa.cpp`):** Removed outdated non-GoogleTest test sources replaced by the GoogleTest suite.

### Fixed
- **CEC `D=2` composition rotation loading (`src/benchmark/cec/cec_data_loader.cpp`):** Loaded the exact component count required by each composition function (3–6) instead of assuming 10 matrices, preventing EOF errors on `D=2` composition files containing 8 matrices.
- **CEC 2017 F9 (Levy) optimum position (`src/benchmark/cec/cec2017_function.cpp`):** Solved $M \cdot \Delta x = \mathbf{1}$ directly instead of assuming orthogonality ($M^{-1} = M^T$) for the conditioned `M_9` matrix.

## [1.2.0] - 2026-12-05

### Added
- **Dynamic K-partite island topology (`src/parallel-islands/topology_complete_k_partite_graph.*`, `apps/parallel_islands.cpp`, `readme.md`):** Added `TopologyCompleteKPartiteGraph` (`--topology k-partite`), connecting two islands if and only if they run different optimizers and rebuilding edges dynamically whenever reconfiguration changes an island's optimizer.
- **Reconfiguration topology hook (`src/parallel-islands/topology_policy_interface.hpp`, `src/parallel-islands/parallel_island_manager.*`, `src/parallel-islands/parallel_island_runner.cpp`):** Added `TopologyPolicyInterface::on_reconfiguration(islands)` (default no-op returning `false` for static topologies like `graph` and `tree`, overridden by dynamic topologies).

### Changed
- **Zero-copy neighbor lookup (`src/parallel-islands/topology_policy_interface.*`, `src/parallel-islands/parallel_island_manager.*`):** `get_neighbors()` now returns `const vector<size_t> &` instead of copying the adjacency list.

### Fixed
- **Dangling topology reference (`src/parallel-islands/topology_policy_interface.*`):** Removed the `islands_` reference member (which referenced a moved-from vector after `ParallelIslandRunner` construction) and passed `const vector<HomogeneousIsland> &` explicitly to `configure_topology()` and `on_reconfiguration()`.

## [1.1.0] - 2026-12-05

### Added
- **Lightweight level-based logging (`src/core/logging.hpp`):** C++23 header-only logger with `off`, `error`, `warn`, `info`, and `debug` levels, thread-safe output, `[ERROR]`/`[WARN]`/`[INFO]`/`[DEBUG]` prefixes, and `ScopedLevel` / `ScopedQuiet` RAII guards.
- **CLI logging options (`apps/parallel_islands.cpp`, `readme.md`):** Added `--log-level <off|error|warn|info|debug>` (default `info`) and `--quiet` / `-q` (shorthand for `--log-level off`).
- **Zero-copy population views & in-place replacement (`src/core/optimizer.hpp`):** Added `PopulationView`, `OptimizerInterface::get_population_view()`, `OptimizerInterface::replace_individuals()`, and `const` reference getters `best_solution()` / `best_fitness()` on `OptimizerBase`.
- **Pool-aware migration selection (`src/parallel-islands/selection_policy_interface.hpp`):** Added `PopulationPoolRef` and `SelectionPolicyInterface::apply_pools()` with a default merging fallback so any selection policy works automatically while allowing zero-merge overrides.

### Changed
- **Compiler release flags (`Makefile`):** Upgraded build flags from `-O2` to `-O3 -march=native -flto -fno-math-errno` for auto-vectorization and cross-TU inlining while preserving IEEE `NaN` semantics.
- **Direct virtual objective evaluation (`src/core/problem.*`, `src/benchmark/benchmark_functions.*`):** Removed `ProblemBase::f_` and `set_f()`; made `evaluate(std::span<const double>) const` and `clone() const` pure virtual, inlined `lowerbound()` / `upperbound()`, and converted all 49 benchmark functions to direct virtual overrides.
- **Fast 64-bit PRNG (`src/random/random_gen.hpp`):** Replaced `std::mt19937` (2.5 KB state) with 32-byte `xoshiro256**` seeded via `splitmix64` (preserving `UniformRandomBitGenerator` compatibility) and added inline `uniform01()`, `uniform()`, Lemire's unbiased `uniform_index()`, `uniform_int()`, and `partial_shuffle()`.

### Performance
- **Benchmark functions (`src/benchmark/benchmark_functions.cpp`):**
  - Replaced integer-exponent `std::pow()` calls with `constexpr` multiplication helpers (`sq`, `pow4`, `pow6`, `pow_int`) and 5-multiplication squaring for `MichalewiczFunction`.
  - Reduced `RotatedHyperEllipsoidFunction` from $O(d^2)$ to $O(d)$ via a cumulative inner sum and moved Hartmann tables to shared `constexpr` constants.
- **Hippo Optimizer (`src/ho/hippo_optimizer.*`, `src/ho/hippo_math.*`):**
  - Eliminated per-iteration 2D matrix and vector allocations across `initialize()`, `explore()`, `defend()`, and `escape()` using reusable 1D scratch buffers and `std::swap`.
  - Generated `alfa` lazily for only the active branch/index, replaced `ip1` vector with scalars, used partial Fisher-Yates for random group selection, swapped group-mean loops to cache-friendly `(hippo outer, dimension inner)` order, and hoisted loop-invariant constants and trigonometric terms.
  - Precomputed Levy `sigma_u` once in `configure()` and added allocation-free `levy_step()` (using `std::cbrt(v * v)` for $\beta = 1.5$).
  - Removed the `std::function` `fitness_function` wrapper and dead code.
- **Grey Wolf Optimizer (`src/gwo/gwo.hpp`):** Switched hot uniform draws to `uniform01()`, fused clamping into position updates, skipped redundant clamping/re-evaluation on `run(false)`, and deferred leader copies to at most once per iteration via pointer tracking.
- **Whale Optimization Algorithm (`src/woa/woa.cpp`):** Hoisted `p < 0.5` / `|A| >= 1` branches and spiral transcendentals (`exp(b*l) * cos(2*pi*l)`) out of the dimension loop, fused clamping, skipped redundant re-evaluation on `run(false)`, and deferred `leader_pos_` copies.
- **SHADE (`src/shade/shade.*`):** Reused all per-generation scratch buffers (`ranking_`, `trials_`, `crossover_rates_`, `scale_factors_`, `successful_cr_`, `successful_f_`, `improvements_`) with `std::swap`, pre-reserved `archive_`, and replaced full sorting with `std::partial_sort` over the top `pbest` prefix.
- **Parallel Islands Framework (`src/parallel-islands/`):**
  - Optimized `SelectionBWR` from $O(M \log M)$ full-pool sort/copy + per-call `Rng` construction to a single $O(M)$ pass with a reusable member `Rng` and zero-merge `apply_pools()`.
  - Optimized `ReplaceWorst` from full population copy/sort/rebuild to $O(n)$ `std::nth_element` + in-place `replace_individuals()`.
  - Eliminated $O(N^2)$ and $O(N)$ migration population copies in `ParallelIslandRunner` using zero-copy `PopulationView` (selecting all migrants before mutating any island) and capped `BS::thread_pool` workers to `hardware_concurrency()`.
  - Switched `ReconfigurationChoiceDiversity` and `ReconfigurationReconfigureStagnated` to `get_population_view()`.

### Fixed
- **Per-dimension search bounds in HO (`src/ho/hippo_optimizer.cpp`):** Populated `lowerbound_vector` and `upperbound_vector` directly from `objective_function_->lowerbound()` / `upperbound()` and used per-dimension bounds across `initialize()`, `explore()`, `defend()`, and `escape()` instead of assuming all dimensions shared dimension 0's bounds.
- **Single-iteration guard in HO (`src/ho/hippo_optimizer.cpp`):** Guarded `max_iterations_ == 1` in `explore()` to prevent division by zero when computing `t`.

## [1.0.0] - 2026-12-03

### Added
- **Metaheuristic optimizers:** Implemented Hippo Optimizer (`HO`), Grey Wolf Optimizer (`GWO`), Whale Optimization Algorithm (`WOA`), and Success-History based Adaptive Differential Evolution (`SHADE`) under common `OptimizerInterface`, `OptimizerBase`, `OptimizerFactory`, and `ProblemBase` abstractions.
- **Benchmark suite:** Added 49 continuous optimization benchmark functions (`BenchmarkFunctionFactory`, IDs 1–49) with per-function dimensionality and search bounds.
- **Parallel-island framework (`src/parallel-islands/`):**
  - Multi-threaded `ParallelIslandRunner` (`BS::thread_pool`) supporting independent per-optimizer island counts, agent counts, and iteration limits.
  - Configurable topology (`graph`, `tree`), migration selection (`bwr`), replacement (`worst`), stagnation-based reconfiguration (`none`, `stagnated` with `--stg-gen` and `--stg-threshold`), and reconfiguration choice (`best`, `worst`, `diversity`, `random`) policies.
  - Per-generation convergence and optimizer-history export to `results.csv` (`rapidcsv`).
- **CLI applications & tooling:** Added `bin/benchmark`, `bin/parallel_islands` (`argparse`), and `bin/calibration` (`OptimizerCalibrator` for load-balanced iteration ratio calibration), along with `random_gen::Rng`, linear algebra helpers, C++23 `Makefile` build, `readme.md`, and `AGENTS.md`.
