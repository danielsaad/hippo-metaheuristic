#ifndef POLICIES_HPP
#define POLICIES_HPP

// Island migration eligibility
#include "island_migration_allow_all.hpp"
#include "island_migration_different_optimizer.hpp"
#include "island_migration_policy_interface.hpp"
#include "island_migration_probabilistic.hpp"

// Choice of reconfiguration
#include "reconfiguration_choice_best.hpp"
#include "reconfiguration_choice_diversity.hpp"
#include "reconfiguration_choice_policy.hpp"
#include "reconfiguration_choice_random.hpp"
#include "reconfiguration_choice_worst.hpp"

// Reconfiguration of the islands
#include "reconfiguration_policy_interface.hpp"
#include "reconfiguration_reconfigure_none.hpp"
#include "reconfiguration_reconfigure_stagnated.hpp"

// Replacement of individuals in the island
#include "replace_policy_interface.hpp"
#include "replace_worst.hpp"
#include "replace_worst_if_better.hpp"

// Selection of individuals to migrate
#include "selection_best.hpp"
#include "selection_bwr.hpp"
#include "selection_policy_interface.hpp"

// Topology
#include "topology_complete_graph.hpp"
#include "topology_complete_k_partite_graph.hpp"
#include "topology_complete_tree.hpp"
#include "topology_policy_interface.hpp"
#include "topology_ring.hpp"

#endif