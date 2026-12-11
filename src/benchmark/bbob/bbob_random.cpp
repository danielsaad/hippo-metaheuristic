#include "benchmark/bbob/bbob_random.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace bbob {

namespace {

double bbob_round(double x) noexcept { return std::floor(x + 0.5); }

int64_t step_lcg(int64_t aktseed) noexcept {
    const auto tmp = static_cast<int64_t>(std::floor(static_cast<double>(aktseed) / 127773.0));
    int64_t next = 16807 * (aktseed - tmp * 127773) - 2836 * tmp;
    if (next < 0) {
        next += 2147483647;
    }
    return next;
}

void orthogonalize_column(std::vector<double> &mat, std::size_t n, std::size_t col) noexcept {
    for (std::size_t prev = 0; prev < col; ++prev) {
        double prod = 0.0;
        for (std::size_t r = 0; r < n; ++r) {
            prod += mat[r * n + col] * mat[r * n + prev];
        }
        for (std::size_t r = 0; r < n; ++r) {
            mat[r * n + col] -= prod * mat[r * n + prev];
        }
    }
    double norm_sq = 0.0;
    for (std::size_t r = 0; r < n; ++r) {
        norm_sq += mat[r * n + col] * mat[r * n + col];
    }
    const double inv_norm = 1.0 / std::sqrt(norm_sq);
    for (std::size_t r = 0; r < n; ++r) {
        mat[r * n + col] *= inv_norm;
    }
}

} // namespace

void bbob_unif(std::span<double> out, int64_t inseed) {
    if (inseed < 0) {
        inseed = -inseed;
    }
    inseed = std::max<int64_t>(inseed, 1);
    int64_t aktseed = inseed;
    std::array<int64_t, 32> rgrand{};
    for (int i = 39; i >= 0; --i) {
        aktseed = step_lcg(aktseed);
        if (i < 32) {
            rgrand[static_cast<std::size_t>(i)] = aktseed;
        }
    }
    int64_t aktrand = rgrand[0];
    for (double &val : out) {
        aktseed = step_lcg(aktseed);
        const auto idx = static_cast<std::size_t>(std::floor(static_cast<double>(aktrand) / 67108865.0));
        aktrand = rgrand[idx];
        rgrand[idx] = aktseed;
        val = static_cast<double>(aktrand) / 2.147483647e9;
        if (val == 0.0) {
            val = 1.0e-99;
        }
    }
}

void bbob_gauss(std::span<double> out, int64_t seed) {
    const std::size_t n = out.size();
    std::vector<double> unif(2 * n, 0.0);
    bbob_unif(unif, seed);
    for (std::size_t i = 0; i < n; ++i) {
        double g = std::sqrt(-2.0 * std::log(unif[i])) * std::cos(2.0 * BBOB_PI * unif[n + i]);
        if (g == 0.0) {
            g = 1.0e-99;
        }
        out[i] = g;
    }
}

std::vector<double> compute_rotation(uint32_t dim, int64_t seed) {
    const std::size_t n = dim;
    std::vector<double> gvec(n * n, 0.0);
    bbob_gauss(gvec, seed);

    // Column-major reshape matching bbob2009_reshape: B[row][col] = gvec[col * n + row], stored row-major.
    std::vector<double> mat(n * n, 0.0);
    for (std::size_t r = 0; r < n; ++r) {
        for (std::size_t c = 0; c < n; ++c) {
            mat[r * n + c] = gvec[c * n + r];
        }
    }

    // Gram-Schmidt orthogonalization over columns, matching bbob2009_compute_rotation.
    for (std::size_t col = 0; col < n; ++col) {
        orthogonalize_column(mat, n, col);
    }
    return mat;
}

std::vector<double> compute_xopt(uint32_t dim, int64_t seed) {
    std::vector<double> xopt(dim, 0.0);
    bbob_unif(xopt, seed);
    for (double &val : xopt) {
        val = 8.0 * std::floor(1.0e4 * val) / 1.0e4 - 4.0;
        if (val == 0.0) {
            val = -1.0e-5;
        }
    }
    return xopt;
}

double compute_fopt(int function_id, uint32_t instance) {
    int64_t rseed = function_id;
    if (function_id == 4) {
        rseed = 3;
    } else if (function_id == 18) {
        rseed = 17;
    }
    const int64_t rrseed = rseed + static_cast<int64_t>(10000U * instance);
    std::array<double, 1> g1{};
    std::array<double, 1> g2{};
    bbob_gauss(g1, rrseed);
    bbob_gauss(g2, rrseed + 1);
    const double raw = bbob_round(100.0 * 100.0 * g1[0] / g2[0]) / 100.0;
    return std::clamp(raw, -1000.0, 1000.0);
}

} // namespace bbob
