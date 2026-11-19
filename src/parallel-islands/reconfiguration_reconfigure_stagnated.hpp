#ifndef RECONFIGURATION_RECONFIGURE_STAGNATED_HPP
#define RECONFIGURATION_RECONFIGURE_STAGNATED_HPP
#include "reconfiguration_policy_interface.hpp"
#include <cstddef>

class ReconfigurationReconfigureStagnated : public ReconfigurationPolicyInterface {
  public:
    static constexpr size_t DEFAULT_N_LAST_GENERATIONS = 5;
    static constexpr double DEFAULT_THRESHOLD = 1e-6;

    /**
     * @brief Construct a stagnation-based reconfiguration policy.
     *
     * @param n_last_generations Number of most recent generations inspected. An island is
     * stagnated when its best fitness improved less than @p threshold over this window.
     * @param threshold Minimum improvement of the best fitness required to not be stagnated.
     */
    explicit ReconfigurationReconfigureStagnated(size_t n_last_generations = DEFAULT_N_LAST_GENERATIONS,
                                                 double threshold = DEFAULT_THRESHOLD)
        : n_last_generations_(n_last_generations), threshold_(threshold) {}
    virtual ~ReconfigurationReconfigureStagnated() = default;

    bool
    apply(HomogeneousIsland &island, std::unique_ptr<OptimizerBase> new_optimizer) override;

  private:
    size_t n_last_generations_;
    double threshold_;
};
#endif
