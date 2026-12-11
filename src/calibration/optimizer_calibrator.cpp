#include "calibration/optimizer_calibrator.hpp"
#include "core/logging.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace {

double compute_median(std::vector<double> samples) {
    std::ranges::sort(samples);
    const std::size_t mid = samples.size() / 2;
    if (samples.size() % 2 == 1) {
        return samples[mid];
    }
    return 0.5 * (samples[mid - 1] + samples[mid]);
}

} // namespace

OptimizerCalibrator::OptimizerCalibrator(CalibrationConfig config) : config_(std::move(config)) {}

std::vector<int> OptimizerCalibrator::default_optimizer_types() { return {HO, WOA, GWO, SHADE}; }

std::string OptimizerCalibrator::optimizer_name(int optimizer_type) {
    switch (optimizer_type) {
    case HO:
        return "HO";
    case WOA:
        return "WOA";
    case GWO:
        return "GWO";
    case SHADE:
        return "SHADE";
    default:
        throw std::invalid_argument("Unsupported optimizer type for calibration");
    }
}

std::string OptimizerCalibrator::optimizer_iteration_flag(int optimizer_type) {
    switch (optimizer_type) {
    case HO:
        return "--ho-iterations";
    case WOA:
        return "--woa-iterations";
    case GWO:
        return "--gwo-iterations";
    case SHADE:
        return "--shade-iterations";
    default:
        throw std::invalid_argument("Unsupported optimizer type for calibration");
    }
}

std::size_t OptimizerCalibrator::compute_corrected_iterations(std::size_t base_iterations, double elapsed_ms,
                                                              double slowest_ms) {
    if (base_iterations == 0) {
        throw std::invalid_argument("Base iterations must be positive");
    }
    if (not(elapsed_ms > 0.0) or not(slowest_ms > 0.0)) {
        return base_iterations;
    }
    const double scaled = static_cast<double>(base_iterations) * (slowest_ms / elapsed_ms);
    const auto rounded = std::llround(scaled);
    return rounded > 1 ? static_cast<std::size_t>(rounded) : std::size_t{1};
}

std::unique_ptr<BenchmarkFunctionBase>
OptimizerCalibrator::validate_config(const std::vector<int> &optimizer_types) const {
    if (config_.n_agents == 0 or config_.base_iterations == 0 or config_.n_runs == 0) {
        throw std::invalid_argument("Agents, base iterations, and runs must all be positive");
    }
    if (optimizer_types.empty()) {
        throw std::invalid_argument("At least one optimizer type is required for calibration");
    }
    auto objective_function = BenchmarkFunctionFactory::create(config_.function_spec);
    if (objective_function == nullptr) {
        throw std::invalid_argument("Invalid benchmark function specification for calibration");
    }
    for (const int optimizer_type : optimizer_types) {
        if (optimizer_type == SHADE and config_.n_agents < 4) {
            throw std::invalid_argument("SHADE requires at least 4 agents for calibration");
        }
        (void)optimizer_name(optimizer_type);
    }
    return objective_function;
}

double OptimizerCalibrator::measure_optimizer_ms(int optimizer_type,
                                                 const ProblemBase &prototype_problem) const {
    const logging::ScopedQuiet quiet_guard(true);
    auto optimizer = OptimizerFactory::create(optimizer_type, config_.n_agents, config_.base_iterations,
                                              prototype_problem.clone());
    if (optimizer == nullptr) {
        throw std::invalid_argument("Failed to create optimizer for calibration");
    }

    // Warm-up run initializes the population and caches, matching generation 0 of ParallelIslandRunner.
    optimizer->run(true);

    std::vector<double> samples_ms;
    samples_ms.reserve(config_.n_runs);
    for (std::size_t run_idx = 0; run_idx < config_.n_runs; ++run_idx) {
        const auto start = std::chrono::steady_clock::now();
        optimizer->run(false);
        const auto end = std::chrono::steady_clock::now();
        samples_ms.push_back(std::chrono::duration<double, std::milli>(end - start).count());
    }

    return compute_median(std::move(samples_ms));
}

std::vector<OptimizerCalibrationEntry>
OptimizerCalibrator::calibrate(const std::vector<int> &optimizer_types) const {
    const auto prototype_problem = validate_config(optimizer_types);

    std::vector<OptimizerCalibrationEntry> entries;
    entries.reserve(optimizer_types.size());
    double slowest_ms = 0.0;

    for (const int optimizer_type : optimizer_types) {
        const double elapsed_ms = measure_optimizer_ms(optimizer_type, *prototype_problem);
        slowest_ms = std::max(slowest_ms, elapsed_ms);
        entries.push_back(OptimizerCalibrationEntry{
            .optimizer_type = optimizer_type,
            .name = optimizer_name(optimizer_type),
            .cli_flag = optimizer_iteration_flag(optimizer_type),
            .elapsed_ms = elapsed_ms,
            .relative_speed = 1.0,
            .corrected_iterations = config_.base_iterations,
        });
    }

    for (auto &entry : entries) {
        entry.relative_speed = entry.elapsed_ms > 0.0 ? (slowest_ms / entry.elapsed_ms) : 1.0;
        entry.corrected_iterations =
            compute_corrected_iterations(config_.base_iterations, entry.elapsed_ms, slowest_ms);
    }

    return entries;
}
