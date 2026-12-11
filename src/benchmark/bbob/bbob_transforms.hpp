#ifndef BBOB_TRANSFORMS_HPP
#define BBOB_TRANSFORMS_HPP

#include <cstddef>
#include <span>
#include <vector>

namespace bbob {

double t_osz_scalar(double x) noexcept;

void apply_t_osz(std::span<double> z) noexcept;

void apply_t_asy(std::span<double> z, double beta) noexcept;

void apply_conditioning(std::span<double> z, double alpha) noexcept;

void apply_brs(std::span<double> z) noexcept;

double boundary_penalty(std::span<const double> x) noexcept;

void mat_vec_mul(std::span<const double> mat, std::span<const double> in, std::span<double> out) noexcept;

std::vector<double> compose_rot_diag_rot(std::span<const double> rot1, std::span<const double> rot2,
                                         std::size_t dim, double base);

} // namespace bbob

#endif // BBOB_TRANSFORMS_HPP
