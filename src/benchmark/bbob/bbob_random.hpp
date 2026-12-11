#ifndef BBOB_RANDOM_HPP
#define BBOB_RANDOM_HPP

#include <cstdint>
#include <span>
#include <vector>

namespace bbob {

constexpr double BBOB_PI = 3.14159265358979323846;

void bbob_unif(std::span<double> out, int64_t inseed);

void bbob_gauss(std::span<double> out, int64_t seed);

std::vector<double> compute_rotation(uint32_t dim, int64_t seed);

std::vector<double> compute_xopt(uint32_t dim, int64_t seed);

double compute_fopt(int function_id, uint32_t instance);

} // namespace bbob

#endif // BBOB_RANDOM_HPP
