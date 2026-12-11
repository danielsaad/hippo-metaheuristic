#include "benchmark/bbob/bbob_function.hpp"
#include "benchmark/bbob/bbob_random.hpp"
#include "benchmark/bbob/bbob_transforms.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <format>
#include <stdexcept>
#include <utility>

namespace {

using bbob::BBOB_PI;
using bbob::BbobInstanceData;

constexpr std::array<const char *, 24> BBOB_NAMES = {
    "BBOB f1: Sphere",
    "BBOB f2: Separable Ellipsoidal",
    "BBOB f3: Rastrigin",
    "BBOB f4: Bueche-Rastrigin",
    "BBOB f5: Linear Slope",
    "BBOB f6: Attractive Sector",
    "BBOB f7: Step Ellipsoidal",
    "BBOB f8: Rosenbrock (Original)",
    "BBOB f9: Rosenbrock (Rotated)",
    "BBOB f10: Ellipsoidal (Rotated)",
    "BBOB f11: Discus",
    "BBOB f12: Bent Cigar",
    "BBOB f13: Sharp Ridge",
    "BBOB f14: Different Powers",
    "BBOB f15: Rastrigin (Rotated)",
    "BBOB f16: Weierstrass",
    "BBOB f17: Schaffer's F7",
    "BBOB f18: Schaffer's F7 (Moderately Ill-Conditioned)",
    "BBOB f19: Composite Griewank-Rosenbrock (F8F2)",
    "BBOB f20: Schwefel",
    "BBOB f21: Gallagher's Gaussian 101-me Peaks",
    "BBOB f22: Gallagher's Gaussian 21-hi Peaks",
    "BBOB f23: Katsuura",
    "BBOB f24: Lunacek bi-Rastrigin",
};

double bbob_round(double x) noexcept { return std::floor(x + 0.5); }

int64_t effective_rseed(int function_id, uint32_t instance) noexcept {
    int64_t base = function_id;
    if (function_id == 4) {
        base = 3;
    } else if (function_id == 18) {
        base = 17;
    }
    return base + static_cast<int64_t>(10000U * instance);
}

void init_weierstrass(BbobInstanceData &data, int64_t rseed) {
    constexpr std::size_t summands = 12;
    data.x_opt = bbob::compute_xopt(data.dimension, rseed);
    data.rot1 = bbob::compute_rotation(data.dimension, rseed + 1000000);
    data.rot2 = bbob::compute_rotation(data.dimension, rseed);
    data.linear_map = bbob::compose_rot_diag_rot(data.rot1, data.rot2, data.dimension, 0.1);
    data.weierstrass_ak.resize(summands);
    data.weierstrass_bk.resize(summands);
    data.weierstrass_f0 = 0.0;
    for (std::size_t k = 0; k < summands; ++k) {
        data.weierstrass_ak[k] = std::pow(0.5, static_cast<double>(k));
        data.weierstrass_bk[k] = std::pow(3.0, static_cast<double>(k));
        data.weierstrass_f0 +=
            data.weierstrass_ak[k] * std::cos(2.0 * BBOB_PI * data.weierstrass_bk[k] * 0.5);
    }
}

void init_schaffers(BbobInstanceData &data, int64_t rseed, double conditioning) {
    const std::size_t dim = data.dimension;
    data.x_opt = bbob::compute_xopt(data.dimension, rseed);
    data.rot1 = bbob::compute_rotation(data.dimension, rseed + 1000000);
    data.rot2 = bbob::compute_rotation(data.dimension, rseed);
    data.linear_map.resize(dim * dim);
    const double sqrt_cond = std::sqrt(conditioning);
    const double denom = static_cast<double>(dim - 1);
    for (std::size_t i = 0; i < dim; ++i) {
        const double scale = std::pow(sqrt_cond, static_cast<double>(i) / denom);
        for (std::size_t j = 0; j < dim; ++j) {
            data.linear_map[i * dim + j] = data.rot2[i * dim + j] * scale;
        }
    }
}

struct PermEntry {
    double value;
    std::size_t index;
};

std::vector<PermEntry> sorted_permutation(std::span<const double> values) {
    std::vector<PermEntry> perm(values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        perm[i] = PermEntry{.value = values[i], .index = i};
    }
    std::ranges::sort(perm, [](const PermEntry &lhs, const PermEntry &rhs) { return lhs.value < rhs.value; });
    return perm;
}

void init_gallagher_local_optima(BbobInstanceData &data, std::span<const double> rand_buf, std::size_t peaks,
                                 double b, double c) {
    const std::size_t dim = data.dimension;
    data.x_opt.resize(dim);
    data.gallagher_x_local.assign(dim * peaks, 0.0);
    for (std::size_t i = 0; i < dim; ++i) {
        data.x_opt[i] = 0.8 * (b * rand_buf[i] - c);
        for (std::size_t j = 0; j < peaks; ++j) {
            double acc = 0.0;
            for (std::size_t k = 0; k < dim; ++k) {
                acc += data.rot1[i * dim + k] * (b * rand_buf[j * dim + k] - c);
            }
            if (j == 0) {
                acc *= 0.8;
            }
            data.gallagher_x_local[i * peaks + j] = acc;
        }
    }
}

void init_gallagher(BbobInstanceData &data, int64_t rseed, std::size_t peaks) {
    const std::size_t dim = data.dimension;
    data.gallagher_peaks = peaks;
    data.rot1 = bbob::compute_rotation(data.dimension, rseed);

    const double maxcondition = 1000.0;
    const double maxcondition1 = peaks == 101 ? std::sqrt(maxcondition) : maxcondition;
    const double b = peaks == 101 ? 10.0 : 9.8;
    const double c = peaks == 101 ? 5.0 : 4.9;

    std::vector<double> rand_buf(peaks * dim, 0.0);
    bbob::bbob_unif(std::span<double>(rand_buf).first(peaks - 1), rseed);

    const auto rperm = sorted_permutation(std::span<const double>(rand_buf).first(peaks - 1));

    std::vector<double> arr_cond(peaks, 0.0);
    arr_cond[0] = maxcondition1;
    data.gallagher_peak_values.resize(peaks);
    data.gallagher_peak_values[0] = 10.0;
    for (std::size_t i = 1; i < peaks; ++i) {
        const double ratio = static_cast<double>(rperm[i - 1].index) / static_cast<double>(peaks - 2);
        arr_cond[i] = std::pow(maxcondition, ratio);
        data.gallagher_peak_values[i] =
            static_cast<double>(i - 1) / static_cast<double>(peaks - 2) * (9.1 - 1.1) + 1.1;
    }

    data.gallagher_arr_scales.resize(peaks * dim);
    for (std::size_t i = 0; i < peaks; ++i) {
        const auto slice = std::span<double>(rand_buf).first(dim);
        bbob::bbob_unif(slice, rseed + static_cast<int64_t>(1000U * i));
        const auto dperm = sorted_permutation(slice);
        for (std::size_t j = 0; j < dim; ++j) {
            const double exp_val = static_cast<double>(dperm[j].index) / static_cast<double>(dim - 1) - 0.5;
            data.gallagher_arr_scales[i * dim + j] = std::pow(arr_cond[i], exp_val);
        }
    }

    bbob::bbob_unif(rand_buf, rseed);
    init_gallagher_local_optima(data, rand_buf, peaks, b, c);
}

void init_rotated_rosenbrock_like(BbobInstanceData &data, int64_t rseed) {
    const std::size_t dim = data.dimension;
    data.rot1 = bbob::compute_rotation(data.dimension, rseed);
    const double factor = std::max(1.0, std::sqrt(static_cast<double>(dim)) / 8.0);
    data.linear_map.resize(dim * dim);
    for (std::size_t i = 0; i < dim * dim; ++i) {
        data.linear_map[i] = factor * data.rot1[i];
    }
    data.x_opt.resize(dim);
    for (std::size_t col = 0; col < dim; ++col) {
        double col_sum = 0.0;
        for (std::size_t row = 0; row < dim; ++row) {
            col_sum += data.rot1[row * dim + col];
        }
        data.x_opt[col] = col_sum / (2.0 * factor);
    }
}

void init_instance_group1_to_3(BbobInstanceData &data, int64_t rseed) {
    const int fid = data.function_id;
    const uint32_t dim = data.dimension;
    switch (fid) {
    case 1:
    case 2:
    case 3:
        data.x_opt = bbob::compute_xopt(dim, rseed);
        return;
    case 4:
        data.x_opt = bbob::compute_xopt(dim, rseed);
        for (std::size_t i = 0; i < dim; i += 2) {
            data.x_opt[i] = std::fabs(data.x_opt[i]);
        }
        return;
    case 5: {
        auto raw = bbob::compute_xopt(dim, rseed);
        data.x_opt.resize(dim);
        for (std::size_t i = 0; i < dim; ++i) {
            data.x_opt[i] = raw[i] < 0.0 ? -5.0 : 5.0;
        }
        return;
    }
    case 6:
    case 13:
        data.x_opt = bbob::compute_xopt(dim, rseed);
        data.rot1 = bbob::compute_rotation(dim, rseed + 1000000);
        data.rot2 = bbob::compute_rotation(dim, rseed);
        data.linear_map = bbob::compose_rot_diag_rot(data.rot1, data.rot2, dim, std::sqrt(10.0));
        return;
    case 7:
        data.x_opt = bbob::compute_xopt(dim, rseed);
        data.rot1 = bbob::compute_rotation(dim, rseed + 1000000);
        data.rot2 = bbob::compute_rotation(dim, rseed);
        return;
    case 8:
        data.x_opt = bbob::compute_xopt(dim, rseed);
        for (double &v : data.x_opt) {
            v *= 0.75;
        }
        return;
    case 9:
        init_rotated_rosenbrock_like(data, rseed);
        return;
    case 10:
    case 11:
    case 14:
        data.x_opt = bbob::compute_xopt(dim, rseed);
        data.rot1 = bbob::compute_rotation(dim, rseed + 1000000);
        return;
    case 12:
        data.x_opt = bbob::compute_xopt(dim, rseed + 1000000);
        data.rot1 = bbob::compute_rotation(dim, rseed + 1000000);
        return;
    default:
        return;
    }
}

void init_instance_group4_to_5(BbobInstanceData &data, int64_t rseed) {
    const int fid = data.function_id;
    const uint32_t dim = data.dimension;
    switch (fid) {
    case 15:
        data.x_opt = bbob::compute_xopt(dim, rseed);
        data.rot1 = bbob::compute_rotation(dim, rseed + 1000000);
        data.rot2 = bbob::compute_rotation(dim, rseed);
        data.linear_map = bbob::compose_rot_diag_rot(data.rot1, data.rot2, dim, std::sqrt(10.0));
        return;
    case 16:
        init_weierstrass(data, rseed);
        return;
    case 17:
        init_schaffers(data, rseed, 10.0);
        return;
    case 18:
        init_schaffers(data, rseed, 1000.0);
        return;
    case 19:
        init_rotated_rosenbrock_like(data, rseed);
        return;
    case 20: {
        std::vector<double> u(dim, 0.0);
        bbob::bbob_unif(u, rseed);
        data.sign_vec.resize(dim);
        data.x_opt.resize(dim);
        for (std::size_t i = 0; i < dim; ++i) {
            data.sign_vec[i] = u[i] < 0.5 ? -1.0 : 1.0;
            data.x_opt[i] = data.sign_vec[i] * 0.5 * 4.2096874637;
        }
        return;
    }
    case 21:
        init_gallagher(data, rseed, 101);
        return;
    case 22:
        init_gallagher(data, rseed, 21);
        return;
    case 23:
        data.x_opt = bbob::compute_xopt(dim, rseed);
        data.rot1 = bbob::compute_rotation(dim, rseed + 1000000);
        data.rot2 = bbob::compute_rotation(dim, rseed);
        data.linear_map = bbob::compose_rot_diag_rot(data.rot1, data.rot2, dim, 10.0);
        return;
    case 24: {
        data.rot1 = bbob::compute_rotation(dim, rseed + 1000000);
        data.rot2 = bbob::compute_rotation(dim, rseed);
        std::vector<double> g(dim, 0.0);
        bbob::bbob_gauss(g, rseed);
        data.x_opt.resize(dim);
        for (std::size_t i = 0; i < dim; ++i) {
            data.x_opt[i] = g[i] < 0.0 ? -1.25 : 1.25;
        }
        return;
    }
    default:
        return;
    }
}

std::shared_ptr<const BbobInstanceData> build_instance(int function_id, uint32_t dimension,
                                                       uint32_t instance) {
    auto data = std::make_shared<BbobInstanceData>();
    data->function_id = function_id;
    data->dimension = dimension;
    data->instance = instance;
    data->f_opt = bbob::compute_fopt(function_id, instance);

    const int64_t rseed = effective_rseed(function_id, instance);
    if (function_id <= 14) {
        init_instance_group1_to_3(*data, rseed);
    } else {
        init_instance_group4_to_5(*data, rseed);
    }
    return data;
}

double eval_rastrigin_raw(std::span<const double> z) noexcept {
    double sum1 = 0.0;
    double sum2 = 0.0;
    for (const double zi : z) {
        sum1 += std::cos(2.0 * BBOB_PI * zi);
        sum2 += zi * zi;
    }
    return 10.0 * (static_cast<double>(z.size()) - sum1) + sum2;
}

double eval_rosenbrock_raw(std::span<const double> z) noexcept {
    double s1 = 0.0;
    double s2 = 0.0;
    for (std::size_t i = 0; i + 1 < z.size(); ++i) {
        const double d1 = z[i] * z[i] - z[i + 1];
        const double d2 = z[i] - 1.0;
        s1 += d1 * d1;
        s2 += d2 * d2;
    }
    return 100.0 * s1 + s2;
}

double eval_ellipsoid_raw(std::span<const double> z, double conditioning) noexcept {
    const double denom = static_cast<double>(z.size() - 1);
    double sum = z[0] * z[0];
    for (std::size_t i = 1; i < z.size(); ++i) {
        sum += std::pow(conditioning, static_cast<double>(i) / denom) * z[i] * z[i];
    }
    return sum;
}

std::vector<double> shifted(std::span<const double> x, const std::vector<double> &x_opt) {
    std::vector<double> out(x.size());
    for (std::size_t i = 0; i < x.size(); ++i) {
        out[i] = x[i] - x_opt[i];
    }
    return out;
}

double eval_group1(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    switch (data.function_id) {
    case 1: {
        double sum = 0.0;
        for (std::size_t i = 0; i < dim; ++i) {
            const double d = x[i] - data.x_opt[i];
            sum += d * d;
        }
        return sum + data.f_opt;
    }
    case 2: {
        auto z = shifted(x, data.x_opt);
        bbob::apply_t_osz(z);
        return eval_ellipsoid_raw(z, 1.0e6) + data.f_opt;
    }
    case 3: {
        auto z = shifted(x, data.x_opt);
        bbob::apply_t_osz(z);
        bbob::apply_t_asy(z, 0.2);
        bbob::apply_conditioning(z, 10.0);
        return eval_rastrigin_raw(z) + data.f_opt;
    }
    case 4: {
        auto z = shifted(x, data.x_opt);
        bbob::apply_t_osz(z);
        bbob::apply_brs(z);
        return eval_rastrigin_raw(z) + data.f_opt + 100.0 * bbob::boundary_penalty(x);
    }
    case 5: {
        const double denom = static_cast<double>(dim - 1);
        double sum = 0.0;
        for (std::size_t i = 0; i < dim; ++i) {
            const double mag = std::pow(10.0, static_cast<double>(i) / denom);
            const double si = data.x_opt[i] > 0.0 ? mag : -mag;
            const double x_clamped = (x[i] * data.x_opt[i] < 25.0) ? x[i] : data.x_opt[i];
            sum += 5.0 * mag - si * x_clamped;
        }
        return sum + data.f_opt;
    }
    default:
        return 0.0;
    }
}

double eval_step_ellipsoid(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    const double denom = static_cast<double>(dim - 1);
    const double pen = bbob::boundary_penalty(x);
    const auto dx = shifted(x, data.x_opt);
    std::vector<double> z_hat(dim, 0.0);
    bbob::mat_vec_mul(data.rot2, dx, z_hat);
    for (std::size_t i = 0; i < dim; ++i) {
        z_hat[i] *= std::sqrt(std::pow(10.0, static_cast<double>(i) / denom));
    }
    const double x1 = z_hat[0];
    for (double &val : z_hat) {
        val = std::fabs(val) > 0.5 ? bbob_round(val) : bbob_round(10.0 * val) / 10.0;
    }
    std::vector<double> xx(dim, 0.0);
    bbob::mat_vec_mul(data.rot1, z_hat, xx);
    double sum = 0.0;
    for (std::size_t i = 0; i < dim; ++i) {
        sum += std::pow(100.0, static_cast<double>(i) / denom) * xx[i] * xx[i];
    }
    return 0.1 * std::max(std::fabs(x1) * 1.0e-4, sum) + pen + data.f_opt;
}

double eval_group2(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    switch (data.function_id) {
    case 6: {
        const auto dx = shifted(x, data.x_opt);
        std::vector<double> z(dim, 0.0);
        bbob::mat_vec_mul(data.linear_map, dx, z);
        double raw = 0.0;
        for (std::size_t i = 0; i < dim; ++i) {
            const double w = (data.x_opt[i] * z[i] > 0.0) ? 1.0e4 : 1.0;
            raw += w * z[i] * z[i];
        }
        return std::pow(bbob::t_osz_scalar(raw), 0.9) + data.f_opt;
    }
    case 7:
        return eval_step_ellipsoid(x, data);
    case 8: {
        const double factor = std::max(1.0, std::sqrt(static_cast<double>(dim)) / 8.0);
        std::vector<double> z(dim, 0.0);
        for (std::size_t i = 0; i < dim; ++i) {
            z[i] = factor * (x[i] - data.x_opt[i]) + 1.0;
        }
        return eval_rosenbrock_raw(z) + data.f_opt;
    }
    case 9: {
        std::vector<double> z(dim, 0.0);
        bbob::mat_vec_mul(data.linear_map, x, z);
        for (double &val : z) {
            val += 0.5;
        }
        return eval_rosenbrock_raw(z) + data.f_opt;
    }
    default:
        return 0.0;
    }
}

double eval_group3(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    const auto dx = shifted(x, data.x_opt);
    std::vector<double> z(dim, 0.0);
    switch (data.function_id) {
    case 10:
        bbob::mat_vec_mul(data.rot1, dx, z);
        bbob::apply_t_osz(z);
        return eval_ellipsoid_raw(z, 1.0e6) + data.f_opt;
    case 11: {
        bbob::mat_vec_mul(data.rot1, dx, z);
        bbob::apply_t_osz(z);
        double sum = 1.0e6 * z[0] * z[0];
        for (std::size_t i = 1; i < dim; ++i) {
            sum += z[i] * z[i];
        }
        return sum + data.f_opt;
    }
    case 12: {
        std::vector<double> tmp(dim, 0.0);
        bbob::mat_vec_mul(data.rot1, dx, tmp);
        bbob::apply_t_asy(tmp, 0.5);
        bbob::mat_vec_mul(data.rot1, tmp, z);
        double sum = z[0] * z[0];
        for (std::size_t i = 1; i < dim; ++i) {
            sum += 1.0e6 * z[i] * z[i];
        }
        return sum + data.f_opt;
    }
    case 13: {
        bbob::mat_vec_mul(data.linear_map, dx, z);
        double tail = 0.0;
        for (std::size_t i = 1; i < dim; ++i) {
            tail += z[i] * z[i];
        }
        return z[0] * z[0] + 100.0 * std::sqrt(tail) + data.f_opt;
    }
    case 14: {
        bbob::mat_vec_mul(data.rot1, dx, z);
        const double denom = static_cast<double>(dim - 1);
        double sum = 0.0;
        for (std::size_t i = 0; i < dim; ++i) {
            sum += std::pow(std::fabs(z[i]), 2.0 + 4.0 * static_cast<double>(i) / denom);
        }
        return std::sqrt(sum) + data.f_opt;
    }
    default:
        return 0.0;
    }
}

double eval_group4(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    const auto dx = shifted(x, data.x_opt);
    std::vector<double> tmp(dim, 0.0);
    std::vector<double> z(dim, 0.0);
    bbob::mat_vec_mul(data.rot1, dx, tmp);

    switch (data.function_id) {
    case 15:
        bbob::apply_t_osz(tmp);
        bbob::apply_t_asy(tmp, 0.2);
        bbob::mat_vec_mul(data.linear_map, tmp, z);
        return eval_rastrigin_raw(z) + data.f_opt;
    case 16: {
        bbob::apply_t_osz(tmp);
        bbob::mat_vec_mul(data.linear_map, tmp, z);
        double sum = 0.0;
        for (const double zi : z) {
            for (std::size_t k = 0; k < data.weierstrass_ak.size(); ++k) {
                sum += std::cos(2.0 * BBOB_PI * (zi + 0.5) * data.weierstrass_bk[k]) * data.weierstrass_ak[k];
            }
        }
        const double raw = 10.0 * std::pow(sum / static_cast<double>(dim) - data.weierstrass_f0, 3.0);
        return raw + (10.0 / static_cast<double>(dim)) * bbob::boundary_penalty(x) + data.f_opt;
    }
    case 17:
    case 18: {
        bbob::apply_t_asy(tmp, 0.5);
        bbob::mat_vec_mul(data.linear_map, tmp, z);
        double acc = 0.0;
        for (std::size_t i = 0; i + 1 < dim; ++i) {
            const double sq = z[i] * z[i] + z[i + 1] * z[i + 1];
            const double s_term = std::sin(50.0 * std::pow(sq, 0.1));
            acc += std::pow(sq, 0.25) * (1.0 + s_term * s_term);
        }
        const double mean = acc / static_cast<double>(dim - 1);
        return mean * mean + 10.0 * bbob::boundary_penalty(x) + data.f_opt;
    }
    default:
        return 0.0;
    }
}

double eval_schwefel_bbob(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    std::vector<double> x2(dim, 0.0);
    for (std::size_t i = 0; i < dim; ++i) {
        x2[i] = 2.0 * data.sign_vec[i] * x[i];
    }
    std::vector<double> z(dim, 0.0);
    z[0] = x2[0];
    for (std::size_t i = 1; i < dim; ++i) {
        z[i] = x2[i] + 0.25 * (x2[i - 1] - 2.0 * std::fabs(data.x_opt[i - 1]));
    }
    for (std::size_t i = 0; i < dim; ++i) {
        z[i] -= 2.0 * std::fabs(data.x_opt[i]);
    }
    bbob::apply_conditioning(z, 10.0);
    double penalty = 0.0;
    double sum = 0.0;
    for (std::size_t i = 0; i < dim; ++i) {
        const double zi = 100.0 * (z[i] + 2.0 * std::fabs(data.x_opt[i]));
        const double over = std::fabs(zi) - 500.0;
        if (over > 0.0) {
            penalty += over * over;
        }
        sum += zi * std::sin(std::sqrt(std::fabs(zi)));
    }
    return 0.01 * (penalty + 418.9828872724339 - sum / static_cast<double>(dim)) + data.f_opt;
}

double eval_gallagher_bbob(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    const std::size_t peaks = data.gallagher_peaks;
    const double fac = -0.5 / static_cast<double>(dim);
    std::vector<double> tmx(dim, 0.0);
    bbob::mat_vec_mul(data.rot1, x, tmx);

    double best_peak = 0.0;
    for (std::size_t i = 0; i < peaks; ++i) {
        double quad = 0.0;
        for (std::size_t j = 0; j < dim; ++j) {
            const double diff = tmx[j] - data.gallagher_x_local[j * peaks + i];
            quad += data.gallagher_arr_scales[i * dim + j] * diff * diff;
        }
        const double val = data.gallagher_peak_values[i] * std::exp(fac * quad);
        best_peak = std::max(best_peak, val);
    }
    const double f_osz = bbob::t_osz_scalar(10.0 - best_peak);
    return f_osz * f_osz + bbob::boundary_penalty(x) + data.f_opt;
}

double eval_lunacek_bbob(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    constexpr double mu0 = 2.5;
    constexpr double d = 1.0;
    const double n_dbl = static_cast<double>(dim);
    const double s = 1.0 - 0.5 / (std::sqrt(n_dbl + 20.0) - 4.1);
    const double mu1 = -std::sqrt((mu0 * mu0 - d) / s);
    const double denom = static_cast<double>(dim - 1);

    std::vector<double> x_hat(dim, 0.0);
    std::vector<double> diff0(dim, 0.0);
    for (std::size_t i = 0; i < dim; ++i) {
        x_hat[i] = data.x_opt[i] < 0.0 ? (-2.0 * x[i]) : (2.0 * x[i]);
        diff0[i] = x_hat[i] - mu0;
    }

    std::vector<double> tmp(dim, 0.0);
    bbob::mat_vec_mul(data.rot2, diff0, tmp);
    for (std::size_t i = 0; i < dim; ++i) {
        tmp[i] *= std::pow(10.0, static_cast<double>(i) / denom);
    }
    std::vector<double> z(dim, 0.0);
    bbob::mat_vec_mul(data.rot1, tmp, z);

    double sum1 = 0.0;
    double sum2 = 0.0;
    double sum3 = 0.0;
    for (std::size_t i = 0; i < dim; ++i) {
        const double d0 = x_hat[i] - mu0;
        const double d1 = x_hat[i] - mu1;
        sum1 += d0 * d0;
        sum2 += d1 * d1;
        sum3 += std::cos(2.0 * BBOB_PI * z[i]);
    }
    const double pen = bbob::boundary_penalty(x);
    return std::min(sum1, d * n_dbl + s * sum2) + 10.0 * (n_dbl - sum3) + 1.0e4 * pen + data.f_opt;
}

double eval_group5(std::span<const double> x, const BbobInstanceData &data) {
    const std::size_t dim = data.dimension;
    switch (data.function_id) {
    case 19: {
        std::vector<double> z(dim, 0.0);
        bbob::mat_vec_mul(data.linear_map, x, z);
        for (double &val : z) {
            val += 0.5;
        }
        double sum = 0.0;
        for (std::size_t i = 0; i + 1 < dim; ++i) {
            const double c1 = z[i] * z[i] - z[i + 1];
            const double c2 = 1.0 - z[i];
            const double t = 100.0 * c1 * c1 + c2 * c2;
            sum += t / 4000.0 - std::cos(t);
        }
        return 10.0 + 10.0 * sum / static_cast<double>(dim - 1) + data.f_opt;
    }
    case 20:
        return eval_schwefel_bbob(x, data);
    case 21:
    case 22:
        return eval_gallagher_bbob(x, data);
    case 23: {
        const auto dx = shifted(x, data.x_opt);
        std::vector<double> z(dim, 0.0);
        bbob::mat_vec_mul(data.linear_map, dx, z);
        const double n_dbl = static_cast<double>(dim);
        const double exp_power = 10.0 / std::pow(n_dbl, 1.2);
        double prod = 1.0;
        for (std::size_t i = 0; i < dim; ++i) {
            double acc = 0.0;
            double two_pow = 2.0;
            for (int j = 1; j <= 32; ++j) {
                const double scaled = two_pow * z[i];
                acc += std::fabs(scaled - bbob_round(scaled)) / two_pow;
                two_pow *= 2.0;
            }
            prod *= std::pow(1.0 + static_cast<double>(i + 1) * acc, exp_power);
        }
        const double raw = (10.0 / (n_dbl * n_dbl)) * (prod - 1.0);
        return raw + bbob::boundary_penalty(x) + data.f_opt;
    }
    case 24:
        return eval_lunacek_bbob(x, data);
    default:
        return 0.0;
    }
}

} // namespace

BbobFunction::BbobFunction(int function_id, uint32_t dimension, uint32_t instance) {
    if (function_id < 1 or function_id > 24) {
        throw std::invalid_argument(std::format("BBOB function ID must be in [1, 24], got {}", function_id));
    }
    if (dimension < 2) {
        throw std::invalid_argument(std::format("BBOB requires dimension >= 2, got {}", dimension));
    }
    if (instance == 0) {
        throw std::invalid_argument("BBOB instance must be >= 1");
    }
    data_ = build_instance(function_id, dimension, instance);
    n_dimensions_ = dimension;
    lowerbound_ = vd(dimension, -5.0);
    upperbound_ = vd(dimension, 5.0);
}

BbobFunction::BbobFunction(std::shared_ptr<const bbob::BbobInstanceData> data) : data_(std::move(data)) {
    n_dimensions_ = data_->dimension;
    lowerbound_ = vd(n_dimensions_, -5.0);
    upperbound_ = vd(n_dimensions_, 5.0);
}

double BbobFunction::evaluate(std::span<const double> x) const {
    if (x.size() != n_dimensions_) {
        throw std::invalid_argument(std::format("BBOB f{} expects {} dimensions, got {}", data_->function_id,
                                                n_dimensions_, x.size()));
    }
    const int fid = data_->function_id;
    if (fid <= 5) {
        return eval_group1(x, *data_);
    }
    if (fid <= 9) {
        return eval_group2(x, *data_);
    }
    if (fid <= 14) {
        return eval_group3(x, *data_);
    }
    if (fid <= 18) {
        return eval_group4(x, *data_);
    }
    return eval_group5(x, *data_);
}

std::string BbobFunction::name() const {
    return std::format("{} (D={}, instance={})", BBOB_NAMES[static_cast<std::size_t>(data_->function_id - 1)],
                       n_dimensions_, data_->instance);
}

std::string BbobFunction::description() const {
    return std::format("{} on [-5, 5]^{}, instance {}, f* = {:.2f}.",
                       BBOB_NAMES[static_cast<std::size_t>(data_->function_id - 1)], n_dimensions_,
                       data_->instance, data_->f_opt);
}

std::optional<double> BbobFunction::optimum_value() const { return data_->f_opt; }

std::optional<vd> BbobFunction::optimum_position() const { return data_->x_opt; }

std::unique_ptr<ProblemBase> BbobFunction::clone() const {
    return std::unique_ptr<ProblemBase>(new BbobFunction(data_));
}
