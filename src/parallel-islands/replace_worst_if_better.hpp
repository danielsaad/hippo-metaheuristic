#ifndef REPLACE_WORST_IF_BETTER_HPP
#define REPLACE_WORST_IF_BETTER_HPP
#include "parallel-islands/replace_policy_interface.hpp"
#include <algorithm>
#include <numeric>
#include <span>

/**
 * @brief Elitist replacement: migrants replace the receiving island's worst individuals only when
 * they are strictly better.
 *
 * Migrants are taken best first and paired with residents worst first; the k-th best migrant replaces
 * the k-th worst resident only if its fitness is lower.
 */
class ReplaceWorstIfBetter : public ReplacePolicyInterface {
  public:
    ReplaceWorstIfBetter() = default;
    void apply(HomogeneousIsland &island, const vector<vector<double>> &migrants,
               const vector<double> &fitness) override {
        const auto view = island.optimizer_->get_population_view();
        const size_t pop_size = view.fitness.size();
        const size_t k = std::min({migrants.size(), fitness.size(), pop_size});
        if (k == 0) {
            return;
        }

        std::vector<size_t> migrant_order(migrants.size());
        std::iota(migrant_order.begin(), migrant_order.end(), 0);
        std::ranges::sort(migrant_order, [&](size_t a, size_t b) { return fitness[a] < fitness[b]; });

        std::vector<size_t> resident_order(pop_size);
        std::iota(resident_order.begin(), resident_order.end(), 0);
        std::partial_sort(resident_order.begin(), resident_order.begin() + static_cast<std::ptrdiff_t>(k),
                          resident_order.end(),
                          [&](size_t a, size_t b) { return view.fitness[a] > view.fitness[b]; });

        std::vector<size_t> indices;
        vector<vector<double>> accepted;
        std::vector<double> accepted_fitness;
        for (size_t r = 0; r < k; ++r) {
            const size_t m = migrant_order[r];
            const size_t target = resident_order[r];
            if (fitness[m] < view.fitness[target]) {
                indices.push_back(target);
                accepted.push_back(migrants[m]);
                accepted_fitness.push_back(fitness[m]);
            }
        }
        if (indices.empty()) {
            return;
        }
        island.optimizer_->replace_individuals(std::span<const size_t>(indices), accepted,
                                               std::span<const double>(accepted_fitness));
    }
};

#endif // REPLACE_WORST_IF_BETTER_HPP
