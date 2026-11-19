#ifndef RECONFIGURATION_CHOICE_WORST_HPP
#define RECONFIGURATION_CHOICE_WORST_HPP
#include "reconfiguration_choice_policy.hpp"

/**
 * @brief Select the optimizer from the island with the worst (highest) best-fitness value.
 */
class ReconfigurationChoiceWorst : public ReconfigurationChoicePolicy {
  public:
    ReconfigurationChoiceWorst() = default;
    virtual ~ReconfigurationChoiceWorst() = default;
    std::unique_ptr<OptimizerBase>
    apply(const vector<HomogeneousIsland> &islands) override;
};

#endif
