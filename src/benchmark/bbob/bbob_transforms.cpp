#include "benchmark/bbob/bbob_transforms.hpp"

#include <cmath>

namespace bbob {

double t_osz_scalar(double x) noexcept {
    constexpr double alpha = 0.1;
    if (x > 0.0) {
        const double tmp = std::log(x) / alpha;
        const double base = std::exp(tmp + 0.49 * (std::sin(tmp) + std::sin(0.79 * tmp)));
        return std::pow(base, alpha);
    }
    if (x < 0.0) {
        const double tmp = std::log(-x) / alpha;
        const double base = std::exp(tmp + 0.49 * (std::sin(0.55 * tmp) + std::sin(0.31 * tmp)));
        return -std::pow(base, alpha);
    }
    return 0.0;
}

void apply_t_osz(std::span<double> z) noexcept {
    for (double &val : z) {
        val = t_osz_scalar(val);
    }
}

void apply_t_asy(std::span<double> z, double beta) noexcept {
    const std::size_t n = z.size();
    const double denom = n > 1 ? static_cast<double>(n - 1) : 1.0;
    for (std::size_t i = 0; i < n; ++i) {
        if (z[i] > 0.0) {
            const double exponent = 1.0 + (beta * static_cast<double>(i) / denom) * std::sqrt(z[i]);
            z[i] = std::pow(z[i], exponent);
        }
    }
}

void apply_conditioning(std::span<double> z, double alpha) noexcept {
    const std::size_t n = z.size();
    const double denom = n > 1 ? static_cast<double>(n - 1) : 1.0;
    for (std::size_t i = 0; i < n; ++i) {
        z[i] *= std::pow(alpha, 0.5 * static_cast<double>(i) / denom);
    }
}

void apply_brs(std::span<double> z) noexcept {
    const std::size_t n = z.size();
    const double denom = n > 1 ? static_cast<double>(n - 1) : 1.0;
    const double sqrt10 = std::sqrt(10.0);
    for (std::size_t i = 0; i < n; ++i) {
        double factor = std::pow(sqrt10, static_cast<double>(i) / denom);
        if (z[i] > 0.0 and (i % 2 == 0)) {
            factor *= 10.0;
        }
        z[i] *= factor;
    }
}

double boundary_penalty(std::span<const double> x) noexcept {
    double penalty = 0.0;
    for (const double xi : x) {
        const double over = std::fabs(xi) - 5.0;
        if (over > 0.0) {
            penalty += over * over;
        }
    }
    return penalty;
}

void mat_vec_mul(std::span<const double> mat, std::span<const double> in, std::span<double> out) noexcept {
    const std::size_t n = in.size();
    for (std::size_t r = 0; r < n; ++r) {
        double acc = 0.0;
        const std::size_t row = r * n;
        for (std::size_t c = 0; c < n; ++c) {
            acc += mat[row + c] * in[c];
        }
        out[r] = acc;
    }
}

std::vector<double> compose_rot_diag_rot(std::span<const double> rot1, std::span<const double> rot2,
                                         std::size_t dim, double base) {
    std::vector<double> diag(dim, 1.0);
    const double denom = dim > 1 ? static_cast<double>(dim - 1) : 1.0;
    for (std::size_t k = 0; k < dim; ++k) {
        diag[k] = std::pow(base, static_cast<double>(k) / denom);
    }
    std::vector<double> result(dim * dim, 0.0);
    for (std::size_t i = 0; i < dim; ++i) {
        for (std::size_t j = 0; j < dim; ++j) {
            double acc = 0.0;
            for (std::size_t k = 0; k < dim; ++k) {
                acc += rot1[i * dim + k] * diag[k] * rot2[k * dim + j];
            }
            result[i * dim + j] = acc;
        }
    }
    return result;
}

} // namespace bbob
