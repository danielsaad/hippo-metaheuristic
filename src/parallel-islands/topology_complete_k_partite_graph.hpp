#ifndef TOPOLOGY_COMPLETE_K_PARTITE_GRAPH_HPP
#define TOPOLOGY_COMPLETE_K_PARTITE_GRAPH_HPP

#include "parallel-islands/topology_policy_interface.hpp"

class TopologyCompleteKPartiteGraph : public TopologyPolicyInterface {
  public:
    explicit TopologyCompleteKPartiteGraph(const vector<HomogeneousIsland> &islands);
    void
    configure_topology(const vector<HomogeneousIsland> &islands) override;
    bool
    on_reconfiguration(const vector<HomogeneousIsland> &islands) override;
};

#endif
