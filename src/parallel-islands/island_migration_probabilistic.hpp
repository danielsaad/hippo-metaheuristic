#ifndef ISLAND_MIGRATION_PROBABILISTIC_HPP
#define ISLAND_MIGRATION_PROBABILISTIC_HPP

#include "parallel-islands/island_migration_policy_interface.hpp"
#include "random/random_gen.hpp"
#include <cmath>
#include <cstddef>
#include <vector>

/**
 * @brief Directed probabilistic migration based on centroid diversity and fitness differential.
 *
 * Implements the policy proposed by Carlos Eduardo da Silva Santos in the technical report "Probabilistic
 * Migration Policy Based on Centroid Diversity and Fitness Differential for Heterogeneous Island Models".
 * Each directed edge i -> j of the topology is activated independently with probability
 *
 *   P(i -> j) = P_max * (w1(tau) * dF(i -> j) + w2 * Stag(j) + w3(tau) * Dist(i, j)),
 *
 * where, with L_max = ||ub - lb|| the diagonal of the search box,
 *   - dF(i -> j) = max(0, (f*_j - f*_i) / (|f*_j| + |f*_i| + eps)) is the relative fitness gain;
 *   - Stag(j) = 1 - min(1, D_j / D_0), with D_j the mean distance of island j's population to its
 *     centroid divided by L_max;
 *   - Dist(i, j) = ||x*_i - c_j|| / L_max is the distance from the sender's best to the receiver's centroid;
 *   - w1 = 0.20 + 0.50 tau, w2 = 0.30, w3 = 0.50 - 0.50 tau, and tau = generation / total_generations.
 *
 * Two adaptations to this code base: tau is measured in generations rather than function evaluations
 * (optimizers do not count evaluations and HO evaluates about three times per agent and iteration), and the
 * initial diversity D_0 is the expected normalised diversity of a uniformly initialised population,
 * 1 / sqrt(12), since islands initialise inside their first run() call and are never observed at FE = 0.
 */
class IslandMigrationProbabilistic : public IslandMigrationPolicyInterface {
  public:
    static constexpr double DEFAULT_P_MAX = 0.6;
    static constexpr double EPSILON = 1e-12;
    /// Expected normalised centroid diversity of a uniform random population: sqrt(sum(ub-lb)^2/12)/L_max.
    static inline const double UNIFORM_INITIAL_DIVERSITY = 1.0 / std::sqrt(12.0);

    IslandMigrationProbabilistic(const std::vector<double> &lowerbound, const std::vector<double> &upperbound,
                                 double p_max = DEFAULT_P_MAX,
                                 double initial_diversity = UNIFORM_INITIAL_DIVERSITY);
    ~IslandMigrationProbabilistic() override = default;

    void prepare_migration(const std::vector<HomogeneousIsland> &islands, size_t generation,
                           size_t total_generations) override;

    /**
     * @brief Draw a Bernoulli trial with probability migration_probability(source, destination).
     */
    bool should_migrate(const HomogeneousIsland &source, const HomogeneousIsland &destination) const override;

    /**
     * @brief Probability P(source -> destination) at the current progress tau.
     */
    [[nodiscard]] double migration_probability(const HomogeneousIsland &source,
                                               const HomogeneousIsland &destination) const;

    /// Relative fitness differential dF(i -> j) for minimisation.
    [[nodiscard]] static double fitness_differential(double sender_best, double receiver_best);

    /// Receptor stagnation index 1 - min(1, diversity / initial_diversity).
    [[nodiscard]] static double stagnation_index(double diversity, double initial_diversity);

    /// Combine the three components with the tau-dependent weights and scale by p_max.
    [[nodiscard]] static double combine(double fitness_diff, double stagnation, double distance, double tau,
                                        double p_max);

    void set_progress(double tau) { tau_ = tau; }

    [[nodiscard]] double progress() const noexcept { return tau_; }

  private:
    double l_max_;
    double p_max_;
    double initial_diversity_;
    double tau_ = 0.0;
    mutable random_gen::Rng rng_;
};

#endif // ISLAND_MIGRATION_PROBABILISTIC_HPP
