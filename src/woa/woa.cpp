#include "woa.hpp"
#include <algorithm>
#include <stdexcept>

void
Woa::initialize_population() {
    positions_.assign(n_agents_, std::vector<double>(n_dimensions_));
    for (size_t i = 0; i < n_agents_; i++) {
        for (size_t j = 0; j < n_dimensions_; j++) {
            positions_[i][j] = rng_.uniform(lower_bound_vector_[j], upper_bound_vector_[j]);
        }
    }
    fitness_values_ = std::vector<double>(n_agents_);
}

void
Woa::calculate_fitness() {
    for (size_t i = 0; i < positions_.size(); i++) {
        fitness_values_[i] = objective_function_->evaluate(positions_[i]);
    }
}

void
Woa::update_leader() {
    calculate_fitness();
    size_t best_idx = n_agents_;
    for (size_t i = 0; i < n_agents_; i++) {
        if (fitness_values_[i] < leader_score_) {
            leader_score_ = fitness_values_[i];
            best_idx = i;
        }
    }
    if (best_idx < n_agents_) {
        std::copy(positions_[best_idx].begin(), positions_[best_idx].end(), leader_pos_.begin());
    }
    update_best_solution(leader_pos_, leader_score_);
}

std::tuple<std::vector<std::vector<double>>, std::vector<double>>
Woa::get_population_and_fitness() const {
    return std::make_tuple(positions_, fitness_values_);
}

PopulationView
Woa::get_population_view() const {
    return PopulationView{positions_, fitness_values_};
}

std::unique_ptr<OptimizerBase>
Woa::clone() {
    return std::make_unique<Woa>(n_agents_, max_iterations_, objective_function_->clone());
}

void
Woa::set_population_with_fitness(const std::vector<std::vector<double>> &population,
                                 const std::vector<double> &fitness) {
    if (population.size() != fitness.size() || population.size() != n_agents_) {
        throw std::invalid_argument("WOA population and fitness sizes must match the configured population");
    }
    for (const auto &agent : population) {
        if (agent.size() != n_dimensions_) {
            throw std::invalid_argument("WOA population agents must match the problem dimension");
        }
    }
    positions_ = population;
    fitness_values_ = fitness;
    auto best = std::min_element(fitness.begin(), fitness.end());
    if (best != fitness.end() && *best < leader_score_) {
        auto index = std::distance(fitness.begin(), best);
        leader_score_ = *best;
        leader_pos_ = population[index];
    }
    update_best_solution(leader_pos_, leader_score_);
}

void
Woa::replace_individuals(std::span<const size_t> indices,
                         const std::vector<std::vector<double>> &migrants,
                         std::span<const double> migrant_fitness) {
    const size_t count = std::min({indices.size(), migrants.size(), migrant_fitness.size()});
    bool leader_updated = false;
    for (size_t k = 0; k < count; ++k) {
        const size_t idx = indices[k];
        positions_[idx] = migrants[k];
        fitness_values_[idx] = migrant_fitness[k];
        if (migrant_fitness[k] < leader_score_) {
            leader_score_ = migrant_fitness[k];
            leader_pos_ = positions_[idx];
            leader_updated = true;
        }
    }
    if (leader_updated) {
        update_best_solution(leader_pos_, leader_score_);
    }
}

void
Woa::run(bool initialize_flag) {
    logging::debug("Running WOA with {} agents, max iterations: {}", n_agents_, max_iterations_);
    if (initialize_flag) {
        initialize_population();
        update_leader();
    } else if (positions_.size() != n_agents_ or fitness_values_.size() != n_agents_) {
        throw std::logic_error("WOA must receive a complete population before run(false)");
    }

    constexpr double b = 1.0;
    constexpr double two_pi = 2.0 * std::numbers::pi;

    for (uint32_t it = 0; it < max_iterations_; it++) {
        const double a = 2.0 - static_cast<double>(it) * (2.0 / static_cast<double>(max_iterations_));
        for (size_t i = 0; i < n_agents_; i++) {
            auto &agent = positions_[i];
            const double p = rng_.uniform01();
            if (p < 0.5) {
                const double r1 = rng_.uniform01();
                const double r2 = rng_.uniform01();
                const double a_coef = 2.0 * a * r1 - a;
                const double c_coef = 2.0 * r2;
                if (std::abs(a_coef) >= 1.0) {
                    const size_t rnd_leader_idx = rng_.uniform_index(n_agents_);
                    const auto &x_rand = positions_[rnd_leader_idx];
                    for (size_t j = 0; j < n_dimensions_; j++) {
                        const double d_x_rand = std::abs(c_coef * x_rand[j] - agent[j]);
                        agent[j] = std::clamp(x_rand[j] - a_coef * d_x_rand, lower_bound_vector_[j],
                                              upper_bound_vector_[j]);
                    }
                } else {
                    for (size_t j = 0; j < n_dimensions_; j++) {
                        const double d_leader = std::abs(c_coef * leader_pos_[j] - agent[j]);
                        agent[j] = std::clamp(leader_pos_[j] - a_coef * d_leader, lower_bound_vector_[j],
                                              upper_bound_vector_[j]);
                    }
                }
            } else {
                const double l = rng_.uniform(-1.0, 1.0);
                const double spiral_factor = std::exp(b * l) * std::cos(l * two_pi);
                for (size_t j = 0; j < n_dimensions_; j++) {
                    const double distance_to_leader = std::abs(leader_pos_[j] - agent[j]);
                    agent[j] = std::clamp(distance_to_leader * spiral_factor + leader_pos_[j],
                                          lower_bound_vector_[j], upper_bound_vector_[j]);
                }
            }
        }

        update_leader();
        convergence_curve_[it] = leader_score_;
    }
}

void
Woa::configure() {
    n_dimensions_ = objective_function_->n_dimensions();
    lower_bound_vector_ = objective_function_->lowerbound();
    upper_bound_vector_ = objective_function_->upperbound();
    lower_bound_ = lower_bound_vector_[0];
    upper_bound_ = upper_bound_vector_[0];
    leader_pos_ = std::vector<double>(n_dimensions_, 0.0);
    leader_score_ = std::numeric_limits<double>::infinity();
    convergence_curve_ = std::vector<double>(max_iterations_, 0.0);
}

void
Woa::initialize() {
    initialize_population();
}

void
Woa::initialize(const std::vector<std::vector<double>> &migrated_solutions) {
    for (size_t i = 0; i < std::min(migrated_solutions.size(), positions_.size()); ++i) {
        auto solution = migrated_solutions[i];
        for (size_t j = 0; j < solution.size(); ++j) {
            solution[j] = std::clamp(solution[j], lower_bound_vector_[j], upper_bound_vector_[j]);
        }
        positions_[i] = solution;
        fitness_values_[i] = objective_function_->evaluate(solution);
    }
}
