#ifndef TOPOLOGY_RING_HPP
#define TOPOLOGY_RING_HPP
#include "parallel-islands/homogeneous_island.hpp"
#include "parallel-islands/topology_policy_interface.hpp"

/**
 * @brief Bidirectional ring: island i exchanges migrants with islands i - 1 and i + 1 (mod n).
 *
 * Islands are placed on the ring in their storage order, which the application shuffles. With two
 * islands each has a single neighbour; a single island has none.
 */
class TopologyRing : public TopologyPolicyInterface {
  public:
    TopologyRing(const vector<HomogeneousIsland> &islands);
    void configure_topology(const vector<HomogeneousIsland> &islands) override;
};

#endif // TOPOLOGY_RING_HPP
