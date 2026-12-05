#include "parallel-islands/topology_complete_k_partite_graph.hpp"

TopologyCompleteKPartiteGraph::TopologyCompleteKPartiteGraph(const vector<HomogeneousIsland> &islands)
    : TopologyPolicyInterface(islands) {
    configure_topology(islands);
}

void
TopologyCompleteKPartiteGraph::configure_topology(const vector<HomogeneousIsland> &islands) {
    n_islands_ = islands.size();
    graph_.assign(n_islands_, {});
    for (size_t i = 0; i < n_islands_; ++i) {
        const int optimizer_i = islands[i].optimizer_->get_optimizer_id();
        for (size_t j = i + 1; j < n_islands_; ++j) {
            if (optimizer_i != islands[j].optimizer_->get_optimizer_id()) {
                graph_[i].push_back(j);
                graph_[j].push_back(i);
            }
        }
    }
}

bool
TopologyCompleteKPartiteGraph::on_reconfiguration(const vector<HomogeneousIsland> &islands) {
    configure_topology(islands);
    return true;
}
