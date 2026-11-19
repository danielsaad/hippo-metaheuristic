#include "shade/shade.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <print>
#include <random>
#include <stdexcept>

Shade::Shade(uint32_t n_agents, uint32_t max_iterations, std::unique_ptr<ProblemBase> objective_function)
    : OptimizerBase(n_agents, max_iterations, std::move(objective_function)),
      n_dimensions_(objective_function_->n_dimensions()), lower_bound_(objective_function_->lowerbound()),
      upper_bound_(objective_function_->upperbound()), memory_size_(n_agents) {
    if (n_agents_ < 4) {
        throw std::invalid_argument("SHADE needs at least 4 agents for current-to-pbest/1 mutation");
    }
    // Some problems store a single bound for all dimensions.
    lower_bound_.resize(n_dimensions_, lower_bound_.front());
    upper_bound_.resize(n_dimensions_, upper_bound_.front());
    reset_adaptation();
    std::print("Initialized SHADE with {} agents, max iterations: {} on a {}-dimensional problem\n",
               n_agents_, max_iterations_, n_dimensions_);
}

void
Shade::reset_adaptation() {
    archive_.clear();
    memory_cr_.assign(memory_size_, INITIAL_MEMORY_VALUE);
    memory_f_.assign(memory_size_, INITIAL_MEMORY_VALUE);
    memory_index_ = 0;
}

void
Shade::initialize_population() {
    population_.assign(n_agents_, std::vector<double>(n_dimensions_));
    fitness_.assign(n_agents_, 0.0);
    for (size_t i = 0; i < n_agents_; i++) {
        for (size_t j = 0; j < n_dimensions_; j++) {
            std::uniform_real_distribution<double> dist(lower_bound_[j], upper_bound_[j]);
            population_[i][j] = rng_.rnd(dist);
        }
        fitness_[i] = objective_function_->evaluate(population_[i]);
    }
    update_best_from_population();
}

std::tuple<std::vector<std::vector<double>>, std::vector<double>>
Shade::get_population_and_fitness() const {
    return {population_, fitness_};
}

void
Shade::set_population_with_fitness(const std::vector<std::vector<double>> &population,
                                   const std::vector<double> &fitness) {
    if (population.size() != fitness.size() || population.size() != n_agents_) {
        throw std::invalid_argument(
            "SHADE population and fitness sizes must match the configured population");
    }
    for (const auto &agent : population) {
        if (agent.size() != n_dimensions_) {
            throw std::invalid_argument("SHADE population agents must match the problem dimension");
        }
    }
    population_ = population;
    fitness_ = fitness;
    update_best_from_population();
}

std::unique_ptr<OptimizerBase>
Shade::clone() {
    return std::make_unique<Shade>(n_agents_, max_iterations_, objective_function_->clone());
}

void
Shade::run(bool initialize_flag) {
    std::print("Running SHADE with {} agents, max iterations: {}\n", n_agents_, max_iterations_);
    if (initialize_flag || population_.empty()) {
        reset_adaptation();
        initialize_population();
    }
    for (uint32_t it = 0; it < max_iterations_; it++) {
        evolve_one_generation();
        convergence_curve_[it] = best_fitness_;
    }
}

size_t
Shade::random_index(size_t n) {
    std::uniform_int_distribution<size_t> dist(0, n - 1);
    return rng_.rnd(dist);
}

double
Shade::sample_crossover_rate(double memory_value) {
    std::normal_distribution<double> dist(memory_value, PARAMETER_SPREAD);
    return std::clamp(rng_.rnd(dist), 0.0, 1.0);
}

double
Shade::sample_scale_factor(double memory_value) {
    std::cauchy_distribution<double> dist(memory_value, PARAMETER_SPREAD);
    double scale_factor = 0.0;
    while (scale_factor <= 0.0) {
        scale_factor = rng_.rnd(dist);
    }
    return std::min(scale_factor, 1.0);
}

void
Shade::evolve_one_generation() {
    // Rank agents by fitness to draw pbest from the top p fraction.
    std::vector<size_t> ranking(n_agents_);
    std::iota(ranking.begin(), ranking.end(), 0);
    std::ranges::sort(ranking, {}, [&](size_t i) { return fitness_[i]; });

    const double min_pbest_rate = 2.0 / n_agents_;
    std::uniform_real_distribution<double> pbest_rate_dist(min_pbest_rate,
                                                           std::max(min_pbest_rate, MAX_PBEST_RATE));
    std::uniform_real_distribution<double> unit_dist(0.0, 1.0);

    std::vector<std::vector<double>> trials(n_agents_, std::vector<double>(n_dimensions_));
    std::vector<double> crossover_rates(n_agents_);
    std::vector<double> scale_factors(n_agents_);

    for (size_t i = 0; i < n_agents_; i++) {
        const size_t memory_slot = random_index(memory_size_);
        crossover_rates[i] = sample_crossover_rate(memory_cr_[memory_slot]);
        scale_factors[i] = sample_scale_factor(memory_f_[memory_slot]);
        const double scale_factor = scale_factors[i];

        const auto n_best = std::max<size_t>(2, std::llround(rng_.rnd(pbest_rate_dist) * n_agents_));
        const auto &pbest = population_[ranking[random_index(std::min<size_t>(n_best, n_agents_))]];

        size_t r1 = 0;
        do {
            r1 = random_index(n_agents_);
        } while (r1 == i);
        // r2 is drawn from the union of population and archive.
        size_t r2 = 0;
        do {
            r2 = random_index(n_agents_ + archive_.size());
        } while (r2 == i || r2 == r1);
        const auto &x_r1 = population_[r1];
        const auto &x_r2 = r2 < n_agents_ ? population_[r2] : archive_[r2 - n_agents_];

        const auto &x_i = population_[i];
        const size_t forced_dimension = random_index(n_dimensions_);
        for (size_t j = 0; j < n_dimensions_; j++) {
            if (j == forced_dimension || rng_.rnd(unit_dist) < crossover_rates[i]) {
                double mutant =
                    x_i[j] + scale_factor * (pbest[j] - x_i[j]) + scale_factor * (x_r1[j] - x_r2[j]);
                // Bound handling from the SHADE paper: move halfway between parent and bound.
                if (mutant < lower_bound_[j]) {
                    mutant = (lower_bound_[j] + x_i[j]) / 2.0;
                } else if (mutant > upper_bound_[j]) {
                    mutant = (upper_bound_[j] + x_i[j]) / 2.0;
                }
                trials[i][j] = mutant;
            } else {
                trials[i][j] = x_i[j];
            }
        }
    }

    std::vector<double> successful_cr;
    std::vector<double> successful_f;
    std::vector<double> improvements;
    for (size_t i = 0; i < n_agents_; i++) {
        const double trial_fitness = objective_function_->evaluate(trials[i]);
        if (trial_fitness <= fitness_[i]) {
            if (trial_fitness < fitness_[i]) {
                archive_.push_back(population_[i]);
                successful_cr.push_back(crossover_rates[i]);
                successful_f.push_back(scale_factors[i]);
                improvements.push_back(fitness_[i] - trial_fitness);
            }
            population_[i] = std::move(trials[i]);
            fitness_[i] = trial_fitness;
        }
    }
    // Keep the archive no larger than the population by removing random members.
    while (archive_.size() > n_agents_) {
        const size_t removed = random_index(archive_.size());
        archive_[removed] = std::move(archive_.back());
        archive_.pop_back();
    }
    update_memory(successful_cr, successful_f, improvements);
    update_best_from_population();
}

void
Shade::update_memory(const std::vector<double> &successful_cr, const std::vector<double> &successful_f,
                     const std::vector<double> &improvements) {
    if (successful_cr.empty()) {
        return;
    }
    const double total_improvement = std::accumulate(improvements.begin(), improvements.end(), 0.0);
    if (!(total_improvement > 0.0)) {
        return;
    }
    double weighted_cr = 0.0;
    double weighted_f_squared = 0.0;
    double weighted_f = 0.0;
    for (size_t k = 0; k < successful_cr.size(); k++) {
        const double weight = improvements[k] / total_improvement;
        weighted_cr += weight * successful_cr[k];
        weighted_f_squared += weight * successful_f[k] * successful_f[k];
        weighted_f += weight * successful_f[k];
    }
    memory_cr_[memory_index_] = weighted_cr;
    // Weighted Lehmer mean for F.
    memory_f_[memory_index_] = weighted_f_squared / weighted_f;
    memory_index_ = (memory_index_ + 1) % memory_size_;
}

void
Shade::update_best_from_population() {
    const auto best = std::ranges::min_element(fitness_);
    if (best != fitness_.end()) {
        update_best_solution(population_[std::distance(fitness_.begin(), best)], *best);
    }
}
