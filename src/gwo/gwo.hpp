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
        for (size_t i = 0; i < population.size(); i++) {
            update_leaders(population[i], fitness[i]);
        }
        fill_missing_leaders();
        update_best_solution(alpha_pos_, alpha_score_);
    }

    virtual std::tuple<std::vector<std::vector<double>>, std::vector<double>>
    get_population_and_fitness() const override {
        return std::make_tuple(population_, fitness_vector_);
    }

    virtual std::unique_ptr<OptimizerBase>
    clone() override {
        return std::make_unique<Gwo>(n_agents_, max_iterations_, objective_function_->clone());
    }

    virtual void
    run(bool initialize_flag = true) override {
        auto random_dist = std::uniform_real_distribution<double>(0.0, 1.0);
        if (initialize_flag) {
            initialize_population();
        } else if (population_.size() != n_agents_ or fitness_vector_.size() != n_agents_) {
            throw std::logic_error("GWO must receive a complete population before run(false)");
        }
        auto clamp_population = [this]() {
            for (auto &agent : population_) {
                for (size_t j = 0; j < n_dimension; j++) {
                    agent[j] = std::clamp(agent[j], lowerbound_vector[j], upperbound_vector[j]);
                }
            }
        };
        auto evaluate_population = [this]() {
            // Compute fitness for each agent and update alpha, beta, and delta positions and scores
            for (uint32_t i = 0; i < n_agents_; i++) {
                fitness_vector_[i] = objective_function_->evaluate(population_[i]);
                update_leaders(population_[i], fitness_vector_[i]);
            }
            fill_missing_leaders();
            update_best_solution(alpha_pos_, alpha_score_);
        };

        clamp_population();
        evaluate_population();

        for (uint32_t it = 0; it < max_iterations_; it++) {
            // a decreases linearly from 2 to 0
            double a = 2.0 - it * (2.0 / max_iterations_);
            for (uint32_t i = 0; i < n_agents_; i++) {
                for (size_t j = 0; j < n_dimension; j++) {
                    double r1 = rng_.rnd(random_dist);
                    double r2 = rng_.rnd(random_dist);
                    double A1 = 2 * a * r1 - a;
                    double C1 = 2 * r2;
                    double D_alpha = std::abs(C1 * alpha_pos_[j] - population_[i][j]);
                    double X1 = alpha_pos_[j] - A1 * D_alpha;

                    r1 = rng_.rnd(random_dist);
                    r2 = rng_.rnd(random_dist);
                    double A2 = 2 * a * r1 - a;
                    double C2 = 2 * r2;
                    double D_beta = std::abs(C2 * beta_pos_[j] - population_[i][j]);
                    double X2 = beta_pos_[j] - A2 * D_beta;

                    r1 = rng_.rnd(random_dist);
                    r2 = rng_.rnd(random_dist);
                    double A3 = 2 * a * r1 - a;
                    double C3 = 2 * r2;
                    double D_delta = std::abs(C3 * delta_pos_[j] - population_[i][j]);
                    double X3 = delta_pos_[j] - A3 * D_delta;

                    population_[i][j] = (X1 + X2 + X3) / 3.0;
                }
            }

            clamp_population();
            evaluate_population();
            convergence_curve_[it] = alpha_score_;
        }
    }

  private:
    void
    update_leaders(const std::vector<double> &position, double fitness) {
        if (fitness < alpha_score_) {
            delta_score_ = beta_score_;
            delta_pos_ = beta_pos_;
            beta_score_ = alpha_score_;
            beta_pos_ = alpha_pos_;
            alpha_score_ = fitness;
            alpha_pos_ = position;
        } else if (fitness < beta_score_) {
            delta_score_ = beta_score_;
            delta_pos_ = beta_pos_;
            beta_score_ = fitness;
            beta_pos_ = position;
        } else if (fitness < delta_score_) {
            delta_score_ = fitness;
            delta_pos_ = position;
        }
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
        auto random_dist = std::uniform_real_distribution<double>(0.0, 1.0);
        fitness_vector_.assign(n_agents_, std::numeric_limits<double>::max());
        alpha_score_ = beta_score_ = delta_score_ = std::numeric_limits<double>::max();
        alpha_pos_ = beta_pos_ = delta_pos_ = vector<double>(n_dimension, 0.0);
        population_.assign(n_agents_, vector<double>(n_dimension, 0.0));
        for (uint32_t i = 0; i < n_agents_; i++) {
            for (uint32_t j = 0; j < n_dimension; j++) {
                population_[i][j] = lowerbound_vector[j] + rng_.rnd(random_dist) *
                                                               (upperbound_vector[j] - lowerbound_vector[j]);
            }
        }
    }
};

#endif
