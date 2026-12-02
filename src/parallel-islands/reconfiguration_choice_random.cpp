#include "reconfiguration_choice_random.hpp"
#include <print>
#include <random>

std::unique_ptr<OptimizerBase>
ReconfigurationChoiceRandom::apply(const vector<HomogeneousIsland> &islands) {
    std::uniform_int_distribution<int> choice_dist(0, 2);
    switch (rng_.rnd(choice_dist)) {
    case 0:
        std::println("Random reconfiguration choice: best");
        return best_.apply(islands);
    case 1:
        std::println("Random reconfiguration choice: worst");
        return worst_.apply(islands);
    default:
        std::println("Random reconfiguration choice: diversity");
        return diversity_.apply(islands);
    }
}
