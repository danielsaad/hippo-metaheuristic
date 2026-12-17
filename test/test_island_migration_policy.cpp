#include "benchmark/benchmark_function_factory.hpp"
#include "core/logging.hpp"
#include "core/optimizer_factory.hpp"
#include "parallel-islands/homogeneous_island.hpp"
#include "parallel-islands/parallel_island_manager.hpp"
#include "parallel-islands/parallel_island_runner.hpp"
#include "parallel-islands/policies.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

class CountingReplacePolicy : public ReplacePolicyInterface {
  public:
    explicit CountingReplacePolicy(std::atomic<size_t> &replace_calls) : replace_calls_(replace_calls) {}

    void apply(HomogeneousIsland &island, const vector<vector<double>> &migrants,
               const vector<double> &fitness) override {
        ++replace_calls_;
        delegate_.apply(island, migrants, fitness);
    }

  private:
    std::atomic<size_t> &replace_calls_;
    ReplaceWorst delegate_;
};

HomogeneousIsland make_island(int optimizer_type) {
    auto problem = BenchmarkFunctionFactory::create(SPHERE);
    auto optimizer = OptimizerFactory::create(optimizer_type, 6, 3, std::move(problem));
    return HomogeneousIsland(std::move(optimizer));
}

TEST(IslandMigrationPolicyTest, AllowAllPermitsSameAndDifferentOptimizers) {
    const auto gwo_a = make_island(GWO);
    const auto gwo_b = make_island(GWO);
    const auto woa_a = make_island(WOA);

    const IslandMigrationAllowAll policy;
    EXPECT_TRUE(policy.should_migrate(gwo_a, gwo_b));
    EXPECT_TRUE(policy.should_migrate(gwo_a, woa_a));
    EXPECT_TRUE(policy.should_migrate(woa_a, gwo_a));
}

TEST(IslandMigrationPolicyTest, DifferentOptimizerFiltersSameOptimizerPairs) {
    const auto gwo_a = make_island(GWO);
    const auto gwo_b = make_island(GWO);
    const auto woa_a = make_island(WOA);

    const IslandMigrationDifferentOptimizer policy;
    EXPECT_FALSE(policy.should_migrate(gwo_a, gwo_b));
    EXPECT_TRUE(policy.should_migrate(gwo_a, woa_a));
    EXPECT_TRUE(policy.should_migrate(woa_a, gwo_a));
}

TEST(IslandMigrationPolicyTest, ManagerDefaultsToAllowAllWhenPolicyOmittedOrNull) {
    const auto gwo_a = make_island(GWO);
    const auto gwo_b = make_island(GWO);

    std::vector<HomogeneousIsland> islands;
    islands.push_back(make_island(GWO));
    islands.push_back(make_island(GWO));

    const ParallelIslandManager default_manager(
        std::make_unique<TopologyCompleteGraph>(islands), std::make_unique<SelectionBWR>(),
        std::make_unique<ReplaceWorst>(), std::make_unique<ReconfigurationReconfigureNone>(),
        std::make_unique<ReconfigurationChoiceBest>());
    EXPECT_TRUE(default_manager.should_migrate(gwo_a, gwo_b));

    const ParallelIslandManager null_policy_manager(
        std::make_unique<TopologyCompleteGraph>(islands), std::make_unique<SelectionBWR>(),
        std::make_unique<ReplaceWorst>(), std::make_unique<ReconfigurationReconfigureNone>(),
        std::make_unique<ReconfigurationChoiceBest>(), nullptr);
    EXPECT_TRUE(null_policy_manager.should_migrate(gwo_a, gwo_b));
}

TEST(IslandMigrationPolicyTest, RunnerBlocksMigrationBetweenSameOptimizerIslands) {
    const logging::ScopedQuiet quiet_guard(true);
    std::vector<HomogeneousIsland> islands;
    islands.push_back(make_island(GWO));
    islands.push_back(make_island(GWO));

    std::atomic<size_t> replace_calls{0};
    auto manager = ParallelIslandManager(
        std::make_unique<TopologyCompleteGraph>(islands), std::make_unique<SelectionBWR>(),
        std::make_unique<CountingReplacePolicy>(replace_calls),
        std::make_unique<ReconfigurationReconfigureNone>(), std::make_unique<ReconfigurationChoiceBest>(),
        std::make_unique<IslandMigrationDifferentOptimizer>());

    const size_t n_islands = islands.size();
    ParallelIslandRunner runner(n_islands, std::move(islands), 2, 1, 10);
    runner.set_manager(std::move(manager));
    runner.run();

    EXPECT_EQ(replace_calls.load(), 0U);
}

TEST(IslandMigrationPolicyTest, RunnerAllowsMigrationBetweenDifferentOptimizerIslands) {
    const logging::ScopedQuiet quiet_guard(true);
    std::vector<HomogeneousIsland> islands;
    islands.push_back(make_island(GWO));
    islands.push_back(make_island(WOA));

    std::atomic<size_t> replace_calls{0};
    auto manager = ParallelIslandManager(
        std::make_unique<TopologyCompleteGraph>(islands), std::make_unique<SelectionBWR>(),
        std::make_unique<CountingReplacePolicy>(replace_calls),
        std::make_unique<ReconfigurationReconfigureNone>(), std::make_unique<ReconfigurationChoiceBest>(),
        std::make_unique<IslandMigrationDifferentOptimizer>());

    const size_t n_islands = islands.size();
    ParallelIslandRunner runner(n_islands, std::move(islands), 2, 1, 10);
    runner.set_manager(std::move(manager));
    runner.run();

    // Two migration generations (gen=1, gen=2) x two islands = 4 replacements.
    EXPECT_EQ(replace_calls.load(), 4U);
}

TEST(IslandMigrationPolicyTest, RunnerAllowAllMigratesBetweenSameOptimizerIslands) {
    const logging::ScopedQuiet quiet_guard(true);
    std::vector<HomogeneousIsland> islands;
    islands.push_back(make_island(GWO));
    islands.push_back(make_island(GWO));

    std::atomic<size_t> replace_calls{0};
    auto manager = ParallelIslandManager(
        std::make_unique<TopologyCompleteGraph>(islands), std::make_unique<SelectionBWR>(),
        std::make_unique<CountingReplacePolicy>(replace_calls),
        std::make_unique<ReconfigurationReconfigureNone>(), std::make_unique<ReconfigurationChoiceBest>(),
        std::make_unique<IslandMigrationAllowAll>());

    const size_t n_islands = islands.size();
    ParallelIslandRunner runner(n_islands, std::move(islands), 2, 1, 10);
    runner.set_manager(std::move(manager));
    runner.run();

    EXPECT_EQ(replace_calls.load(), 4U);
}

// Worked example of the probabilistic-migration technical report (Section 4): tau = 0.5, P_max = 0.6,
// f*_SHADE = 12, f*_GWO = 45, D_GWO/D_GWO,0 = 0.2, D_SHADE/D_SHADE,0 = 0.6 and Dist = 0.35.
TEST(ProbabilisticMigrationTest, ReproducesTechnicalReportExample) {
    const double delta_forward = IslandMigrationProbabilistic::fitness_differential(12.0, 45.0);
    EXPECT_NEAR(delta_forward, 33.0 / 57.0, 1e-12);
    EXPECT_DOUBLE_EQ(IslandMigrationProbabilistic::fitness_differential(45.0, 12.0), 0.0);

    const double stag_gwo = IslandMigrationProbabilistic::stagnation_index(0.2, 1.0);
    const double stag_shade = IslandMigrationProbabilistic::stagnation_index(0.6, 1.0);
    EXPECT_NEAR(stag_gwo, 0.8, 1e-12);
    EXPECT_NEAR(stag_shade, 0.4, 1e-12);
    EXPECT_DOUBLE_EQ(IslandMigrationProbabilistic::stagnation_index(1.5, 1.0), 0.0);

    const double forward = IslandMigrationProbabilistic::combine(delta_forward, stag_gwo, 0.35, 0.5, 0.6);
    const double reverse = IslandMigrationProbabilistic::combine(0.0, stag_shade, 0.35, 0.5, 0.6);
    EXPECT_NEAR(forward, 0.3528, 5e-5);
    EXPECT_NEAR(reverse, 0.1245, 5e-5);
}

TEST(ProbabilisticMigrationTest, WeightsFollowTheTauSchedule) {
    // Only the distance term at tau = 0 (w3 = 0.5) and tau = 1 (w3 = 0).
    EXPECT_NEAR(IslandMigrationProbabilistic::combine(0.0, 0.0, 1.0, 0.0, 1.0), 0.5, 1e-12);
    EXPECT_NEAR(IslandMigrationProbabilistic::combine(0.0, 0.0, 1.0, 1.0, 1.0), 0.0, 1e-12);
    // Only the fitness term: w1 = 0.2 at tau = 0 and 0.7 at tau = 1.
    EXPECT_NEAR(IslandMigrationProbabilistic::combine(1.0, 0.0, 0.0, 0.0, 1.0), 0.2, 1e-12);
    EXPECT_NEAR(IslandMigrationProbabilistic::combine(1.0, 0.0, 0.0, 1.0, 1.0), 0.7, 1e-12);
}

TEST(ProbabilisticMigrationTest, ProbabilityIsBoundedAndProgressComesFromGenerations) {
    const logging::ScopedQuiet quiet_guard(true);
    std::vector<HomogeneousIsland> islands;
    islands.push_back(make_island(GWO));
    islands.push_back(make_island(WOA));
    for (auto &island : islands) {
        island.run(true);
    }
    const auto problem = BenchmarkFunctionFactory::create(SPHERE);
    IslandMigrationProbabilistic policy(problem->lowerbound(), problem->upperbound(), 0.6);

    policy.prepare_migration(islands, 30, 60);
    EXPECT_DOUBLE_EQ(policy.progress(), 0.5);
    for (size_t i = 0; i < 2; ++i) {
        const double p = policy.migration_probability(islands[i], islands[1 - i]);
        EXPECT_GE(p, 0.0);
        EXPECT_LE(p, 0.6);
    }
    // An island never gains fitness from itself, and its best lies inside its own population.
    const double self = policy.migration_probability(islands[0], islands[0]);
    EXPECT_LE(self, 0.6 * (0.30 + 0.25));

    EXPECT_THROW(IslandMigrationProbabilistic({0.0}, {1.0}, 0.0), std::invalid_argument);
    EXPECT_THROW(IslandMigrationProbabilistic({1.0}, {1.0}, 0.6), std::invalid_argument);
}

TEST(SelectionBestTest, SendsTheBestOfEachPool) {
    const vector<vector<double>> pop_a{{1.0}, {2.0}, {3.0}};
    const vector<double> fit_a{5.0, 1.0, 9.0};
    const vector<vector<double>> pop_b{{7.0}, {8.0}};
    const vector<double> fit_b{-2.0, 4.0};
    SelectionBest selection;
    const auto [migrants, fitness] = selection.apply_pools({{&pop_a, &fit_a}, {&pop_b, &fit_b}});
    ASSERT_EQ(migrants.size(), 2U);
    EXPECT_EQ(migrants[0], vector<double>{2.0});
    EXPECT_EQ(migrants[1], vector<double>{7.0});
    EXPECT_EQ(fitness, (vector<double>{1.0, -2.0}));
}

TEST(ReplaceWorstIfBetterTest, OnlyAcceptsImprovingMigrants) {
    const logging::ScopedQuiet quiet_guard(true);
    auto island = make_island(GWO);
    island.run(true);
    const auto before = island.optimizer_->get_population_view().fitness;
    const size_t dim = island.optimizer_->get_population_view().positions.front().size();

    const vector<vector<double>> migrants{vector<double>(dim, 0.0), vector<double>(dim, 1.0)};
    const vector<double> migrant_fitness{1e300, 0.0}; // the bad one first, to check ordering
    ReplaceWorstIfBetter replace;
    replace.apply(island, migrants, migrant_fitness);

    const auto &after = island.optimizer_->get_population_view().fitness;
    ASSERT_EQ(after.size(), before.size());
    EXPECT_EQ(std::ranges::count(after, 1e300), 0);
    EXPECT_EQ(std::ranges::count(after, 0.0), 1);
    EXPECT_EQ(*std::ranges::min_element(after), 0.0);
    // Exactly one resident (the worst) changed.
    size_t changed = 0;
    for (size_t i = 0; i < after.size(); ++i) {
        changed += after[i] != before[i] ? 1U : 0U;
    }
    EXPECT_EQ(changed, 1U);
}

TEST(IslandMigrationPolicyTest, RunnerWithProbabilisticPolicyCompletes) {
    const logging::ScopedQuiet quiet_guard(true);
    std::vector<HomogeneousIsland> islands;
    islands.push_back(make_island(GWO));
    islands.push_back(make_island(WOA));
    islands.push_back(make_island(HO));
    const auto problem = BenchmarkFunctionFactory::create(SPHERE);

    auto manager = ParallelIslandManager(
        std::make_unique<TopologyCompleteGraph>(islands), std::make_unique<SelectionBest>(),
        std::make_unique<ReplaceWorstIfBetter>(), std::make_unique<ReconfigurationReconfigureNone>(),
        std::make_unique<ReconfigurationChoiceBest>(),
        std::make_unique<IslandMigrationProbabilistic>(problem->lowerbound(), problem->upperbound()));
    const size_t n_islands = islands.size();
    ParallelIslandRunner runner(n_islands, std::move(islands), 6, 1, 10);
    runner.set_manager(std::move(manager));
    EXPECT_NO_THROW(runner.run());
}

TEST(TopologyRingTest, LinksEachIslandToItsTwoRingNeighbors) {
    std::vector<HomogeneousIsland> islands;
    for (int i = 0; i < 5; ++i) {
        islands.push_back(make_island(GWO));
    }
    const TopologyRing ring(islands);
    for (size_t i = 0; i < 5; ++i) {
        auto neighbors = ring.get_neighbors(i);
        std::ranges::sort(neighbors);
        std::vector<size_t> expected{(i + 1) % 5, (i + 4) % 5};
        std::ranges::sort(expected);
        EXPECT_EQ(neighbors, expected);
    }

    islands.erase(islands.begin() + 2, islands.end());
    const TopologyRing pair(islands);
    EXPECT_EQ(pair.get_neighbors(0), std::vector<size_t>{1});
    EXPECT_EQ(pair.get_neighbors(1), std::vector<size_t>{0});
    islands.pop_back();
    const TopologyRing single(islands);
    EXPECT_TRUE(single.get_neighbors(0).empty());
}

} // namespace
