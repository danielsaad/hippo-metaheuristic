#include "ho/hippo_optimizer.hpp"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <type_traits>

namespace {
template <typename T>
T uniform_draw(random_gen::Rng &rng, T lower, T upper) {
    using Distribution = std::conditional_t<std::is_integral_v<T>, std::uniform_int_distribution<T>,
                                            std::uniform_real_distribution<T>>;
    auto distribution = Distribution(lower, upper);
    return rng.rnd(distribution);
}

template <typename T>
std::vector<T> uniform_vector(random_gen::Rng &rng, size_t size, T lower, T upper) {
    using Distribution = std::conditional_t<std::is_integral_v<T>, std::uniform_int_distribution<T>,
                                            std::uniform_real_distribution<T>>;
    auto distribution = Distribution(lower, upper);
    return rng.vector<T>(size, distribution);
}

std::vector<int> random_permutation(random_gen::Rng &rng, uint32_t size, int count) {
    std::vector<int> permutation(size);
    std::iota(permutation.begin(), permutation.end(), 0);
    rng.shuffle(permutation);
    permutation.resize(count);
    return permutation;
}
} // namespace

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
    std::tuple<std::tuple<std::vector<double>, double>> population_with_fitness;
    return make_tuple(population, fitness_vector);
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

std::unique_ptr<OptimizerBase>
HippoOptimizer::clone() {
    return std::make_unique<HippoOptimizer>(n_hippo, max_iterations_, objective_function_->clone());
}

void
HippoOptimizer::configure() {
    lowerbound_ = objective_function_->lowerbound()[0]; // Assuming all dimensions have the same bounds
    upperbound_ = objective_function_->upperbound()[0];
    n_hippo = n_agents_;
    n_dimensions_ = objective_function_->n_dimensions();
    fitness_function = [this](const vector<double> &x) { return objective_function_->evaluate(x); };
    lowerbound_vector.resize(n_dimensions_, lowerbound_);
    upperbound_vector.resize(n_dimensions_, upperbound_);
}

/**
 * @brief  Phase 1 of the optimization. Update hippos positions in the river or pond.
 * @param  best_idx index of the best hippo
 * @param iteration currenct iteration
 **/
void
HippoOptimizer::initialize() {
    population = vector<vector<double>>(n_hippo, vector<double>(n_dimensions_));
    auto uniform_distribution = std::uniform_real_distribution<double>(0, 1);
    for (uint32_t j = 0; j < n_dimensions_; j++) {
        auto rand_column = rng_.matrix<double>(n_hippo, 1, uniform_distribution);
        for (uint32_t i = 0; i < n_hippo; i++) {
            population[i][j] =
                lowerbound_vector[j] + rand_column[i][0] * (upperbound_vector[j] - lowerbound_vector[j]);
        }
    }
    fitness_vector.resize(n_hippo);
    for (size_t i = 0; i < n_hippo; i++) {
        fitness_vector[i] = fitness_function(population[i]);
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
    auto dominant_hippo = population[best_idx];
    vector<vector<double>> population_p1(n_hippo, vector<double>(n_dimensions_));
    vector<vector<double>> population_p2(n_hippo, vector<double>(n_dimensions_));

    for (uint32_t i = 0; i < n_hippo / 2; i++) {
        auto r1 = uniform_draw<int>(rng_, 1, 2);
        auto r2 = uniform_draw<int>(rng_, 1, 2);
        auto ip1 = uniform_vector<int>(rng_, 2, 0, 1);
        auto rand_group_n = uniform_draw<int>(rng_, 1, static_cast<int>(n_hippo));
        auto rand_group = random_permutation(rng_, n_hippo, rand_group_n);

        // Mean of random group
        vector<double> mean(n_dimensions_, 0.0);
        if (rand_group_n > 1) {
            for (size_t k = 0; k < n_dimensions_; k++) {
                for (int j = 0; j < rand_group_n; j++) {
                    mean[k] += population[rand_group[j]][k];
                }
                mean[k] /= rand_group_n;
            }
        } else {
            mean = population[rand_group[0]];
        }
        vector<vector<double>> alfa_matrix(5);
        // Alfa 1
        alfa_matrix[0] = uniform_vector<double>(rng_, n_dimensions_, 0, 1);
        std::transform(alfa_matrix[0].begin(), alfa_matrix[0].end(), alfa_matrix[0].begin(),
                       [r2, ip1](double x) { return r2 * x + (1 - ip1[0]); });

        // Alfa 2
        alfa_matrix[1] = uniform_vector<double>(rng_, n_dimensions_, 0, 1);
        std::transform(alfa_matrix[1].begin(), alfa_matrix[1].end(), alfa_matrix[1].begin(),
                       [](double x) { return x * 2 - 1; });

        // Alfa 3
        alfa_matrix[2] = uniform_vector<double>(rng_, n_dimensions_, 0, 1);

        // Alfa 4
        alfa_matrix[3] = uniform_vector<double>(rng_, n_dimensions_, 0, 1);
        std::transform(alfa_matrix[3].begin(), alfa_matrix[3].end(), alfa_matrix[3].begin(),
                       [r1, ip1](double x) { return r1 * x + (1 - ip1[1]); });

        // Alfa 5
        alfa_matrix[4] = vector<double>(n_dimensions_, uniform_draw<double>(rng_, 0, 1));

        auto &alfa_a = alfa_matrix[uniform_draw<int>(rng_, 0, 4)];
        auto &alfa_b = alfa_matrix[uniform_draw<int>(rng_, 0, 4)];

        double r = uniform_draw<double>(rng_, 0, 1);
        for (size_t j = 0; j < population_p1[i].size(); j++) {
            population_p1[i][j] = population[i][j] + r * (dominant_hippo[j] - r1 * population[i][j]);
        }

        double t = std::exp((double)-iteration / (max_iterations_ - 1)); // 0-based indexing

        if (t > 0.6) {
            for (size_t j = 0; j < population_p2[i].size(); j++) {
                population_p2[i][j] = population[i][j] + alfa_a[j] * (dominant_hippo[j] - r2 * mean[j]);
            }
        } else if (uniform_draw<double>(rng_, 0, 1) < 0.5) {
            for (size_t j = 0; j < population_p2[i].size(); j++) {
                population_p2[i][j] = population[i][j] + alfa_b[j] * (mean[j] - dominant_hippo[j]);
            }
        } else {
            double res = (upperbound_ - lowerbound_) * uniform_draw<double>(rng_, 0, 1) + lowerbound_;
            for (size_t j = 0; j < population_p2[i].size(); j++) {
                population_p2[i][j] = res;
            }
        }

        for (size_t j = 0; j < population_p1[i].size(); j++) {
            population_p1[i][j] = std::min(std::max(population_p1[i][j], lowerbound_), upperbound_);
        }
        for (size_t j = 0; j < population_p2[i].size(); j++) {
            population_p2[i][j] = std::min(std::max(population_p2[i][j], lowerbound_), upperbound_);
        }
        auto fitness_p1 = fitness_function(population_p1[i]);
        if (fitness_p1 < fitness_vector[i]) {
            population[i] = population_p1[i];
            fitness_vector[i] = fitness_p1;
        }
        auto fitness_p2 = fitness_function(population_p2[i]);
        if (fitness_p2 < fitness_vector[i]) {
            population[i] = population_p2[i];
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
    const size_t n_defenders = n_hippo - n_hippo / 2;
    auto rl = levy(n_defenders, n_dimensions_, 1.5, rng_);
    std::for_each(rl.begin(), rl.end(), [](std::vector<double> &v) {
        std::for_each(v.begin(), v.end(), [](double &x) { x *= 0.05; });
    });

    for (size_t i = n_hippo / 2; i < n_hippo; i++) {
        vector<double> predator(n_dimensions_);
        double r = uniform_draw<double>(rng_, 0, 1);
        for (auto &p : predator) {
            p = lowerbound_ + r * (upperbound_ - lowerbound_);
        }
        auto fitness_hl = fitness_function(predator);
        vector<double> distance_to_leader(n_dimensions_);
        for (size_t j = 0; j < distance_to_leader.size(); j++) {
            distance_to_leader[j] = std::abs(predator[j] - population[i][j]);
        }
        auto b = uniform_draw<double>(rng_, 2, std::nextafter(4, std::numeric_limits<double>::max()));
        auto c = uniform_draw<double>(rng_, 1, std::nextafter(1.5, std::numeric_limits<double>::max()));
        auto d = uniform_draw<double>(rng_, 2, std::nextafter(3, std::numeric_limits<double>::max()));
        auto l = uniform_draw<double>(rng_, -2 * std::numbers::pi,
                                     std::nextafter(2 * std::numbers::pi, std::numeric_limits<double>::max()));
        vector<double> population_p3(n_dimensions_);
        const auto &levy_step = rl[i - n_hippo / 2];
        if (fitness_vector[i] > fitness_hl) {
            for (size_t j = 0; j < population_p3.size(); j++) {
                population_p3[j] =
                    levy_step[j] * predator[j] + (b / (c - d * std::cos(l))) * (1 / distance_to_leader[j]);
            }
        } else {
            auto r = uniform_vector<double>(rng_, n_dimensions_, 0, 1);
            for (size_t j = 0; j < population_p3.size(); j++) {
                population_p3[j] = levy_step[j] * predator[j] +
                                   (b / (c - d * std::cos(l))) * (1 / (2 * distance_to_leader[j] + r[j]));
            }
        }
        for (size_t j = 0; j < population_p3.size(); j++) {
            population_p3[j] = std::min(std::max(population_p3[j], lowerbound_), upperbound_);
        }
        double fitness_p3 = fitness_function(population_p3);
        if (fitness_p3 < fitness_vector[i]) {
            population[i] = population_p3;
            fitness_vector[i] = fitness_p3;
        }
    }
}

void
HippoOptimizer::escape(uint32_t iteration) {
    const uint32_t iteration_number = iteration + 1;
    for (size_t i = 0; i < n_hippo; i++) {
        vector<double> lo_local(n_dimensions_, lowerbound_ / iteration_number);
        vector<double> hi_local(n_dimensions_, upperbound_ / iteration_number);
        vector<vector<double>> alfa_matrix(3, vector<double>(n_dimensions_));
        alfa_matrix[0] = uniform_vector<double>(rng_, n_dimensions_, 0, 1);
        std::transform(alfa_matrix[0].begin(), alfa_matrix[0].end(), alfa_matrix[0].begin(),
                       [](double x) { return 2 * x - 1; });
        double r = uniform_draw<double>(rng_, 0, 1);
        alfa_matrix[2] = vector<double>(n_dimensions_, r);
        auto normal_distribution = std::normal_distribution<double>(0, 1);
        r = rng_.rnd(normal_distribution);
        alfa_matrix[1] = vector<double>(n_dimensions_, r);
        uint32_t idx = uniform_draw<int>(rng_, 0, 2);
        auto &d = alfa_matrix[idx];
        vector<double> population_p4(n_dimensions_);
        for (size_t j = 0; j < population_p4.size(); j++) {
            double r = uniform_draw<double>(rng_, 0, 1);
            population_p4[j] = population[i][j] + r * (lo_local[j] + d[j] * (hi_local[j] - lo_local[j]));
            population_p4[j] = std::min(std::max(population_p4[j], lowerbound_), upperbound_);
        }
        auto fitness_p4 = fitness_function(population_p4);
        if (fitness_p4 < fitness_vector[i]) {
            population[i] = population_p4;
            fitness_vector[i] = fitness_p4;
        }
    }
}
