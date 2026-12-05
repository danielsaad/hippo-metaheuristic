#ifndef GWO_HPP
#define GWO_HPP
#include "core/optimizer.hpp"
#include "core/optimizer_factory.hpp"
#include "random/random_gen.hpp"
#include <algorithm>
#include <limits>
#include <stdexcept>

class Gwo : public OptimizerBase {
  private:
    std::vector<std::vector<double>> population_;
    std::vector<double> alpha_pos_, beta_pos_, delta_pos_;
    double alpha_score_ = std::numeric_limits<double>::max();
    double beta_score_ = std::numeric_limits<double>::max();
    double delta_score_ = std::numeric_limits<double>::max();
    uint32_t n_dimension;
    std::vector<double> lowerbound_vector, upperbound_vector;
    std::vector<double> fitness_vector_;
    random_gen::Rng rng_;

  public:
    Gwo(uint32_t n_agents, uint32_t max_iterations, std::unique_ptr<ProblemBase> objective_function)
        : OptimizerBase(n_agents, max_iterations, std::move(objective_function)) {
        n_dimension = objective_function_->n_dimensions();
        lowerbound_vector = objective_function_->lowerbound();
        upperbound_vector = objective_function_->upperbound();
    }

    ~Gwo() = default;

    virtual int
    get_optimizer_id() const override {
        return GWO;
    }

    virtual void
    set_population_with_fitness(const std::vector<std::vector<double>> &population,
                                const std::vector<double> &fitness) override {
        if (population.size() != fitness.size()) {
            throw std::invalid_argument("GWO population and fitness sizes must match");
        }
        for (const auto &agent : population) {
            if (agent.size() != n_dimension) {
                throw std::invalid_argument("GWO population agents must match the problem dimension");
            }
        }
        n_agents_ = static_cast<uint32_t>(population.size());
        population_ = population;
        fitness_vector_ = fitness;
        alpha_score_ = beta_score_ = delta_score_ = std::numeric_limits<double>::max();
        alpha_pos_ = beta_pos_ = delta_pos_ = vector<double>(n_dimension, 0.0);
        update_leaders_from_fitness();
    }

    virtual std::tuple<std::vector<std::vector<double>>, std::vector<double>>
    get_population_and_fitness() const override {
        return std::make_tuple(population_, fitness_vector_);
    }

    PopulationView
    get_population_view() const override {
        return PopulationView{population_, fitness_vector_};
    }

    void
    replace_individuals(std::span<const size_t> indices,
                        const std::vector<std::vector<double>> &migrants,
                        std::span<const double> migrant_fitness) override {
        const size_t count = std::min({indices.size(), migrants.size(), migrant_fitness.size()});
        for (size_t k = 0; k < count; ++k) {
            const size_t idx = indices[k];
            population_[idx] = migrants[k];
            fitness_vector_[idx] = migrant_fitness[k];
        }
        update_leaders_from_fitness();
    }

    virtual std::unique_ptr<OptimizerBase>
    clone() override {
        return std::make_unique<Gwo>(n_agents_, max_iterations_, objective_function_->clone());
    }

    virtual void
    run(bool initialize_flag = true) override {
        if (initialize_flag) {
            initialize_population();
            evaluate_population();
        } else if (population_.size() != n_agents_ or fitness_vector_.size() != n_agents_) {
            throw std::logic_error("GWO must receive a complete population before run(false)");
        }

        for (uint32_t it = 0; it < max_iterations_; it++) {
            // a decreases linearly from 2 to 0
            const double a = 2.0 - static_cast<double>(it) * (2.0 / static_cast<double>(max_iterations_));
            for (uint32_t i = 0; i < n_agents_; i++) {
                auto &agent = population_[i];
                for (size_t j = 0; j < n_dimension; j++) {
                    const double x_j = agent[j];

                    const double r1_1 = rng_.uniform01();
                    const double r2_1 = rng_.uniform01();
                    const double A1 = 2.0 * a * r1_1 - a;
                    const double C1 = 2.0 * r2_1;
                    const double X1 = alpha_pos_[j] - A1 * std::abs(C1 * alpha_pos_[j] - x_j);

                    const double r1_2 = rng_.uniform01();
                    const double r2_2 = rng_.uniform01();
                    const double A2 = 2.0 * a * r1_2 - a;
                    const double C2 = 2.0 * r2_2;
                    const double X2 = beta_pos_[j] - A2 * std::abs(C2 * beta_pos_[j] - x_j);

                    const double r1_3 = rng_.uniform01();
                    const double r2_3 = rng_.uniform01();
                    const double A3 = 2.0 * a * r1_3 - a;
                    const double C3 = 2.0 * r2_3;
                    const double X3 = delta_pos_[j] - A3 * std::abs(C3 * delta_pos_[j] - x_j);

                    agent[j] = std::clamp((X1 + X2 + X3) / 3.0, lowerbound_vector[j], upperbound_vector[j]);
                }
            }

            evaluate_population();
            convergence_curve_[it] = alpha_score_;
        }
    }

  private:
    void
    evaluate_population() {
        for (uint32_t i = 0; i < n_agents_; i++) {
            fitness_vector_[i] = objective_function_->evaluate(population_[i]);
        }
        update_leaders_from_fitness();
    }

    void
    update_leaders_from_fitness() {
        const std::vector<double> *alpha_src = &alpha_pos_;
        const std::vector<double> *beta_src = &beta_pos_;
        const std::vector<double> *delta_src = &delta_pos_;

        for (uint32_t i = 0; i < n_agents_; i++) {
            const double fitness = fitness_vector_[i];
            if (fitness < alpha_score_) {
                delta_score_ = beta_score_;
                delta_src = beta_src;
                beta_score_ = alpha_score_;
                beta_src = alpha_src;
                alpha_score_ = fitness;
                alpha_src = &population_[i];
            } else if (fitness < beta_score_) {
                delta_score_ = beta_score_;
                delta_src = beta_src;
                beta_score_ = fitness;
                beta_src = &population_[i];
            } else if (fitness < delta_score_) {
                delta_score_ = fitness;
                delta_src = &population_[i];
            }
        }

        // Copy in reverse order (delta -> beta -> alpha) so demoted leaders are read before being overwritten.
        if (delta_src != &delta_pos_) {
            std::copy(delta_src->begin(), delta_src->end(), delta_pos_.begin());
        }
        if (beta_src != &beta_pos_) {
            std::copy(beta_src->begin(), beta_src->end(), beta_pos_.begin());
        }
        if (alpha_src != &alpha_pos_) {
            std::copy(alpha_src->begin(), alpha_src->end(), alpha_pos_.begin());
        }

        fill_missing_leaders();
        update_best_solution(alpha_pos_, alpha_score_);
    }

    void
    fill_missing_leaders() {
        if (n_agents_ < 2) {
            beta_score_ = alpha_score_;
            beta_pos_ = alpha_pos_;
        }
        if (n_agents_ < 3) {
            delta_score_ = beta_score_;
            delta_pos_ = beta_pos_;
        }
    }

    void
    initialize_population() {
        fitness_vector_.assign(n_agents_, std::numeric_limits<double>::max());
        alpha_score_ = beta_score_ = delta_score_ = std::numeric_limits<double>::max();
        alpha_pos_ = beta_pos_ = delta_pos_ = vector<double>(n_dimension, 0.0);
        population_.assign(n_agents_, vector<double>(n_dimension, 0.0));
        for (uint32_t i = 0; i < n_agents_; i++) {
            for (uint32_t j = 0; j < n_dimension; j++) {
                population_[i][j] =
                    lowerbound_vector[j] + rng_.uniform01() * (upperbound_vector[j] - lowerbound_vector[j]);
            }
        }
    }
};

#endif
