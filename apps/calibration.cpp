#include "calibration/optimizer_calibrator.hpp"

#include <argparse/argparse.hpp>
#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>

int main(int argc, char **argv) {
    argparse::ArgumentParser parser("calibration");
    parser.add_description(
        "Measure per-optimizer runtime and compute load-balanced iteration counts relative to the slowest "
        "optimizer.");
    parser.add_argument("--function", "-f")
        .help("benchmark function number (1-49)")
        .default_value(static_cast<int>(SPHERE))
        .scan<'i', int>();
    parser.add_argument("--agents", "-a")
        .help("number of agents per optimizer (at least 4)")
        .default_value(OptimizerCalibrator::DEFAULT_AGENTS)
        .scan<'i', std::size_t>();
    parser.add_argument("--iterations", "-i")
        .help("base iteration count used for timing and assigned to the slowest optimizer")
        .default_value(OptimizerCalibrator::DEFAULT_BASE_ITERATIONS)
        .scan<'i', std::size_t>();
    parser.add_argument("--runs", "-r")
        .help("number of timed steady-state runs per optimizer (median is reported)")
        .default_value(OptimizerCalibrator::DEFAULT_RUNS)
        .scan<'i', std::size_t>();

    try {
        parser.parse_args(argc, argv);
    } catch (const std::exception &err) {
        std::cerr << err.what() << '\n' << parser;
        return 1;
    }

    const CalibrationConfig config{
        .function_type = parser.get<int>("--function"),
        .n_agents = parser.get<std::size_t>("--agents"),
        .base_iterations = parser.get<std::size_t>("--iterations"),
        .n_runs = parser.get<std::size_t>("--runs"),
    };

    try {
        const OptimizerCalibrator calibrator(config);
        const auto results = calibrator.calibrate();

        std::cout << "\nCalibration: function " << config.function_type << ", " << config.n_agents
                  << " agents, " << config.base_iterations << " base iterations (median of " << config.n_runs
                  << " runs)\n";
        std::cout << std::fixed << std::setprecision(3);
        std::cout << std::left << std::setw(10) << "Optimizer" << std::right << std::setw(14) << "Time (ms)"
                  << std::setw(18) << "Speed (x)" << std::setw(24) << "Corrected Iterations" << '\n';

        for (const auto &entry : results) {
            std::cout << std::left << std::setw(10) << entry.name << std::right << std::setw(14)
                      << entry.elapsed_ms << std::setw(18) << entry.relative_speed << std::setw(24)
                      << entry.corrected_iterations << '\n';
        }

        std::cout << "\nSuggested parallel_islands flags:\n ";
        for (const auto &entry : results) {
            std::cout << ' ' << entry.cli_flag << ' ' << entry.corrected_iterations;
        }
        std::cout << '\n';
    } catch (const std::exception &err) {
        std::cerr << "Calibration failed: " << err.what() << '\n';
        return 1;
    }

    return 0;
}
