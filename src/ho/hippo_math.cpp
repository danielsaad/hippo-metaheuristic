#include "ho/hippo_math.hpp"
#include <cmath>
#include <numbers>
#include <random>

using std::tgamma;
using std::numbers::pi;

/**
 * @brief Generate a matrix of n Levy steps in m-dimension
 *
 * @param n number of levy steps
 * @param m  number of dimensions
 * @param beta
 * @return vvd matrix of levy steps
 */
vvd levy(size_t n, size_t m, double beta, random_gen::Rng &rng) {

    double num = tgamma(1 + beta) * sin(pi * beta / 2);
    double den = tgamma((1 + beta) / 2) * beta * pow(2, (beta - 1) / 2);
    double sigma_u = pow(num / den, 1 / beta);

    auto u_dist = std::normal_distribution<double>(0, sigma_u);
    auto v_dist = std::normal_distribution<double>(0, 1);
    auto u_matrix = rng.matrix<double>(n, m, u_dist);
    auto v_matrix = rng.matrix<double>(n, m, v_dist);
    vvd z_matrix(n, std::vector<double>(m));

    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < m; j++) {
            z_matrix[i][j] = u_matrix[i][j] / (pow(fabs(v_matrix[i][j]), 1 / beta));
        }
    }

    return z_matrix;
}

vvd filter(const vvd &population, const std::vector<int> &idx) {
    vvd filtered_population;
    for (const auto &i : idx) {
        filtered_population.emplace_back(population[i]);
    }
    return filtered_population;
}
