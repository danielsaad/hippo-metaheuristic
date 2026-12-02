#include "reconfiguration_choice_diversity.hpp"
#include <cmath>
#include <print>

double
ReconfigurationChoiceDiversity::population_diversity(const vector<vector<double>> &population) {
    if (population.empty()) {
        return 0.0;
    }
    const size_t n_dimensions = population.front().size();
    vector<double> centroid(n_dimensions, 0.0);
    for (const auto &agent : population) {
        for (size_t j = 0; j < n_dimensions; j++) {
            centroid[j] += agent[j];
        }
    }
    for (auto &coordinate : centroid) {
        coordinate /= static_cast<double>(population.size());
    }

    double total_distance = 0.0;
    for (const auto &agent : population) {
        double squared_distance = 0.0;
        for (size_t j = 0; j < n_dimensions; j++) {
            const double difference = agent[j] - centroid[j];
            squared_distance += difference * difference;
        }
        total_distance += std::sqrt(squared_distance);
    }
    return total_distance / static_cast<double>(population.size());
}

std::unique_ptr<OptimizerBase>
ReconfigurationChoiceDiversity::apply(const vector<HomogeneousIsland> &islands) {
    if (islands.empty()) {
        return nullptr;
    }
    size_t most_diverse_island = 0;
    double highest_diversity = -1.0;
    for (size_t i = 0; i < islands.size(); i++) {
        const auto [population, fitness] = islands[i].optimizer_->get_population_and_fitness();
        const double diversity = population_diversity(population);
        if (diversity > highest_diversity) {
            highest_diversity = diversity;
            most_diverse_island = i;
        }
    }
    std::println("Most diverse island {} (diversity {}) with optimizer type {}", most_diverse_island,
                 highest_diversity, islands[most_diverse_island].optimizer_->get_optimizer_id());
    return islands[most_diverse_island].optimizer_->clone();
}
