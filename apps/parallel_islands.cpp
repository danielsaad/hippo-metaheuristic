#include "benchmark/benchmark_function_factory.hpp"
#include "benchmark/benchmark_spec.hpp"
#include "core/logging.hpp"
#include "core/optimizer_factory.hpp"
#include "parallel-islands/parallel_island_manager.hpp"
#include "parallel-islands/parallel_island_runner.hpp"
#include "parallel-islands/policies.hpp"
#include <algorithm>
#include <argparse/argparse.hpp>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

int main(int argc, char **argv) {
    argparse::ArgumentParser parser("parallel_islands");
    parser.add_description(
        "Run a population of optimizer islands with configurable migration and reconfiguration.");
    parser.add_epilog(
        "Policy values:\n"
        "  --topology: graph (all islands connected), tree (binary tree), ring (each island linked to\n"
        "    its two ring neighbors), or k-partite (islands connected iff they run different optimizers)\n"
        "  --migration-policy: all (allow migration between any neighboring islands) or\n"
        "    different-optimizer (allow migration only between islands running different optimizers), or\n"
        "    probabilistic (each directed edge i->j is used with probability P_max * (w1 dF + w2 Stag_j +\n"
        "    w3 Dist_ij), from fitness gain, receiver stagnation and distance; see --p-max)\n"
        "  --selection: bwr (best, worst, and random migrants from the pooled senders) or best (the best\n"
        "    individual of every sender)\n"
        "  --replacement: worst (replace the receiving island's worst candidates) or worst-if-better\n"
        "    (replace a worst candidate only when the migrant is better)\n"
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
        "Benchmark function specifications (--function / -f):\n"
        "  <1-49> or classic:<1-49>   Classical benchmark functions (fixed dimension)\n"
        "  cec2017:f<1-30>            CEC 2017 (D in {10, 30, 50, 100}; D=2,20 for subsets; F2 deprecated)\n"
        "  cec2022:f<1-12>            CEC 2022 (D in {10, 20}; D=2 for F1-F5, F9-F12)\n"
        "  bbob:f<1-24>               BBOB/COCO noiseless (D >= 2, --instance >= 1)\n\n"
        "Classical function IDs (1-49):\n"
        "  1 Sphere                 8 Michalewicz           15 Bukin N. 6\n"
        "  2 Rosenbrock             9 Hyper-Ellipsoid       16 Cross-in-Tray\n"
        "  3 Rastrigin             10 Rotated Hyper-Ellip.  17 Drop-Wave\n"
        "  4 Goldstein-Price       11 Ackley                18 Eggholder\n"
        "  5 Schwefel              12 Griewank              19-49 See readme.md\n"
        "  6 Schwefel 2.22         13 Branin\n"
        "  7 Eason                 14 Six-Hump Camel\n\n"
        "Examples:\n"
        "  parallel_islands --function 3 --gwo 2 --ho 1 --woa 1\n"
        "  parallel_islands --function cec2017:f5 -d 30 --shade 2 --gwo 2\n"
        "  parallel_islands --function bbob:f15 -d 10 --instance 2 --shade 2 --ho 2");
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
        .help("island topology: graph, tree, ring, or k-partite")
        .default_value(std::string("graph"));
    parser.add_argument("--migration-policy")
        .help("island migration eligibility policy: all, different-optimizer, or probabilistic")
        .default_value(std::string("all"));
    parser.add_argument("--p-max")
        .help("upper bound P_max of the probabilistic migration policy, in (0, 1]")
        .default_value(IslandMigrationProbabilistic::DEFAULT_P_MAX)
        .scan<'g', double>();
    parser.add_argument("--selection")
        .help("migration selection policy: bwr or best")
        .default_value(std::string("bwr"));
    parser.add_argument("--replacement")
        .help("migration replacement policy: worst or worst-if-better")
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

    const auto function_spec_str = parser.get<std::string>("--function");
    const std::optional<uint32_t> dimension =
        parser.is_used("--dimension") ? std::optional<uint32_t>(parser.get<uint32_t>("--dimension"))
                                      : std::nullopt;
    const uint32_t instance = parser.get<uint32_t>("--instance");
    const auto cec_data_dir = parser.get<std::string>("--cec-data-dir");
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
    const auto migration_policy_name = parser.get<std::string>("--migration-policy");
    const double p_max = parser.get<double>("--p-max");
    const auto selection = parser.get<std::string>("--selection");
    const auto replacement = parser.get<std::string>("--replacement");
    const auto reconfiguration = parser.get<std::string>("--reconfiguration");
    const auto reconfiguration_choice = parser.get<std::string>("--reconfiguration-choice");
    const size_t stagnation_generations = parser.get<size_t>("--stg-gen");
    const double stagnation_threshold = parser.get<double>("--stg-threshold");
    const auto log_level_name = parser.get<std::string>("--log-level");
    const bool quiet = parser.get<bool>("--quiet");

    if ((n_gwo > 0 and gwo_agents == 0) or (n_ho > 0 and ho_agents == 0) or (n_woa > 0 and woa_agents == 0) or
        n_generations == 0 or (n_shade > 0 and shade_agents < 4) or n_gwo + n_ho + n_woa + n_shade == 0 or
        gwo_iterations == 0 or ho_iterations == 0 or woa_iterations == 0 or shade_iterations == 0) {
        std::cerr << "Agent counts, generations, and optimizer iterations must be positive; "
                     "SHADE islands need at least 4 agents; and at least one optimizer is required.\n";
        return 1;
    }
    if ((topology != "graph" and topology != "tree" and topology != "ring" and topology != "k-partite") or
        (migration_policy_name != "all" and migration_policy_name != "different-optimizer" and
         migration_policy_name != "probabilistic") or
        (selection != "bwr" and selection != "best") or
        (replacement != "worst" and replacement != "worst-if-better") or
        (reconfiguration != "none" and reconfiguration != "stagnated") or
        (reconfiguration_choice != "best" and reconfiguration_choice != "worst" and
         reconfiguration_choice != "diversity" and reconfiguration_choice != "random")) {
        std::cerr << "Unsupported policy value. See --help for available policies.\n";
        return 1;
    }
    if (stagnation_generations < 2 or not(stagnation_threshold >= 0.0)) {
        std::cerr << "--stg-gen must be at least 2 and --stg-threshold must be non-negative.\n";
        return 1;
    }
    if (not(p_max > 0.0 and p_max <= 1.0)) {
        std::cerr << "--p-max must be in (0, 1].\n";
        return 1;
    }
    const auto parsed_log_level = logging::parse_level(log_level_name);
    if (not parsed_log_level.has_value()) {
        std::cerr << "Unsupported --log-level value. Expected one of: off, error, warn, info, debug.\n";
        return 1;
    }
    logging::set_level(quiet ? logging::Level::Off : *parsed_log_level);

    std::unique_ptr<BenchmarkFunctionBase> prototype_problem;
    try {
        const BenchmarkSpec spec = parse_benchmark_spec(function_spec_str, dimension, instance, cec_data_dir);
        prototype_problem = BenchmarkFunctionFactory::create(spec);
    } catch (const std::exception &err) {
        std::cerr << "Invalid benchmark configuration: " << err.what() << '\n';
        return 1;
    }

    const size_t island_count = n_gwo + n_ho + n_woa + n_shade;
    std::vector<HomogeneousIsland> islands;
    islands.reserve(island_count);
    auto add_islands = [&](int optimizer_type, size_t count, size_t n_agents, size_t max_iterations) {
        for (size_t i = 0; i < count; ++i) {
            islands.emplace_back(OptimizerFactory::create(optimizer_type, n_agents, max_iterations,
                                                          prototype_problem->clone()));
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
    } else if (topology == "ring") {
        topology_policy = std::make_unique<TopologyRing>(islands);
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
    std::unique_ptr<IslandMigrationPolicyInterface> island_migration_policy;
    if (migration_policy_name == "different-optimizer") {
        island_migration_policy = std::make_unique<IslandMigrationDifferentOptimizer>();
    } else if (migration_policy_name == "probabilistic") {
        island_migration_policy = std::make_unique<IslandMigrationProbabilistic>(
            prototype_problem->lowerbound(), prototype_problem->upperbound(), p_max);
    } else {
        island_migration_policy = std::make_unique<IslandMigrationAllowAll>();
    }
    std::unique_ptr<SelectionPolicyInterface> selection_policy;
    if (selection == "best") {
        selection_policy = std::make_unique<SelectionBest>();
    } else {
        selection_policy = std::make_unique<SelectionBWR>();
    }
    std::unique_ptr<ReplacePolicyInterface> replace_policy;
    if (replacement == "worst-if-better") {
        replace_policy = std::make_unique<ReplaceWorstIfBetter>();
    } else {
        replace_policy = std::make_unique<ReplaceWorst>();
    }
    auto manager =
        ParallelIslandManager(std::move(topology_policy), std::move(selection_policy),
                              std::move(replace_policy), std::move(reconfiguration_policy),
                              std::move(reconfiguration_choice_policy), std::move(island_migration_policy));
    ParallelIslandRunner runner(island_count, std::move(islands), n_generations, migration_rate,
                                reconfiguration_rate);
    runner.set_manager(std::move(manager));
    runner.run();
    runner.save_data();
    return 0;
}
