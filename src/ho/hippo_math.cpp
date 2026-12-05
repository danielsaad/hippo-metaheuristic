#include "ho/hippo_math.hpp"
#include <cmath>
#include <numbers>
#include <random>

using std::tgamma;
using std::numbers::pi;

double
levy_sigma_u(double beta) {
    const double num = tgamma(1.0 + beta) * std::sin(pi * beta / 2.0);
    const double den = tgamma((1.0 + beta) / 2.0) * beta * std::pow(2.0, (beta - 1.0) / 2.0);
    return std::pow(num / den, 1.0 / beta);
}

void
levy_step(std::span<double> out, double beta, double sigma_u, double scale, random_gen::Rng &rng) {
    std::normal_distribution<double> u_dist(0.0, sigma_u);
    std::normal_distribution<double> v_dist(0.0, 1.0);
    if (beta == 1.5) {
        for (double &val : out) {
            const double u = rng.rnd(u_dist);
            const double v = rng.rnd(v_dist);
            val = scale * (u / std::cbrt(v * v));
        }
    } else {
        const double inv_beta = 1.0 / beta;
        for (double &val : out) {
            const double u = rng.rnd(u_dist);
            const double v = rng.rnd(v_dist);
            val = scale * (u / std::pow(std::fabs(v), inv_beta));
        }
    }
}

/**
 * @brief Generate a matrix of n Levy steps in m-dimension
 *
 * @param n number of levy steps
 * @param m  number of dimensions
 * @param beta
 * @return vvd matrix of levy steps
 */
vvd levy(size_t n, size_t m, double beta, random_gen::Rng &rng) {
    const double sigma_u = levy_sigma_u(beta);
    vvd z_matrix(n, std::vector<double>(m));
    for (size_t i = 0; i < n; i++) {
        levy_step(z_matrix[i], beta, sigma_u, 1.0, rng);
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
