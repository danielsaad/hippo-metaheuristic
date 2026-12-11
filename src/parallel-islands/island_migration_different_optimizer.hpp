#ifndef ISLAND_MIGRATION_DIFFERENT_OPTIMIZER_HPP
#define ISLAND_MIGRATION_DIFFERENT_OPTIMIZER_HPP

#include "parallel-islands/island_migration_policy_interface.hpp"

/**
 * @brief Migration policy that disallows migrating individuals between islands
 * that currently run the same optimizer type.
 */
class IslandMigrationDifferentOptimizer : public IslandMigrationPolicyInterface {
  public:
    IslandMigrationDifferentOptimizer() = default;
    ~IslandMigrationDifferentOptimizer() override = default;

    bool should_migrate(const HomogeneousIsland &source,
                        const HomogeneousIsland &destination) const override {
        return source.optimizer_->get_optimizer_id() != destination.optimizer_->get_optimizer_id();
    }
};

#endif // ISLAND_MIGRATION_DIFFERENT_OPTIMIZER_HPP
