#include "benchmark/benchmark_function_factory.hpp"
#include "core/logging.hpp"
#include "core/optimizer_factory.hpp"
#include "parallel-islands/parallel_island_manager.hpp"
#include "parallel-islands/parallel_island_runner.hpp"
#include "parallel-islands/policies.hpp"
#include <algorithm>
#include <argparse/argparse.hpp>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <vector>

int
main(int argc, char **argv) {
    argparse::ArgumentParser parser("parallel_islands");
    parser.add_description(
        "Run a population of optimizer islands with configurable migration and reconfiguration.");
    parser.add_epilog(
        "Policy values:\n"
        "  --topology: graph (all islands connected), tree (binary tree), or k-partite (islands\n"
        "    connected iff they run different optimizers)\n"
        "  --selection: bwr (best, worst, and random migrants)\n"
        "  --replacement: worst (replace the receiving island's worst candidates)\n"
        "  --reconfiguration: stagnated or none\n"
        "  --stg-gen, --stg-threshold: stagnated policy window (>= 2 generations) and minimum\n"
        "    best-fitness improvement over that window (>= 0)\n"
        "  --reconfiguration-choice: best (island with the best fitness), worst (island with the worst\n"
        "    fitness), diversity (island whose population has the highest mean distance to its\n"
        "    centroid), or random (one of best, worst, or diversity, drawn at each reconfiguration)\n\n"
        "Optimizer counts, population sizes, and iteration limits are set independently with\n"
        "--gwo / --gwo-agents / --gwo-iterations, --ho / --ho-agents / --ho-iterations,\n"
        "--woa / --woa-agents / --woa-iterations, and --shade / --shade-agents / --shade-iterations.\n"
        "At least one island is required, and SHADE islands need at least 4 agents.\n"
        "--generations controls island-runner steps; each optimizer iteration option controls its\n"
        "optimizer's internal maximum iterations. All counts and iteration limits must be positive.\n\n"
        "Benchmark function IDs:\n"
        "  1 Sphere                 8 Michalewicz\n"
        "  2 Rosenbrock             9 Hyper-Ellipsoid\n"
        "  3 Rastrigin             10 Rotated Hyper-Ellipsoid\n"
        "  4 Goldstein-Price       11 Ackley\n"
        "  5 Schwefel              12 Griewank\n"
        "  6 Schwefel 2.22         13 Branin\n"
        "  7 Eason                 14 Six-Hump Camel\n"
        " 15 Bukin N. 6\n"
        " 16 Cross-in-Tray\n"
        " 17 Drop-Wave\n"
        " 18 Eggholder\n"
        " 19 Gramacy & Lee (2012)\n"
        " 20 Holder Table\n"
        " 21 Langermann\n"
        " 22 Levy\n"
        " 23 Levy N. 13\n"
        " 24 Schaeffer N. 2\n"
        " 25 Schaeffer N. 4\n"
        " 26 Shubert\n"
        " 27 Bohachevsky\n"
        " 28 Perm Function 0,d,beta\n"
        " 29 Sum of Different Powers\n"
        " 30 Sum Squares\n"
        " 31 Trid\n"
        " 32 Booth\n"
        " 33 Matyas\n"
        " 34 McCormick\n"
        " 35 Power Sum\n"
        " 36 Zakharov\n"
        " 37 Three-Hump Camel\n"
        " 38 Dixon-Price\n"
        " 39 De Jong N. 5\n"
        " 40 Beale\n"
        " 41 Colville\n"
        " 42 Forrester et al. (2008)\n"
        " 43 Hartmann 3-D\n"
        " 44 Hartmann 4-D\n"
        " 45 Hartmann 6-D\n"
        " 46 Perm Function d,beta\n"
        " 47 Shekel\n"
        " 48 Powell\n"
        " 49 Styblinski-Tang\n\n"
        "Example: parallel_islands --function 3 --gwo 2 --gwo-agents 40 --ho 1 --ho-agents 30 "
        "--woa 1 --woa-agents 20 "
        "--gwo-iterations 100 --ho-iterations 80 --woa-iterations 120");
    parser.add_argument("--function", "-f")
        .help("benchmark function number (1-49)")
        .default_value(1)
        .scan<'i', int>();
    parser.add_argument("--gwo-agents")
        .help("number of agents in each GWO island")
        .default_value(size_t{30})
        .scan<'i', size_t>();
    parser.add_argument("--ho-agents")
        .help("number of agents in each HO island")
        .default_value(size_t{30})
        .scan<'i', size_t>();
    parser.add_argument("--woa-agents")
        .help("number of agents in each WOA island")
        .default_value(size_t{30})
        .scan<'i', size_t>();
    parser.add_argument("--shade-agents")
        .help("number of agents in each SHADE island (at least 4)")
        .default_value(size_t{30})
        .scan<'i', size_t>();
    parser.add_argument("--generations", "-g")
        .help("number of generations")
        .default_value(size_t{100})
        .scan<'i', size_t>();
    parser.add_argument("--migration-rate")
        .help("migration interval in generations")
        .default_value(size_t{10})
        .scan<'i', size_t>();
    parser.add_argument("--reconfiguration-rate")
        .help("reconfiguration interval in generations")
        .default_value(size_t{10})
        .scan<'i', size_t>();
    parser.add_argument("--gwo")
        .help("number of GWO optimizers to create")
        .default_value(size_t{0})
        .scan<'i', size_t>();
    parser.add_argument("--ho")
        .help("number of HO optimizers to create")
        .default_value(size_t{0})
        .scan<'i', size_t>();
    parser.add_argument("--woa")
        .help("number of WOA optimizers to create")
        .default_value(size_t{0})
        .scan<'i', size_t>();
    parser.add_argument("--shade")
        .help("number of SHADE optimizers to create")
        .default_value(size_t{0})
        .scan<'i', size_t>();
    parser.add_argument("--gwo-iterations")
        .help("maximum iterations for each GWO optimizer")
        .default_value(size_t{60})
        .scan<'i', size_t>();
    parser.add_argument("--ho-iterations")
        .help("maximum iterations for each HO optimizer")
        .default_value(size_t{60})
        .scan<'i', size_t>();
    parser.add_argument("--woa-iterations")
        .help("maximum iterations for each WOA optimizer")
        .default_value(size_t{60})
        .scan<'i', size_t>();
    parser.add_argument("--shade-iterations")
        .help("maximum iterations (DE generations) for each SHADE optimizer")
        .default_value(size_t{60})
        .scan<'i', size_t>();
    parser.add_argument("--topology")
        .help("island topology: graph, tree, or k-partite")
        .default_value(std::string("graph"));
    parser.add_argument("--selection")
        .help("migration selection policy: bwr")
        .default_value(std::string("bwr"));
    parser.add_argument("--replacement")
        .help("migration replacement policy: worst")
        .default_value(std::string("worst"));
    parser.add_argument("--reconfiguration")
        .help("reconfiguration policy: none or stagnated")
        .default_value(std::string("stagnated"));
    parser.add_argument("--stg-gen")
        .help("stagnation window in generations for the stagnated reconfiguration policy")
        .default_value(ReconfigurationReconfigureStagnated::DEFAULT_N_LAST_GENERATIONS)
        .scan<'i', size_t>();
    parser.add_argument("--stg-threshold")
        .help("minimum best-fitness improvement over the stagnation window")
        .default_value(ReconfigurationReconfigureStagnated::DEFAULT_THRESHOLD)
        .scan<'g', double>();
    parser.add_argument("--reconfiguration-choice")
        .help("optimizer choice policy for reconfiguration: best, worst, diversity, or random")
        .default_value(std::string("best"));
    parser.add_argument("--log-level")
        .help("logging verbosity: off, error, warn, info, or debug")
        .default_value(std::string("info"));
    parser.add_argument("--quiet", "-q")
        .help("shorthand for --log-level off")
        .default_value(false)
        .implicit_value(true);

    try {
        parser.parse_args(argc, argv);
    } catch (const std::exception &err) {
        std::cerr << err.what() << '\n' << parser;
        return 1;
    }

    const int function_type = parser.get<int>("--function");
    const size_t gwo_agents = parser.get<size_t>("--gwo-agents");
    const size_t ho_agents = parser.get<size_t>("--ho-agents");
    const size_t woa_agents = parser.get<size_t>("--woa-agents");
    const size_t shade_agents = parser.get<size_t>("--shade-agents");
    const size_t n_generations = parser.get<size_t>("--generations");
    const size_t migration_rate = parser.get<size_t>("--migration-rate");
    const size_t reconfiguration_rate = parser.get<size_t>("--reconfiguration-rate");
    const size_t n_gwo = parser.get<size_t>("--gwo");
    const size_t n_ho = parser.get<size_t>("--ho");
    const size_t n_woa = parser.get<size_t>("--woa");
    const size_t n_shade = parser.get<size_t>("--shade");
    const size_t gwo_iterations = parser.get<size_t>("--gwo-iterations");
    const size_t ho_iterations = parser.get<size_t>("--ho-iterations");
    const size_t woa_iterations = parser.get<size_t>("--woa-iterations");
    const size_t shade_iterations = parser.get<size_t>("--shade-iterations");
    const auto topology = parser.get<std::string>("--topology");
    const auto selection = parser.get<std::string>("--selection");
    const auto replacement = parser.get<std::string>("--replacement");
    const auto reconfiguration = parser.get<std::string>("--reconfiguration");
    const auto reconfiguration_choice = parser.get<std::string>("--reconfiguration-choice");
    const size_t stagnation_generations = parser.get<size_t>("--stg-gen");
    const double stagnation_threshold = parser.get<double>("--stg-threshold");
    const auto log_level_name = parser.get<std::string>("--log-level");
    const bool quiet = parser.get<bool>("--quiet");

    if (function_type < 1 or function_type > 49 or (n_gwo > 0 and gwo_agents == 0) or
        (n_ho > 0 and ho_agents == 0) or (n_woa > 0 and woa_agents == 0) or n_generations == 0 or
        (n_shade > 0 and shade_agents < 4) or n_gwo + n_ho + n_woa + n_shade == 0 or gwo_iterations == 0 or
        ho_iterations == 0 or woa_iterations == 0 or shade_iterations == 0) {
        std::cerr
            << "Function must be 1-49; agent counts, generations, and optimizer iterations must be positive; "
               "SHADE islands need at least 4 agents; and at least one optimizer is required.\n";
        return 1;
    }
    if ((topology != "graph" and topology != "tree" and topology != "k-partite") or selection != "bwr" or
        replacement != "worst" or (reconfiguration != "none" and reconfiguration != "stagnated") or
        (reconfiguration_choice != "best" and reconfiguration_choice != "worst" and
         reconfiguration_choice != "diversity" and reconfiguration_choice != "random")) {
        std::cerr << "Unsupported policy value. See --help for available policies.\n";
        return 1;
    }
    if (stagnation_generations < 2 or not(stagnation_threshold >= 0.0)) {
        std::cerr << "--stg-gen must be at least 2 and --stg-threshold must be non-negative.\n";
        return 1;
    }
    const auto parsed_log_level = logging::parse_level(log_level_name);
    if (!parsed_log_level.has_value()) {
        std::cerr << "Unsupported --log-level value. Expected one of: off, error, warn, info, debug.\n";
        return 1;
    }
    logging::set_level(quiet ? logging::Level::Off : *parsed_log_level);

    const size_t island_count = n_gwo + n_ho + n_woa + n_shade;
    std::vector<HomogeneousIsland> islands;
    islands.reserve(island_count);
    auto add_islands = [&](int optimizer_type, size_t count, size_t n_agents, size_t max_iterations) {
        for (size_t i = 0; i < count; ++i) {
            islands.emplace_back(OptimizerFactory::create(optimizer_type, n_agents, max_iterations,
                                                          BenchmarkFunctionFactory::create(function_type)));
        }
    };
    add_islands(GWO, n_gwo, gwo_agents, gwo_iterations);
    add_islands(HO, n_ho, ho_agents, ho_iterations);
    add_islands(WOA, n_woa, woa_agents, woa_iterations);
    add_islands(SHADE, n_shade, shade_agents, shade_iterations);

    std::random_device random_device;
    std::mt19937 random_engine(random_device());
    std::shuffle(islands.begin(), islands.end(), random_engine);

    std::unique_ptr<TopologyPolicyInterface> topology_policy;
    if (topology == "graph") {
        topology_policy = std::make_unique<TopologyCompleteGraph>(islands);
    } else if (topology == "tree") {
        topology_policy = std::make_unique<TopologyCompleteTree>(islands);
    } else {
        topology_policy = std::make_unique<TopologyCompleteKPartiteGraph>(islands);
    }
    std::unique_ptr<ReconfigurationPolicyInterface> reconfiguration_policy;
    if (reconfiguration == "stagnated") {
        reconfiguration_policy = std::make_unique<ReconfigurationReconfigureStagnated>(stagnation_generations,
                                                                                       stagnation_threshold);
    } else {
        reconfiguration_policy = std::make_unique<ReconfigurationReconfigureNone>();
    }
    std::unique_ptr<ReconfigurationChoicePolicy> reconfiguration_choice_policy;
    if (reconfiguration_choice == "diversity") {
        reconfiguration_choice_policy = std::make_unique<ReconfigurationChoiceDiversity>();
    } else if (reconfiguration_choice == "worst") {
        reconfiguration_choice_policy = std::make_unique<ReconfigurationChoiceWorst>();
    } else if (reconfiguration_choice == "random") {
        reconfiguration_choice_policy = std::make_unique<ReconfigurationChoiceRandom>();
    } else {
        reconfiguration_choice_policy = std::make_unique<ReconfigurationChoiceBest>();
    }
    auto manager = ParallelIslandManager(std::move(topology_policy), std::make_unique<SelectionBWR>(),
                                         std::make_unique<ReplaceWorst>(), std::move(reconfiguration_policy),
                                         std::move(reconfiguration_choice_policy));
    ParallelIslandRunner runner(island_count, std::move(islands), n_generations, migration_rate,
                                reconfiguration_rate);
    runner.set_manager(std::move(manager));
    runner.run();
    runner.save_data();
    return 0;
}
