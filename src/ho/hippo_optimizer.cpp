#include "ho/hippo_optimizer.hpp"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <type_traits>

HippoOptimizer::HippoOptimizer(uint32_t n_hippo, uint32_t max_iterations,
                               std::unique_ptr<ProblemBase> objective_function)
    : OptimizerBase(n_hippo, max_iterations, std::move(objective_function)), n_hippo(n_hippo) {
    configure();
}

void
HippoOptimizer::run(bool initialize_flag) {
    if (initialize_flag) {
        initialize();
    }
    // std::cout << "Running HippoOptimizer...\n"
    //           << max_iterations_ << " iterations, " << n_hippo << " hippos, " << n_dimensions_
    //           << " dimensions.\n";
    vector<double> best_global = best_solution_;
    double fbest_global = best_fitness_;
    // main loop
    for (uint32_t t = 0; t < max_iterations_; t++) {
        double fbest;
        uint32_t best_idx;
        // get best solution
        auto it = std::min_element(fitness_vector.begin(), fitness_vector.end());
        fbest = *it;
        best_idx = std::distance(fitness_vector.begin(), it);
        if (fbest < fbest_global) {
            fbest_global = fbest;
            best_global = population[best_idx];
        }
        explore(best_idx, t);
        defend();
        escape(t);
        update_best_solution(best_global, fbest_global);
    }
    auto best = std::ranges::min_element(fitness_vector);
    if (best != fitness_vector.end()) {
        update_best_solution(population[std::distance(fitness_vector.begin(), best)], *best);
    }
}

std::tuple<std::vector<vector<double>>, vector<double>>
HippoOptimizer::get_population_and_fitness() const {
    return make_tuple(population, fitness_vector);
}

PopulationView
HippoOptimizer::get_population_view() const {
    return PopulationView{population, fitness_vector};
}

void
HippoOptimizer::set_population_with_fitness(const std::vector<std::vector<double>> &population,
                                            const std::vector<double> &fitness) {
    if (population.size() != fitness.size() || population.size() != n_hippo) {
        throw std::invalid_argument("HO population and fitness sizes must match the configured population");
    }
    for (const auto &agent : population) {
        if (agent.size() != n_dimensions_) {
            throw std::invalid_argument("HO population agents must match the problem dimension");
        }
    }
    this->population = population;
    this->fitness_vector = fitness;
    auto best = std::min_element(fitness.begin(), fitness.end());
    if (best != fitness.end()) {
        update_best_solution(population[std::distance(fitness.begin(), best)], *best);
    }
}

void
HippoOptimizer::replace_individuals(std::span<const size_t> indices,
                                    const std::vector<std::vector<double>> &migrants,
                                    std::span<const double> migrant_fitness) {
    const size_t count = std::min({indices.size(), migrants.size(), migrant_fitness.size()});
    for (size_t k = 0; k < count; ++k) {
        const size_t idx = indices[k];
        population[idx] = migrants[k];
        fitness_vector[idx] = migrant_fitness[k];
        update_best_solution(population[idx], migrant_fitness[k]);
    }
}

std::unique_ptr<OptimizerBase>
HippoOptimizer::clone() {
    return std::make_unique<HippoOptimizer>(n_hippo, max_iterations_, objective_function_->clone());
}

void
HippoOptimizer::configure() {
    lowerbound_vector = objective_function_->lowerbound();
    upperbound_vector = objective_function_->upperbound();
    n_hippo = n_agents_;
    n_dimensions_ = objective_function_->n_dimensions();
    levy_sigma_u_ = levy_sigma_u(1.5);

    dominant_hippo_.resize(n_dimensions_);
    group_mean_.resize(n_dimensions_);
    candidate_p1_.resize(n_dimensions_);
    candidate_p2_.resize(n_dimensions_);
    predator_.resize(n_dimensions_);
    distance_to_leader_.resize(n_dimensions_);
    candidate_p3_.resize(n_dimensions_);
    levy_scratch_.resize(n_dimensions_);
    candidate_p4_.resize(n_dimensions_);
    perm_scratch_.resize(n_hippo);
    std::iota(perm_scratch_.begin(), perm_scratch_.end(), 0U);
}

/**
 * @brief  Initialize hippo positions within per-dimension bounds and evaluate fitness.
 **/
void
HippoOptimizer::initialize() {
    population = vector<vector<double>>(n_hippo, vector<double>(n_dimensions_));
    fitness_vector.resize(n_hippo);
    for (uint32_t i = 0; i < n_hippo; i++) {
        for (uint32_t j = 0; j < n_dimensions_; j++) {
            population[i][j] =
                lowerbound_vector[j] + rng_.uniform01() * (upperbound_vector[j] - lowerbound_vector[j]);
        }
        fitness_vector[i] = objective_function_->evaluate(population[i]);
    }
}

/**
 * @brief  Phase 1 of the optimization. Update hippos positions in the river or pond.
 * @param  best_idx index of the best hippo
 * @param iteration currenct iteration
 **/

void
HippoOptimizer::explore(uint32_t best_idx, uint32_t iteration) {
    // Phase 1: exploration. Update hippos positions in the river or pond
    std::copy(population[best_idx].begin(), population[best_idx].end(), dominant_hippo_.begin());

    const double t = max_iterations_ > 1
                         ? std::exp(-static_cast<double>(iteration) / static_cast<double>(max_iterations_ - 1))
                         : 1.0;

    auto compute_alfa_component = [&](int alfa_idx, int r1, int r2, int ip1_0, int ip1_1,
                                      double scalar_alfa) -> double {
        switch (alfa_idx) {
        case 0:
            return r2 * rng_.uniform01() + (1 - ip1_0);
        case 1:
            return 2.0 * rng_.uniform01() - 1.0;
        case 2:
            return rng_.uniform01();
        case 3:
            return r1 * rng_.uniform01() + (1 - ip1_1);
        default:
            return scalar_alfa;
        }
    };

    for (uint32_t i = 0; i < n_hippo / 2; i++) {
        const int r1 = rng_.uniform_int(1, 2);
        const int r2 = rng_.uniform_int(1, 2);
        const int ip1_0 = rng_.uniform_int(0, 1);
        const int ip1_1 = rng_.uniform_int(0, 1);
        const size_t rand_group_n = 1 + rng_.uniform_index(n_hippo);
        rng_.partial_shuffle(perm_scratch_, rand_group_n);

        // Mean of random group in cache-friendly (hippo outer, dimension inner) order
        if (rand_group_n > 1) {
            std::fill(group_mean_.begin(), group_mean_.end(), 0.0);
            for (size_t g = 0; g < rand_group_n; ++g) {
                const auto &member = population[perm_scratch_[g]];
                for (uint32_t j = 0; j < n_dimensions_; ++j) {
                    group_mean_[j] += member[j];
                }
            }
            const double inv_group_n = 1.0 / static_cast<double>(rand_group_n);
            for (uint32_t j = 0; j < n_dimensions_; ++j) {
                group_mean_[j] *= inv_group_n;
            }
        } else {
            const auto &member = population[perm_scratch_[0]];
            std::copy(member.begin(), member.end(), group_mean_.begin());
        }

        const auto &cur = population[i];
        const double r = rng_.uniform01();
        for (uint32_t j = 0; j < n_dimensions_; ++j) {
            const double val = cur[j] + r * (dominant_hippo_[j] - r1 * cur[j]);
            candidate_p1_[j] = std::clamp(val, lowerbound_vector[j], upperbound_vector[j]);
        }

        if (t > 0.6) {
            const int alfa_idx = rng_.uniform_int(0, 4);
            const double scalar_alfa = alfa_idx == 4 ? rng_.uniform01() : 0.0;
            for (uint32_t j = 0; j < n_dimensions_; ++j) {
                const double alfa_j = compute_alfa_component(alfa_idx, r1, r2, ip1_0, ip1_1, scalar_alfa);
                const double val = cur[j] + alfa_j * (dominant_hippo_[j] - r2 * group_mean_[j]);
                candidate_p2_[j] = std::clamp(val, lowerbound_vector[j], upperbound_vector[j]);
            }
        } else if (rng_.uniform01() < 0.5) {
            const int alfa_idx = rng_.uniform_int(0, 4);
            const double scalar_alfa = alfa_idx == 4 ? rng_.uniform01() : 0.0;
            for (uint32_t j = 0; j < n_dimensions_; ++j) {
                const double alfa_j = compute_alfa_component(alfa_idx, r1, r2, ip1_0, ip1_1, scalar_alfa);
                const double val = cur[j] + alfa_j * (group_mean_[j] - dominant_hippo_[j]);
                candidate_p2_[j] = std::clamp(val, lowerbound_vector[j], upperbound_vector[j]);
            }
        } else {
            const double rand_pos = rng_.uniform01();
            for (uint32_t j = 0; j < n_dimensions_; ++j) {
                const double val =
                    lowerbound_vector[j] + rand_pos * (upperbound_vector[j] - lowerbound_vector[j]);
                candidate_p2_[j] = std::clamp(val, lowerbound_vector[j], upperbound_vector[j]);
            }
        }

        const double fitness_p1 = objective_function_->evaluate(candidate_p1_);
        if (fitness_p1 < fitness_vector[i]) {
            std::swap(population[i], candidate_p1_);
            fitness_vector[i] = fitness_p1;
        }
        const double fitness_p2 = objective_function_->evaluate(candidate_p2_);
        if (fitness_p2 < fitness_vector[i]) {
            std::swap(population[i], candidate_p2_);
            fitness_vector[i] = fitness_p2;
        }
    }
}

/**
 * @brief  Phase 2 of the optimization. Defend against predators.
 *
 */
void
HippoOptimizer::defend() {
    constexpr double two_pi = 2.0 * std::numbers::pi;

    for (size_t i = n_hippo / 2; i < n_hippo; i++) {
        levy_step(levy_scratch_, 1.5, levy_sigma_u_, 0.05, rng_);

        const double r = rng_.uniform01();
        for (uint32_t j = 0; j < n_dimensions_; ++j) {
            predator_[j] = lowerbound_vector[j] + r * (upperbound_vector[j] - lowerbound_vector[j]);
        }
        const double fitness_hl = objective_function_->evaluate(predator_);

        const auto &cur = population[i];
        for (uint32_t j = 0; j < n_dimensions_; ++j) {
            distance_to_leader_[j] = std::abs(predator_[j] - cur[j]);
        }

        const double b = rng_.uniform(2.0, 4.0);
        const double c = rng_.uniform(1.0, 1.5);
        const double d = rng_.uniform(2.0, 3.0);
        const double l = rng_.uniform(-two_pi, two_pi);
        const double factor = b / (c - d * std::cos(l));

        if (fitness_vector[i] > fitness_hl) {
            for (uint32_t j = 0; j < n_dimensions_; ++j) {
                const double val = levy_scratch_[j] * predator_[j] + factor / distance_to_leader_[j];
                candidate_p3_[j] = std::clamp(val, lowerbound_vector[j], upperbound_vector[j]);
            }
        } else {
            for (uint32_t j = 0; j < n_dimensions_; ++j) {
                const double val = levy_scratch_[j] * predator_[j] +
                                   factor / (2.0 * distance_to_leader_[j] + rng_.uniform01());
                candidate_p3_[j] = std::clamp(val, lowerbound_vector[j], upperbound_vector[j]);
            }
        }

        const double fitness_p3 = objective_function_->evaluate(candidate_p3_);
        if (fitness_p3 < fitness_vector[i]) {
            std::swap(population[i], candidate_p3_);
            fitness_vector[i] = fitness_p3;
        }
    }
}

void
HippoOptimizer::escape(uint32_t iteration) {
    const double inv_iter = 1.0 / static_cast<double>(iteration + 1);
    std::normal_distribution<double> normal_dist(0.0, 1.0);

    for (size_t i = 0; i < n_hippo; ++i) {
        const auto &cur = population[i];
        const int idx = rng_.uniform_int(0, 2);

        if (idx == 0) {
            for (uint32_t j = 0; j < n_dimensions_; ++j) {
                const double d_j = 2.0 * rng_.uniform01() - 1.0;
                const double step =
                    inv_iter * (lowerbound_vector[j] + d_j * (upperbound_vector[j] - lowerbound_vector[j]));
                const double val = cur[j] + rng_.uniform01() * step;
                candidate_p4_[j] = std::clamp(val, lowerbound_vector[j], upperbound_vector[j]);
            }
        } else {
            const double d_scalar = (idx == 1) ? rng_.rnd(normal_dist) : rng_.uniform01();
            for (uint32_t j = 0; j < n_dimensions_; ++j) {
                const double step =
                    inv_iter * (lowerbound_vector[j] + d_scalar * (upperbound_vector[j] - lowerbound_vector[j]));
                const double val = cur[j] + rng_.uniform01() * step;
                candidate_p4_[j] = std::clamp(val, lowerbound_vector[j], upperbound_vector[j]);
            }
        }

        const double fitness_p4 = objective_function_->evaluate(candidate_p4_);
        if (fitness_p4 < fitness_vector[i]) {
            std::swap(population[i], candidate_p4_);
            fitness_vector[i] = fitness_p4;
        }
    }
}
