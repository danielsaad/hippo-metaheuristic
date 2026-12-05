#ifndef REPLACE_WORST_HPP
#define REPLACE_WORST_HPP
#include "parallel-islands/replace_policy_interface.hpp"
#include <algorithm>
#include <numeric>
/**
 * @brief The ReplaceWorst class implements the replace policy for the parallel island model.
 * It replaces the worst individuals in the island with the incoming migrants.
 */
class ReplaceWorst : public ReplacePolicyInterface {
  public:
    ReplaceWorst() = default;
    virtual void apply(HomogeneousIsland &island, const vector<vector<double>> &migrants,
                       const vector<double> &fitness) override {
        const auto view = island.optimizer_->get_population_view();
        const size_t pop_size = view.fitness.size();
        const size_t k = std::min({migrants.size(), fitness.size(), pop_size});
        if (k == 0) {
            return;
        }

        // Partition the k worst (largest fitness) indices to the front in O(n).
        std::vector<size_t> idx(pop_size);
        std::iota(idx.begin(), idx.end(), 0);
        if (k < pop_size) {
            std::nth_element(idx.begin(), idx.begin() + static_cast<std::ptrdiff_t>(k), idx.end(),
                             [&](size_t a, size_t b) { return view.fitness[a] > view.fitness[b]; });
        }

        island.optimizer_->replace_individuals(std::span<const size_t>(idx.data(), k), migrants,
                                               std::span<const double>(fitness.data(), k));
    }
};

#endif