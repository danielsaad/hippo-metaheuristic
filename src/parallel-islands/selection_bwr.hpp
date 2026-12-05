#ifndef SELECTION_BWR_HPP
#define SELECTION_BWR_HPP
#include "random/random_gen.hpp"
#include "selection_policy_interface.hpp"
#include <algorithm>
#include <tuple>

using std::tuple;
using std::vector;
/**
 * @brief Class that implements the selection policy for the parallel island model using
 * the BWR(Best, Worst, Random) strategy. Is selects three individuals from a population:
 * the best individual, the worst individual, and a random individual. These individuals
 * are then returned as migrants to be sent to other islands in the parallel island model.
 */
class SelectionBWR : public SelectionPolicyInterface {
  public:
    SelectionBWR() = default;
    virtual ~SelectionBWR() = default;
    virtual tuple<vector<vector<double>>, vector<double>> apply(const vector<vector<double>> &population,
                                                                vector<double> &fitness) override {
        vector<vector<double>> selected_individuals;
        vector<double> selected_fitness;
        if (population.empty()) {
            return {selected_individuals, selected_fitness};
        }

        size_t best_idx = 0;
        size_t worst_idx = 0;
        for (size_t i = 1; i < population.size(); ++i) {
            if (fitness[i] < fitness[best_idx]) {
                best_idx = i;
            }
            if (fitness[i] > fitness[worst_idx]) {
                worst_idx = i;
            }
        }
        const size_t rnd_idx = rng_.uniform_index(population.size());

        selected_individuals.reserve(3);
        selected_fitness.reserve(3);
        for (const size_t idx : {best_idx, worst_idx, rnd_idx}) {
            selected_individuals.push_back(population[idx]);
            selected_fitness.push_back(fitness[idx]);
        }
        return std::make_tuple(selected_individuals, selected_fitness);
    }

    tuple<vector<vector<double>>, vector<double>>
    apply_pools(const vector<PopulationPoolRef> &pools) override {
        vector<vector<double>> selected_individuals;
        vector<double> selected_fitness;

        size_t total = 0;
        size_t best_pool = 0;
        size_t best_idx = 0;
        size_t worst_pool = 0;
        size_t worst_idx = 0;
        double best_fit = 0.0;
        double worst_fit = 0.0;
        bool initialized = false;

        for (size_t p_idx = 0; p_idx < pools.size(); ++p_idx) {
            const auto &fit = *pools[p_idx].fitness;
            const size_t n = fit.size();
            total += n;
            for (size_t i = 0; i < n; ++i) {
                if (!initialized) {
                    best_pool = worst_pool = p_idx;
                    best_idx = worst_idx = i;
                    best_fit = worst_fit = fit[i];
                    initialized = true;
                } else {
                    if (fit[i] < best_fit) {
                        best_fit = fit[i];
                        best_pool = p_idx;
                        best_idx = i;
                    }
                    if (fit[i] > worst_fit) {
                        worst_fit = fit[i];
                        worst_pool = p_idx;
                        worst_idx = i;
                    }
                }
            }
        }
        if (total == 0) {
            return {selected_individuals, selected_fitness};
        }

        size_t target = rng_.uniform_index(total);
        size_t rnd_pool = 0;
        size_t rnd_idx = 0;
        for (size_t p_idx = 0; p_idx < pools.size(); ++p_idx) {
            const size_t n = pools[p_idx].fitness->size();
            if (target < n) {
                rnd_pool = p_idx;
                rnd_idx = target;
                break;
            }
            target -= n;
        }

        selected_individuals.reserve(3);
        selected_fitness.reserve(3);
        auto append = [&](size_t p_idx, size_t idx) {
            selected_individuals.push_back((*pools[p_idx].population)[idx]);
            selected_fitness.push_back((*pools[p_idx].fitness)[idx]);
        };
        append(best_pool, best_idx);
        append(worst_pool, worst_idx);
        append(rnd_pool, rnd_idx);
        return {selected_individuals, selected_fitness};
    }

  private:
    random_gen::Rng rng_;
};
#endif