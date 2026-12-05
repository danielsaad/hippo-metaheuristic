#include "reconfiguration_reconfigure_stagnated.hpp"
#include "parallel-islands/homogeneous_island.hpp"
#include <algorithm>
#include <numeric>

bool
ReconfigurationReconfigureStagnated::apply(HomogeneousIsland &island,
                                           std::unique_ptr<OptimizerBase> new_optimizer) {
    if (island.convergence_curve_.size() < n_last_generations_) {
        return false;
    }

    // double fitness_mean = std::accumulate(island.convergence_curve_.end() - n_last_generations,
    //                                       island.convergence_curve_.end(), 0.0) /
    //                       n_last_generations;

    // bool is_stagnated = 1.0 - (fitness_mean /island.best_fitness_) < EPS;

    const size_t n = island.convergence_curve_.size();
    const bool is_stagnated =
        island.convergence_curve_[n - n_last_generations_] - island.convergence_curve_[n - 1] < threshold_;
    if (is_stagnated) {
        const auto view = island.optimizer_->get_population_view();
        new_optimizer->set_population_with_fitness(view.positions, view.fitness);
        new_optimizer->update_best_solution(island.best_solution_, island.best_fitness_);
        new_optimizer->update_best_solution(island.optimizer_->best_solution(), island.optimizer_->best_fitness());
        island.set_optimizer(std::move(new_optimizer));
    }
    return is_stagnated;
}
