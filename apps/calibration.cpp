#include "benchmark/benchmark_spec.hpp"
#include "calibration/optimizer_calibrator.hpp"

#include <argparse/argparse.hpp>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <optional>
#include <string>

int main(int argc, char **argv) {
    argparse::ArgumentParser parser("calibration");
    parser.add_description(
        "Measure per-optimizer runtime and compute load-balanced iteration counts relative to the slowest "
        "optimizer.");
    parser.add_argument("--function", "-f")
        .help("benchmark function spec (1-49, classic:<id>, cec2017:f<id>, cec2022:f<id>, bbob:f<id>)")
        .default_value(std::string("1"));
    parser.add_argument("--dimension", "-d")
        .help("problem dimension for CEC 2017, CEC 2022, and BBOB (default: 10)")
        .scan<'i', uint32_t>();
    parser.add_argument("--instance")
        .help("problem instance ID for BBOB (default: 1)")
        .default_value(BenchmarkSpec::DEFAULT_INSTANCE)
        .scan<'i', uint32_t>();
    parser.add_argument("--cec-data-dir")
        .help("optional override path to CEC input_data directory")
        .default_value(std::string{});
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

    try {
        const std::optional<uint32_t> dimension =
            parser.is_used("--dimension") ? std::optional<uint32_t>(parser.get<uint32_t>("--dimension"))
                                          : std::nullopt;
        const BenchmarkSpec spec = parse_benchmark_spec(parser.get<std::string>("--function"), dimension,
                                                        parser.get<uint32_t>("--instance"),
                                                        parser.get<std::string>("--cec-data-dir"));

        const CalibrationConfig config{
            .function_spec = spec,
            .n_agents = parser.get<std::size_t>("--agents"),
            .base_iterations = parser.get<std::size_t>("--iterations"),
            .n_runs = parser.get<std::size_t>("--runs"),
        };

        const OptimizerCalibrator calibrator(config);
        const auto results = calibrator.calibrate();

        std::cout << "\nCalibration: " << format_benchmark_spec(config.function_spec) << ", "
                  << config.n_agents << " agents, " << config.base_iterations
                  << " base iterations (median of " << config.n_runs << " runs)\n";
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
