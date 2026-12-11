#include "benchmark/benchmark_function_factory.hpp"
#include "benchmark/benchmark_spec.hpp"
#include "core/optimizer_factory.hpp"

#include <argparse/argparse.hpp>
#include <cstdint>
#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

namespace {

std::optional<std::string_view> optimizer_name_for_id(int optimizer_type) noexcept {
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
        return std::nullopt;
    }
}

} // namespace

int main(int argc, char **argv) {
    argparse::ArgumentParser parser("benchmark");
    parser.add_description("Run a single optimizer on a benchmark function.");
    parser.add_epilog(
        "Optimizer types:\n"
        "  1: HO   2: WOA   3: GWO   4: SHADE\n\n"
        "Function specifications:\n"
        "  <1-49> or classic:<1-49>   Classical benchmark functions (fixed dimension)\n"
        "  cec2017:f<1-30>            CEC 2017 (D in {10, 30, 50, 100}; D=2,20 for subsets; F2 deprecated)\n"
        "  cec2022:f<1-12>            CEC 2022 (D in {10, 20}; D=2 for F1-F5, F9-F12)\n"
        "  bbob:f<1-24>               BBOB/COCO noiseless (D >= 2, --instance >= 1)\n\n"
        "Examples:\n"
        "  benchmark 1 3 30 100\n"
        "  benchmark 4 cec2017:f5 30 200 -d 30\n"
        "  benchmark 4 cec2022:f1 30 200 -d 20\n"
        "  benchmark 4 bbob:f15 30 200 -d 10 --instance 3");

    parser.add_argument("optimizer_type").help("optimizer ID: 1=HO, 2=WOA, 3=GWO, 4=SHADE").scan<'i', int>();
    parser.add_argument("function")
        .help("benchmark function spec (e.g., 1, classic:3, cec2017:f5, "
              "cec2022:f1, bbob:f15)");
    parser.add_argument("n_agents").help("number of candidate solutions (agents)").scan<'i', size_t>();
    parser.add_argument("max_iterations").help("maximum optimizer iterations").scan<'i', size_t>();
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

    try {
        parser.parse_args(argc, argv);
    } catch (const std::exception &err) {
        std::cerr << err.what() << '\n' << parser;
        return 1;
    }

    const int optimizer_type = parser.get<int>("optimizer_type");
    const auto function_spec_str = parser.get<std::string>("function");
    const auto n_agents = parser.get<size_t>("n_agents");
    const auto max_iterations = parser.get<size_t>("max_iterations");
    const std::optional<uint32_t> dimension =
        parser.is_used("--dimension") ? std::optional<uint32_t>(parser.get<uint32_t>("--dimension"))
                                      : std::nullopt;
    const auto instance = parser.get<uint32_t>("--instance");
    const auto cec_data_dir = parser.get<std::string>("--cec-data-dir");

    const auto optimizer_name = optimizer_name_for_id(optimizer_type);
    if (not optimizer_name.has_value()) {
        std::cerr << "Invalid optimizer type. Choose 1 (HO), 2 (WOA), 3 (GWO), or 4 (SHADE).\n";
        return 1;
    }
    if (n_agents == 0 or max_iterations == 0 or (optimizer_type == SHADE and n_agents < 4)) {
        std::cerr << "Agent count and max iterations must be positive (SHADE requires at least 4 agents).\n";
        return 1;
    }

    try {
        const BenchmarkSpec spec = parse_benchmark_spec(function_spec_str, dimension, instance, cec_data_dir);
        auto objective_function = BenchmarkFunctionFactory::create(spec);
        const std::string func_name = objective_function->name();
        const std::optional<double> known_opt = objective_function->optimum_value();

        auto optimizer =
            OptimizerFactory::create(optimizer_type, n_agents, max_iterations, std::move(objective_function));
        std::cout << "Evaluating function " << func_name << " using optimizer " << *optimizer_name << "\n";
        optimizer->run();
        auto [best_position, best_value] = optimizer->get_best_solution();
        std::cout << "Best solution found:\n";
        std::cout << "Position: ";
        for (const auto &x : best_position) {
            std::cout << x << " ";
        }
        std::cout << "\nValue: " << best_value << "\n";
        if (known_opt.has_value()) {
            std::cout << "Optimum: " << *known_opt << "\n";
            std::cout << "Error: " << (best_value - *known_opt) << "\n";
        }
    } catch (const std::exception &err) {
        std::cerr << "Benchmark failed: " << err.what() << "\n";
        return 1;
    }
    return 0;
}
