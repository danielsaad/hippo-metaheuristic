#ifndef OPTIMIZER_CALIBRATOR_HPP
#define OPTIMIZER_CALIBRATOR_HPP

#include "benchmark/benchmark_function_factory.hpp"
#include "core/optimizer_factory.hpp"

#include <cstddef>
#include <string>
#include <vector>

/**
 * @brief Configuration for timing-based optimizer iteration calibration.
 */
struct CalibrationConfig {
    BenchmarkSpec function_spec{};
    std::size_t n_agents = 30;
    std::size_t base_iterations = 60;
    std::size_t n_runs = 5;
};

/**
 * @brief Calibration result for a single optimizer.
 */
struct OptimizerCalibrationEntry {
    int optimizer_type;
    std::string name;
    std::string cli_flag;
    double elapsed_ms;
    double relative_speed;
    std::size_t corrected_iterations;
};

/**
 * @brief Measures per-optimizer runtime and computes load-balanced iteration counts.
 *
 * Runs each optimizer with the configured population size and base iteration count,
 * measures steady-state runtime (median across repeated runs after one warm-up run),
 * and scales every faster optimizer's iteration count proportionally to the slowest
 * optimizer so that parallel islands take approximately the same wall-clock time
 * per generation.
 */
class OptimizerCalibrator {
  public:
    static constexpr std::size_t DEFAULT_AGENTS = 30;
    static constexpr std::size_t DEFAULT_BASE_ITERATIONS = 60;
    static constexpr std::size_t DEFAULT_RUNS = 5;

    explicit OptimizerCalibrator(CalibrationConfig config = {});

    /**
     * @brief Calibrate the given list of optimizers (defaults to HO, WOA, GWO, SHADE).
     */
    [[nodiscard]] std::vector<OptimizerCalibrationEntry>
    calibrate(const std::vector<int> &optimizer_types = default_optimizer_types()) const;

    /**
     * @brief Default list of all optimizers supported by OptimizerFactory.
     */
    static std::vector<int> default_optimizer_types();

    /**
     * @brief Human-readable optimizer name for an OptimizerFactory enum value.
     */
    static std::string optimizer_name(int optimizer_type);

    /**
     * @brief Matching parallel_islands CLI flag for an optimizer's iteration count.
     */
    static std::string optimizer_iteration_flag(int optimizer_type);

    /**
     * @brief Compute corrected iterations scaled relative to the slowest optimizer.
     *
     * The slowest optimizer keeps @p base_iterations; faster optimizers receive
     * round(base_iterations * slowest_ms / elapsed_ms), clamped to at least 1.
     */
    static std::size_t compute_corrected_iterations(std::size_t base_iterations, double elapsed_ms,
                                                    double slowest_ms);

  private:
    CalibrationConfig config_;

    [[nodiscard]] double measure_optimizer_ms(int optimizer_type, const ProblemBase &prototype_problem) const;

    [[nodiscard]] std::unique_ptr<BenchmarkFunctionBase>
    validate_config(const std::vector<int> &optimizer_types) const;
};

#endif // OPTIMIZER_CALIBRATOR_HPP
