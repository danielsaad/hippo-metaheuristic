#ifndef ISLAND_MIGRATION_ALLOW_ALL_HPP
#define ISLAND_MIGRATION_ALLOW_ALL_HPP

#include "parallel-islands/island_migration_policy_interface.hpp"

/**
 * @brief Default migration policy that allows migration between any pair of neighboring islands.
 */
class IslandMigrationAllowAll : public IslandMigrationPolicyInterface {
  public:
    IslandMigrationAllowAll() = default;
    ~IslandMigrationAllowAll() override = default;

    bool should_migrate(const HomogeneousIsland &, const HomogeneousIsland &) const override { return true; }
};

#endif // ISLAND_MIGRATION_ALLOW_ALL_HPP
