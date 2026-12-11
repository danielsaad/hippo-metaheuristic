#include "benchmark/cec/cec_base_functions.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace cec {

namespace {

void rotate_vec(std::span<const double> in, std::span<double> out, std::span<const double> rot) {
    const std::size_t nx = in.size();
    for (std::size_t i = 0; i < nx; ++i) {
        double acc = 0.0;
        const std::size_t row = i * nx;
        for (std::size_t j = 0; j < nx; ++j) {
            acc += in[j] * rot[row + j];
        }
        out[i] = acc;
    }
}

double schwefel_term(double zi, std::size_t nx) {
    if (zi > 500.0) {
        const double mod_val = 500.0 - std::fmod(zi, 500.0);
        const double tmp = (zi - 500.0) / 100.0;
        return -mod_val * std::sin(std::sqrt(mod_val)) + (tmp * tmp) / static_cast<double>(nx);
    }
    if (zi < -500.0) {
        const double abs_mod = std::fmod(std::fabs(zi), 500.0);
        const double tmp = (zi + 500.0) / 100.0;
        return -(-500.0 + abs_mod) * std::sin(std::sqrt(500.0 - abs_mod)) +
               (tmp * tmp) / static_cast<double>(nx);
    }
    return -zi * std::sin(std::sqrt(std::fabs(zi)));
}

double escaffer6_pair(double a, double b) {
    const double sq_sum = a * a + b * b;
    const double sin_val = std::sin(std::sqrt(sq_sum));
    const double denom = 1.0 + 0.001 * sq_sum;
    return 0.5 + (sin_val * sin_val - 0.5) / (denom * denom);
}

} // namespace

void shift_and_rotate(std::span<const double> x, std::span<double> z_out, std::span<double> y_buf,
                      std::span<const double> shift, std::span<const double> rot, double sh_rate,
                      bool use_shift, bool use_rot) {
    const std::size_t nx = x.size();
    if (use_shift and use_rot) {
        for (std::size_t i = 0; i < nx; ++i) {
            y_buf[i] = (x[i] - shift[i]) * sh_rate;
        }
        rotate_vec(y_buf.first(nx), z_out.first(nx), rot);
    } else if (use_shift) {
        for (std::size_t i = 0; i < nx; ++i) {
            z_out[i] = (x[i] - shift[i]) * sh_rate;
        }
    } else if (use_rot) {
        for (std::size_t i = 0; i < nx; ++i) {
            y_buf[i] = x[i] * sh_rate;
        }
        rotate_vec(y_buf.first(nx), z_out.first(nx), rot);
    } else {
        for (std::size_t i = 0; i < nx; ++i) {
            z_out[i] = x[i] * sh_rate;
        }
    }
}

double ellips_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                   bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    double sum = 0.0;
    const double denom = nx > 1 ? static_cast<double>(nx - 1) : 1.0;
    for (std::size_t i = 0; i < nx; ++i) {
        sum += std::pow(10.0, 6.0 * static_cast<double>(i) / denom) * scratch.z[i] * scratch.z[i];
    }
    return sum;
}

double bent_cigar_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                       bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    double sum = scratch.z[0] * scratch.z[0];
    for (std::size_t i = 1; i < nx; ++i) {
        sum += 1.0e6 * scratch.z[i] * scratch.z[i];
    }
    return sum;
}

double discus_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                   bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    double sum = 1.0e6 * scratch.z[0] * scratch.z[0];
    for (std::size_t i = 1; i < nx; ++i) {
        sum += scratch.z[i] * scratch.z[i];
    }
    return sum;
}

double sum_diff_pow_func(std::span<const double> x, std::span<const double> shift,
                         std::span<const double> rot, bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    double sum = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        sum += std::pow(std::fabs(scratch.z[i]), static_cast<double>(i + 1));
    }
    return sum;
}

double zakharov_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    double sum1 = 0.0;
    double sum2 = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        const double zi = scratch.z[i];
        sum1 += zi * zi;
        sum2 += 0.5 * static_cast<double>(i + 1) * zi;
    }
    const double s2_sq = sum2 * sum2;
    return sum1 + s2_sq + s2_sq * s2_sq;
}

double rosenbrock_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                       bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 2.048 / 100.0, use_shift, use_rot);
    scratch.z[0] += 1.0;
    double sum = 0.0;
    for (std::size_t i = 0; i + 1 < nx; ++i) {
        scratch.z[i + 1] += 1.0;
        const double tmp1 = scratch.z[i] * scratch.z[i] - scratch.z[i + 1];
        const double tmp2 = scratch.z[i] - 1.0;
        sum += 100.0 * tmp1 * tmp1 + tmp2 * tmp2;
    }
    return sum;
}

double schaffer_f7_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                        bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    // Matches official CEC17/CEC22 reference code which indexes scratch.y[0..nx-1].
    double sum = 0.0;
    for (std::size_t i = 0; i + 1 < nx; ++i) {
        const double si = std::sqrt(scratch.y[i] * scratch.y[i] + scratch.y[i + 1] * scratch.y[i + 1]);
        const double tmp = std::sin(50.0 * std::pow(si, 0.2));
        const double sqrt_si = std::sqrt(si);
        sum += sqrt_si + sqrt_si * tmp * tmp;
    }
    const double denom = static_cast<double>(nx - 1);
    return (sum * sum) / (denom * denom);
}

double ackley_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                   bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    double sum1 = 0.0;
    double sum2 = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        sum1 += scratch.z[i] * scratch.z[i];
        sum2 += std::cos(2.0 * CEC_PI * scratch.z[i]);
    }
    const double n_dbl = static_cast<double>(nx);
    return CEC_E - 20.0 * std::exp(-0.2 * std::sqrt(sum1 / n_dbl)) - std::exp(sum2 / n_dbl) + 20.0;
}

double weierstrass_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                        bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 0.5 / 100.0, use_shift, use_rot);
    constexpr double a = 0.5;
    constexpr double b = 3.0;
    constexpr int k_max = 20;

    double sum2 = 0.0;
    for (int j = 0; j <= k_max; ++j) {
        sum2 += std::pow(a, j) * std::cos(2.0 * CEC_PI * std::pow(b, j) * 0.5);
    }

    double total = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        double term = 0.0;
        for (int j = 0; j <= k_max; ++j) {
            term += std::pow(a, j) * std::cos(2.0 * CEC_PI * std::pow(b, j) * (scratch.z[i] + 0.5));
        }
        total += term;
    }
    return total - static_cast<double>(nx) * sum2;
}

double griewank_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 600.0 / 100.0, use_shift, use_rot);
    double sum = 0.0;
    double prod = 1.0;
    for (std::size_t i = 0; i < nx; ++i) {
        sum += scratch.z[i] * scratch.z[i];
        prod *= std::cos(scratch.z[i] / std::sqrt(1.0 + static_cast<double>(i)));
    }
    return 1.0 + sum / 4000.0 - prod;
}

double rastrigin_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                      bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 5.12 / 100.0, use_shift, use_rot);
    double sum = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        const double zi = scratch.z[i];
        sum += zi * zi - 10.0 * std::cos(2.0 * CEC_PI * zi) + 10.0;
    }
    return sum;
}

double step_rastrigin_func(std::span<const double> x, std::span<const double> shift,
                           std::span<const double> rot, bool use_shift, bool use_rot, CecScratch &scratch) {
    // In official CEC17/CEC22 C++ code, sr_func overwrites y right after the pre-step loop,
    // so step_rastrigin_func evaluates identically to rastrigin_func without reading uninitialized state.
    return rastrigin_func(x, shift, rot, use_shift, use_rot, scratch);
}

double schwefel_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1000.0 / 100.0, use_shift, use_rot);
    double sum = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        const double zi = scratch.z[i] + 4.209687462275036e+002;
        sum += schwefel_term(zi, nx);
    }
    return sum + 4.189828872724338e+002 * static_cast<double>(nx);
}

double katsuura_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 5.0 / 100.0, use_shift, use_rot);
    const double n_dbl = static_cast<double>(nx);
    const double exp_power = 10.0 / std::pow(n_dbl, 1.2);

    double prod = 1.0;
    for (std::size_t i = 0; i < nx; ++i) {
        double temp = 0.0;
        double two_pow_j = 2.0;
        for (int j = 1; j <= 32; ++j) {
            const double tmp2 = two_pow_j * scratch.z[i];
            temp += std::fabs(tmp2 - std::floor(tmp2 + 0.5)) / two_pow_j;
            two_pow_j *= 2.0;
        }
        prod *= std::pow(1.0 + static_cast<double>(i + 1) * temp, exp_power);
    }
    const double factor = 10.0 / (n_dbl * n_dbl);
    return prod * factor - factor;
}

double bi_rastrigin_func(std::span<const double> x, std::span<const double> shift,
                         std::span<const double> rot, bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    constexpr double mu0 = 2.5;
    constexpr double d = 1.0;
    const double n_dbl = static_cast<double>(nx);
    const double s = 1.0 - 1.0 / (2.0 * std::sqrt(n_dbl + 20.0) - 8.2);
    const double mu1 = -std::sqrt((mu0 * mu0 - d) / s);

    for (std::size_t i = 0; i < nx; ++i) {
        const double shifted = use_shift ? (x[i] - shift[i]) : x[i];
        double scaled = 2.0 * shifted * (10.0 / 100.0);
        if (shift[i] < 0.0) {
            scaled = -scaled;
        }
        scratch.z[i] = scaled;
        scratch.aux[i] = scaled + mu0;
    }

    double tmp1 = 0.0;
    double tmp2 = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        const double d0 = scratch.aux[i] - mu0;
        const double d1 = scratch.aux[i] - mu1;
        tmp1 += d0 * d0;
        tmp2 += d1 * d1;
    }
    tmp2 = s * tmp2 + d * n_dbl;

    double cos_sum = 0.0;
    if (use_rot) {
        rotate_vec(std::span<const double>(scratch.z).first(nx), std::span<double>(scratch.y).first(nx), rot);
        for (std::size_t i = 0; i < nx; ++i) {
            cos_sum += std::cos(2.0 * CEC_PI * scratch.y[i]);
        }
    } else {
        for (std::size_t i = 0; i < nx; ++i) {
            cos_sum += std::cos(2.0 * CEC_PI * scratch.z[i]);
        }
    }

    const double base = tmp1 < tmp2 ? tmp1 : tmp2;
    return base + 10.0 * (n_dbl - cos_sum);
}

double grie_rosen_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                       bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 5.0 / 100.0, use_shift, use_rot);
    scratch.z[0] += 1.0;
    double sum = 0.0;
    for (std::size_t i = 0; i + 1 < nx; ++i) {
        scratch.z[i + 1] += 1.0;
        const double tmp1 = scratch.z[i] * scratch.z[i] - scratch.z[i + 1];
        const double tmp2 = scratch.z[i] - 1.0;
        const double temp = 100.0 * tmp1 * tmp1 + tmp2 * tmp2;
        sum += (temp * temp) / 4000.0 - std::cos(temp) + 1.0;
    }
    const double tmp1 = scratch.z[nx - 1] * scratch.z[nx - 1] - scratch.z[0];
    const double tmp2 = scratch.z[nx - 1] - 1.0;
    const double temp = 100.0 * tmp1 * tmp1 + tmp2 * tmp2;
    sum += (temp * temp) / 4000.0 - std::cos(temp) + 1.0;
    return sum;
}

double escaffer6_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                      bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    double sum = 0.0;
    for (std::size_t i = 0; i + 1 < nx; ++i) {
        sum += escaffer6_pair(scratch.z[i], scratch.z[i + 1]);
    }
    sum += escaffer6_pair(scratch.z[nx - 1], scratch.z[0]);
    return sum;
}

double happycat_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 5.0 / 100.0, use_shift, use_rot);
    double r2 = 0.0;
    double sum_z = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        const double zi = scratch.z[i] - 1.0;
        r2 += zi * zi;
        sum_z += zi;
    }
    const double n_dbl = static_cast<double>(nx);
    return std::pow(std::fabs(r2 - n_dbl), 0.25) + (0.5 * r2 + sum_z) / n_dbl + 0.5;
}

double hgbat_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                  bool use_shift, bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 5.0 / 100.0, use_shift, use_rot);
    double r2 = 0.0;
    double sum_z = 0.0;
    for (std::size_t i = 0; i < nx; ++i) {
        const double zi = scratch.z[i] - 1.0;
        r2 += zi * zi;
        sum_z += zi;
    }
    const double n_dbl = static_cast<double>(nx);
    return std::sqrt(std::fabs(r2 * r2 - sum_z * sum_z)) + (0.5 * r2 + sum_z) / n_dbl + 0.5;
}

double levy_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 bool use_shift, bool use_rot, double w_offset, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    for (std::size_t i = 0; i < nx; ++i) {
        scratch.aux[i] = 1.0 + (scratch.z[i] - w_offset) / 4.0;
    }

    const double sin0 = std::sin(CEC_PI * scratch.aux[0]);
    const double w_last = scratch.aux[nx - 1];
    const double sin_last = std::sin(2.0 * CEC_PI * w_last);
    double sum = sin0 * sin0 + (w_last - 1.0) * (w_last - 1.0) * (1.0 + sin_last * sin_last);

    for (std::size_t i = 0; i + 1 < nx; ++i) {
        const double wi = scratch.aux[i];
        const double sin_w = std::sin(CEC_PI * wi + 1.0);
        sum += (wi - 1.0) * (wi - 1.0) * (1.0 + 10.0 * sin_w * sin_w);
    }
    return sum;
}

void compute_hybrid_splits(std::size_t nx, std::span<const double> proportions,
                           std::span<std::size_t> offsets, std::span<std::size_t> lengths) {
    const std::size_t cf_num = proportions.size();
    std::size_t used = 0;
    for (std::size_t i = 0; i + 1 < cf_num; ++i) {
        lengths[i] = static_cast<std::size_t>(std::ceil(proportions[i] * static_cast<double>(nx)));
        used += lengths[i];
    }
    lengths[cf_num - 1] = nx - used;
    offsets[0] = 0;
    for (std::size_t i = 1; i < cf_num; ++i) {
        offsets[i] = offsets[i - 1] + lengths[i - 1];
    }
}

void prepare_hybrid_input(std::span<const double> x, std::span<const double> shift,
                          std::span<const double> rot, std::span<const int> shuffle, bool use_shift,
                          bool use_rot, CecScratch &scratch) {
    const std::size_t nx = x.size();
    shift_and_rotate(x, scratch.z, scratch.y, shift, rot, 1.0, use_shift, use_rot);
    for (std::size_t i = 0; i < nx; ++i) {
        scratch.y[i] = scratch.z[static_cast<std::size_t>(shuffle[i])];
    }
}

double compose_functions(std::span<const double> x, std::span<const double> all_shifts,
                         std::span<const double> delta, std::span<const double> bias, std::span<double> fit) {
    const std::size_t cf_num = fit.size();
    const std::size_t nx = x.size();
    std::vector<double> w(cf_num, 0.0);
    double w_max = 0.0;

    for (std::size_t i = 0; i < cf_num; ++i) {
        fit[i] += bias[i];
        double dist_sq = 0.0;
        const std::size_t row = i * nx;
        for (std::size_t j = 0; j < nx; ++j) {
            const double diff = x[j] - all_shifts[row + j];
            dist_sq += diff * diff;
        }
        if (dist_sq != 0.0) {
            w[i] = std::pow(1.0 / dist_sq, 0.5) *
                   std::exp(-dist_sq / (2.0 * static_cast<double>(nx) * delta[i] * delta[i]));
        } else {
            w[i] = CEC_INF;
        }
        w_max = std::max(w_max, w[i]);
    }

    double w_sum = 0.0;
    if (w_max == 0.0) {
        for (std::size_t i = 0; i < cf_num; ++i) {
            w[i] = 1.0;
        }
        w_sum = static_cast<double>(cf_num);
    } else {
        for (std::size_t i = 0; i < cf_num; ++i) {
            w_sum += w[i];
        }
    }

    double result = 0.0;
    for (std::size_t i = 0; i < cf_num; ++i) {
        result += (w[i] / w_sum) * fit[i];
    }
    return result;
}

} // namespace cec
