#include "parallel-islands/island_migration_probabilistic.hpp"
#include <algorithm>
#include <stdexcept>

namespace {

struct IslandSummary {
    std::vector<double> centroid;
    double diversity = 0.0; // mean Euclidean distance to the centroid (not normalised)
    size_t best_index = 0;
    double best_fitness = 0.0;
};

IslandSummary summarize(const HomogeneousIsland &island) {
    const auto view = island.optimizer_->get_population_view();
    IslandSummary summary;
    const size_t n_agents = view.positions.size();
    if (n_agents == 0) {
        return summary;
    }
    const size_t n_dimensions = view.positions.front().size();
    summary.centroid.assign(n_dimensions, 0.0);
    for (size_t n = 0; n < n_agents; ++n) {
        for (size_t d = 0; d < n_dimensions; ++d) {
            summary.centroid[d] += view.positions[n][d];
        }
        if (view.fitness[n] < view.fitness[summary.best_index]) {
            summary.best_index = n;
        }
    }
    for (auto &coordinate : summary.centroid) {
        coordinate /= static_cast<double>(n_agents);
    }
    double total = 0.0;
    for (const auto &agent : view.positions) {
        double squared = 0.0;
        for (size_t d = 0; d < n_dimensions; ++d) {
            const double diff = agent[d] - summary.centroid[d];
            squared += diff * diff;
        }
        total += std::sqrt(squared);
    }
    summary.diversity = total / static_cast<double>(n_agents);
    summary.best_fitness = view.fitness[summary.best_index];
    return summary;
}

} // namespace

IslandMigrationProbabilistic::IslandMigrationProbabilistic(const std::vector<double> &lowerbound,
                                                           const std::vector<double> &upperbound,
                                                           double p_max, double initial_diversity)
    : l_max_(0.0), p_max_(p_max), initial_diversity_(initial_diversity) {
    if (lowerbound.size() != upperbound.size() or lowerbound.empty()) {
        throw std::invalid_argument("probabilistic migration needs non-empty bounds of equal size");
    }
    if (not(p_max > 0.0 and p_max <= 1.0) or not(initial_diversity > 0.0)) {
        throw std::invalid_argument("probabilistic migration needs p_max in (0, 1] and positive D_0");
    }
    double squared = 0.0;
    for (size_t d = 0; d < lowerbound.size(); ++d) {
        const double width = upperbound[d] - lowerbound[d];
        squared += width * width;
    }
    l_max_ = std::sqrt(squared);
    if (not(l_max_ > 0.0)) {
        throw std::invalid_argument("probabilistic migration needs a search box with positive diagonal");
    }
}

void IslandMigrationProbabilistic::prepare_migration(const std::vector<HomogeneousIsland> & /*islands*/,
                                                     size_t generation, size_t total_generations) {
    tau_ = total_generations == 0
               ? 1.0
               : std::min(1.0, static_cast<double>(generation) / static_cast<double>(total_generations));
}

bool IslandMigrationProbabilistic::should_migrate(const HomogeneousIsland &source,
                                                  const HomogeneousIsland &destination) const {
    return rng_.uniform01() < migration_probability(source, destination);
}

double IslandMigrationProbabilistic::migration_probability(const HomogeneousIsland &source,
                                                           const HomogeneousIsland &destination) const {
    const IslandSummary sender = summarize(source);
    const IslandSummary receiver = summarize(destination);
    if (sender.centroid.empty() or receiver.centroid.empty()) {
        return 0.0;
    }

    const auto &sender_best = source.optimizer_->get_population_view().positions[sender.best_index];
    double squared = 0.0;
    for (size_t d = 0; d < receiver.centroid.size(); ++d) {
        const double diff = sender_best[d] - receiver.centroid[d];
        squared += diff * diff;
    }
    const double distance = std::min(1.0, std::sqrt(squared) / l_max_);
    const double stagnation = stagnation_index(receiver.diversity / l_max_, initial_diversity_);
    const double fitness_diff = fitness_differential(sender.best_fitness, receiver.best_fitness);
    return combine(fitness_diff, stagnation, distance, tau_, p_max_);
}

double IslandMigrationProbabilistic::fitness_differential(double sender_best, double receiver_best) {
    const double gain =
        (receiver_best - sender_best) / (std::abs(receiver_best) + std::abs(sender_best) + EPSILON);
    return std::clamp(gain, 0.0, 1.0);
}

double IslandMigrationProbabilistic::stagnation_index(double diversity, double initial_diversity) {
    return 1.0 - std::min(1.0, diversity / initial_diversity);
}

double IslandMigrationProbabilistic::combine(double fitness_diff, double stagnation, double distance,
                                             double tau, double p_max) {
    const double w1 = 0.20 + 0.50 * tau;
    const double w2 = 0.30;
    const double w3 = 0.50 - 0.50 * tau;
    return p_max * (w1 * fitness_diff + w2 * stagnation + w3 * distance);
}
