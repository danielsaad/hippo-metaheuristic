#ifndef SELECTION_BEST_HPP
#define SELECTION_BEST_HPP
#include "selection_policy_interface.hpp"
#include <tuple>

using std::tuple;
using std::vector;

/**
 * @brief Selection policy that sends the best individual of every incoming pool.
 *
 * Each pool corresponds to one active edge (sender island -> receiving island), so the receiver gets
 * one migrant per sender that passed the migration policy: the sender's current best individual.
 */
class SelectionBest : public SelectionPolicyInterface {
  public:
    SelectionBest() = default;
    ~SelectionBest() override = default;

    tuple<vector<vector<double>>, vector<double>> apply(const vector<vector<double>> &population,
                                                        vector<double> &fitness) override {
        if (population.empty()) {
            return {};
        }
        const size_t best = best_index(fitness);
        return {vector<vector<double>>{population[best]}, vector<double>{fitness[best]}};
    }

    tuple<vector<vector<double>>, vector<double>>
    apply_pools(const vector<PopulationPoolRef> &pools) override {
        vector<vector<double>> selected_individuals;
        vector<double> selected_fitness;
        selected_individuals.reserve(pools.size());
        selected_fitness.reserve(pools.size());
        for (const auto &pool : pools) {
            if (pool.fitness->empty()) {
                continue;
            }
            const size_t best = best_index(*pool.fitness);
            selected_individuals.push_back((*pool.population)[best]);
            selected_fitness.push_back((*pool.fitness)[best]);
        }
        return {selected_individuals, selected_fitness};
    }

  private:
    static size_t best_index(const vector<double> &fitness) {
        size_t best = 0;
        for (size_t i = 1; i < fitness.size(); ++i) {
            if (fitness[i] < fitness[best]) {
                best = i;
            }
        }
        return best;
    }
};

#endif // SELECTION_BEST_HPP
