#ifndef ISLAND_MIGRATION_POLICY_INTERFACE_HPP
#define ISLAND_MIGRATION_POLICY_INTERFACE_HPP

#include "parallel-islands/homogeneous_island.hpp"
#include <cstddef>
#include <vector>

/**
 * @brief Interface controlling whether individuals may migrate from a source island
 * to a destination island during a migration step.
 */
class IslandMigrationPolicyInterface {
  public:
    IslandMigrationPolicyInterface() = default;
    virtual ~IslandMigrationPolicyInterface() = default;

    /**
     * @brief Return true if individuals from source are allowed to migrate to destination.
     */
    virtual bool should_migrate(const HomogeneousIsland &source,
                                const HomogeneousIsland &destination) const = 0;

    /**
     * @brief Hook called once at the start of every migration step, before any should_migrate call.
     *
     * Stateful policies (e.g. the probabilistic one) use it to learn the search progress. The default
     * implementation does nothing.
     *
     * @param islands All islands of the archipelago.
     * @param generation The current generation.
     * @param total_generations The total number of generations of the run.
     */
    virtual void prepare_migration(const std::vector<HomogeneousIsland> & /*islands*/, size_t /*generation*/,
                                   size_t /*total_generations*/) {}
};

#endif // ISLAND_MIGRATION_POLICY_INTERFACE_HPP
