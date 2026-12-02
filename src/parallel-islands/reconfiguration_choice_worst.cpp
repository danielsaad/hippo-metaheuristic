#include "reconfiguration_choice_worst.hpp"

std::unique_ptr<OptimizerBase>
ReconfigurationChoiceWorst::apply(const vector<HomogeneousIsland> &islands) {
    if (islands.empty()) {
        return nullptr;
    }
    const HomogeneousIsland *worst_island = &islands[0];
    for (size_t i = 1; i < islands.size(); i++) {
        if (islands[i].best_fitness_ > worst_island->best_fitness_) {
            worst_island = &islands[i];
        }
    }

    return worst_island->optimizer_->clone();
}
