#ifndef SELECTION_POLICY_INTERFACE_HPP
#define SELECTION_POLICY_INTERFACE_HPP

#include "homogeneous_island.hpp"
#include <tuple>
#include <vector>

using std::tuple;
using std::vector;

struct PopulationPoolRef {
    const vector<vector<double>> *population;
    const vector<double> *fitness;
};

class SelectionPolicyInterface {
  public:
    SelectionPolicyInterface() = default;
    virtual ~SelectionPolicyInterface() = default;
    virtual tuple<vector<vector<double>>, vector<double>> apply(const vector<vector<double>> &population,
                                                                vector<double> &fitness) = 0;

    virtual tuple<vector<vector<double>>, vector<double>>
    apply_pools(const vector<PopulationPoolRef> &pools) {
        size_t total = 0;
        for (const auto &pool : pools) {
            total += pool.population->size();
        }
        vector<vector<double>> population_pool;
        vector<double> fitness_pool;
        population_pool.reserve(total);
        fitness_pool.reserve(total);
        for (const auto &pool : pools) {
            population_pool.insert(population_pool.end(), pool.population->begin(), pool.population->end());
            fitness_pool.insert(fitness_pool.end(), pool.fitness->begin(), pool.fitness->end());
        }
        return apply(population_pool, fitness_pool);
    }
};

#endif // SELECTION_POLICY_INTERFACE_HPP