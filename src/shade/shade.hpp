#ifndef SHADE_HPP
#define SHADE_HPP

#include "core/optimizer.hpp"
#include "core/optimizer_factory.hpp"
#include "core/problem.hpp"
#include "random/random_gen.hpp"
#include <cstdint>
#include <memory>
#include <tuple>
#include <vector>

/**
 * @brief Success-History based Adaptive Differential Evolution (SHADE).
 *
 * Tanabe, R. and Fukunaga, A. "Success-history based parameter adaptation for
 * differential evolution", IEEE CEC 2013. Each iteration is one DE generation:
 * current-to-pbest/1 mutation with an external archive, binomial crossover, and
 * one-to-one greedy selection. The scale factor F and crossover rate CR of each
 * trial vector are sampled around entries of a historical memory that is updated
 * from the successful parameters of every generation.
 *
 * The memory and archive persist across calls to run(false), so adaptation continues
 * between island generations; run(true) resets them together with the population.
 */
class Shade : public OptimizerBase {
  public:
    Shade(uint32_t n_agents, uint32_t max_iterations, std::unique_ptr<ProblemBase> objective_function);

    int
    get_optimizer_id() const override {
        return SHADE;
    }

    std::tuple<std::vector<std::vector<double>>, std::vector<double>>
    get_population_and_fitness() const override;

    PopulationView
    get_population_view() const override;

    void
    set_population_with_fitness(const std::vector<std::vector<double>> &population,
                                const std::vector<double> &fitness) override;

    void
    replace_individuals(std::span<const size_t> indices,
                        const std::vector<std::vector<double>> &migrants,
                        std::span<const double> migrant_fitness) override;

    std::unique_ptr<OptimizerBase>
    clone() override;

    void
    run(bool initialize_flag = true) override;

  private:
    static constexpr double INITIAL_MEMORY_VALUE = 0.5;
    static constexpr double PARAMETER_SPREAD = 0.1;
    static constexpr double MAX_PBEST_RATE = 0.2;

    uint32_t n_dimensions_;
    std::vector<double> lower_bound_;
    std::vector<double> upper_bound_;
    std::vector<std::vector<double>> population_;
    std::vector<double> fitness_;
    std::vector<std::vector<double>> archive_;
    size_t memory_size_;
    std::vector<double> memory_cr_;
    std::vector<double> memory_f_;
    size_t memory_index_ = 0;
    std::vector<size_t> ranking_;
    std::vector<std::vector<double>> trials_;
    std::vector<double> crossover_rates_;
    std::vector<double> scale_factors_;
    std::vector<double> successful_cr_;
    std::vector<double> successful_f_;
    std::vector<double> improvements_;
    random_gen::Rng rng_;

    void
    initialize_population();
    void
    reset_adaptation();
    void
    evolve_one_generation();
    double
    sample_crossover_rate(double memory_value);
    double
    sample_scale_factor(double memory_value);
    size_t
    random_index(size_t n);
    void
    update_memory(const std::vector<double> &successful_cr, const std::vector<double> &successful_f,
                  const std::vector<double> &improvements);
    void
    update_best_from_population();
};

#endif // SHADE_HPP
