
#ifndef HIPPO_MATH_H
#define HIPPO_MATH_H

#include <cstdlib>
#include <span>
#include <vector>
#include "random/random_gen.hpp"

using vvd = std::vector<std::vector<double>>;

double levy_sigma_u(double beta);

void levy_step(std::span<double> out, double beta, double sigma_u, double scale, random_gen::Rng &rng);

vvd levy(size_t n, size_t m, double beta, random_gen::Rng &rng);

vvd filter(const vvd &population, const std::vector<int> &idx);

#endif // HIPPO_MATH_H
