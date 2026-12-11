#ifndef ISLAND_MIGRATION_POLICY_INTERFACE_HPP
#define ISLAND_MIGRATION_POLICY_INTERFACE_HPP

#include "parallel-islands/homogeneous_island.hpp"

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
};

#endif // ISLAND_MIGRATION_POLICY_INTERFACE_HPP
