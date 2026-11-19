#ifndef RECONFIGURATION_CHOICE_DIVERSITY_HPP
#define RECONFIGURATION_CHOICE_DIVERSITY_HPP
#include "reconfiguration_choice_policy.hpp"

/**
 * @brief Select the optimizer of the island whose population has the highest diversity.
 *
 * Diversity is the mean Euclidean distance between each agent and the population centroid.
 * It does not depend on the population size, so islands with different numbers of agents
 * can be compared directly.
 */
class ReconfigurationChoiceDiversity : public ReconfigurationChoicePolicy {
  public:
    ReconfigurationChoiceDiversity() = default;
    virtual ~ReconfigurationChoiceDiversity() = default;
    std::unique_ptr<OptimizerBase>
    apply(const vector<HomogeneousIsland> &islands) override;

    /**
     * @brief Mean Euclidean distance between each agent and the population centroid.
     *
     * @param population The agents' positions; all agents must have the same dimension.
     * @return double The population diversity, or 0 for an empty population.
     */
    static double
    population_diversity(const vector<vector<double>> &population);
};

#endif
