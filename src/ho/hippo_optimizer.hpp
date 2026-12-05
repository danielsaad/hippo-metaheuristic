
#ifndef HIPPO_OPTIMIZER_H
#define HIPPO_OPTIMIZER_H

#include "core/optimizer.hpp"
#include "core/optimizer_factory.hpp"
#include "ho/function.hpp"
#include "ho/hippo_math.hpp"
#include "random/random_gen.hpp"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <random>

class HippoOptimizer : public OptimizerBase {
    using OptimizerBase::OptimizerBase; // Inherit constructors
  public:
    HippoOptimizer(uint32_t n_hippo, uint32_t max_iterations,
                   std::unique_ptr<ProblemBase> objective_function);

    virtual void
    run(bool initialize_flag = true) override;
    virtual std::tuple<std::vector<std::vector<double>>, std::vector<double>>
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

    virtual int
    get_optimizer_id() const override {
        return HO;
    };

    virtual std::unique_ptr<OptimizerBase>
    clone() override;

  private:
    // initial parameters
    uint32_t n_hippo;
    uint32_t n_dimensions_;
    double levy_sigma_u_{0.0};

    // data structures
    vector<double> fitness_vector;
    vector<double> lowerbound_vector;  // solution's lowerbound
    vector<double> upperbound_vector;  // solution's upperbound
    vector<vector<double>> population; // population of hippos

    // reusable per-iteration scratch buffers
    vector<double> dominant_hippo_;
    vector<double> group_mean_;
    vector<double> candidate_p1_;
    vector<double> candidate_p2_;
    vector<double> predator_;
    vector<double> distance_to_leader_;
    vector<double> candidate_p3_;
    vector<double> levy_scratch_;
    vector<double> candidate_p4_;
    vector<uint32_t> perm_scratch_;
    random_gen::Rng rng_;

    void
    configure();
    void
    initialize();
    void
    initialize(const vector<std::vector<double>> &migrated_solutions);
    void
    explore(uint32_t best_idx, uint32_t iteration);
    void
    defend();
    void
    escape(uint32_t iteration);
};

#endif // HIPPO_OPTIMIZER_H
