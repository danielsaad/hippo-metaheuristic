#include "parallel-islands/topology_ring.hpp"

TopologyRing::TopologyRing(const vector<HomogeneousIsland> &islands) : TopologyPolicyInterface(islands) {
    configure_topology(islands);
}

void TopologyRing::configure_topology(const vector<HomogeneousIsland> &islands) {
    n_islands_ = islands.size();
    graph_.assign(n_islands_, {});
    if (n_islands_ < 2) {
        return;
    }
    for (size_t i = 0; i < n_islands_; ++i) {
        const size_t next = (i + 1) % n_islands_;
        const size_t previous = (i + n_islands_ - 1) % n_islands_;
        graph_[i].push_back(next);
        if (previous != next) {
            graph_[i].push_back(previous);
        }
    }
}
