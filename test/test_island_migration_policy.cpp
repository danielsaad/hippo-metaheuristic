#include "benchmark/benchmark_function_factory.hpp"
#include "core/logging.hpp"
#include "core/optimizer_factory.hpp"
#include "parallel-islands/homogeneous_island.hpp"
#include "parallel-islands/parallel_island_manager.hpp"
#include "parallel-islands/parallel_island_runner.hpp"
#include "parallel-islands/policies.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <memory>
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

} // namespace
