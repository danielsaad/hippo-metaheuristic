#include "reconfiguration_choice_random.hpp"
#include "core/logging.hpp"

std::unique_ptr<OptimizerBase>
ReconfigurationChoiceRandom::apply(const vector<HomogeneousIsland> &islands) {
    switch (rng_.uniform_int(0, 2)) {
    case 0:
        logging::info("Random reconfiguration choice: best");
        return best_.apply(islands);
    case 1:
        logging::info("Random reconfiguration choice: worst");
        return worst_.apply(islands);
    default:
        logging::info("Random reconfiguration choice: diversity");
        return diversity_.apply(islands);
    }
}
