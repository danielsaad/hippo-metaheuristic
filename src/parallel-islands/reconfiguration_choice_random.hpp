#ifndef RECONFIGURATION_CHOICE_RANDOM_HPP
#define RECONFIGURATION_CHOICE_RANDOM_HPP
#include "random/random_gen.hpp"
#include "reconfiguration_choice_best.hpp"
#include "reconfiguration_choice_diversity.hpp"
#include "reconfiguration_choice_policy.hpp"
#include "reconfiguration_choice_worst.hpp"

/**
 * @brief Select the optimizer with one of the best, worst, or diversity choice policies,
 * drawn uniformly at random each time the policy is applied.
 */
class ReconfigurationChoiceRandom : public ReconfigurationChoicePolicy {
  public:
    ReconfigurationChoiceRandom() = default;
    virtual ~ReconfigurationChoiceRandom() = default;
    std::unique_ptr<OptimizerBase>
    apply(const vector<HomogeneousIsland> &islands) override;

  private:
    random_gen::Rng rng_;
    ReconfigurationChoiceBest best_;
    ReconfigurationChoiceWorst worst_;
    ReconfigurationChoiceDiversity diversity_;
};

#endif
