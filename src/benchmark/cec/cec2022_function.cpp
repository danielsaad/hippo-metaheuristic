#include "benchmark/cec/cec2022_function.hpp"
#include "benchmark/benchmark_spec.hpp"
#include "benchmark/cec/cec_base_functions.hpp"

#include <array>
#include <format>
#include <stdexcept>
#include <utility>

namespace {

using cec::CecScratch;

constexpr std::array<const char *, 12> CEC2022_NAMES = {
    "CEC 2022 F1: Shifted and Full Rotated Zakharov",
    "CEC 2022 F2: Shifted and Full Rotated Rosenbrock",
    "CEC 2022 F3: Shifted and Full Rotated Expanded Schaffer's f6",
    "CEC 2022 F4: Shifted and Full Rotated Non-Continuous Rastrigin",
    "CEC 2022 F5: Shifted and Full Rotated Levy",
    "CEC 2022 F6: Hybrid Function 1 (N=3)",
    "CEC 2022 F7: Hybrid Function 2 (N=6)",
    "CEC 2022 F8: Hybrid Function 3 (N=5)",
    "CEC 2022 F9: Composition Function 1 (N=5)",
    "CEC 2022 F10: Composition Function 2 (N=3)",
    "CEC 2022 F11: Composition Function 3 (N=5)",
    "CEC 2022 F12: Composition Function 4 (N=6)",
};

constexpr std::array<double, 12> CEC2022_OPTIMA = {
    300.0, 400.0, 600.0, 800.0, 900.0, 1800.0, 2000.0, 2200.0, 2300.0, 2400.0, 2600.0, 2700.0,
};

std::span<const double> shift_slice(const cec::CecTransformData &data, std::size_t comp) {
    const std::size_t nx = data.dimension;
    return std::span<const double>(data.shift).subspan(comp * nx, nx);
}

std::span<const double> rot_slice(const cec::CecTransformData &data, std::size_t comp) {
    const std::size_t nx = data.dimension;
    return std::span<const double>(data.rotation).subspan(comp * nx * nx, nx * nx);
}

double eval_cec22_hf1(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 3> props = {0.4, 0.4, 0.2};
    std::array<std::size_t, 3> off{};
    std::array<std::size_t, 3> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    const auto s = shift_slice(data, 0);
    const auto r = rot_slice(data, 0);
    cec::prepare_hybrid_input(x, s, r, data.shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::bent_cigar_func(y.subspan(off[0], len[0]), s, r, false, false, scratch) +
           cec::hgbat_func(y.subspan(off[1], len[1]), s, r, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[2], len[2]), s, r, false, false, scratch);
}

double eval_cec22_hf2(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 6> props = {0.1, 0.2, 0.2, 0.2, 0.1, 0.2};
    std::array<std::size_t, 6> off{};
    std::array<std::size_t, 6> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    const auto s = shift_slice(data, 0);
    const auto r = rot_slice(data, 0);
    cec::prepare_hybrid_input(x, s, r, data.shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::hgbat_func(y.subspan(off[0], len[0]), s, r, false, false, scratch) +
           cec::katsuura_func(y.subspan(off[1], len[1]), s, r, false, false, scratch) +
           cec::ackley_func(y.subspan(off[2], len[2]), s, r, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[3], len[3]), s, r, false, false, scratch) +
           cec::schwefel_func(y.subspan(off[4], len[4]), s, r, false, false, scratch) +
           cec::schaffer_f7_func(y.subspan(off[5], len[5]), s, r, false, false, scratch);
}

double eval_cec22_hf3(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 5> props = {0.3, 0.2, 0.2, 0.1, 0.2};
    std::array<std::size_t, 5> off{};
    std::array<std::size_t, 5> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    const auto s = shift_slice(data, 0);
    const auto r = rot_slice(data, 0);
    cec::prepare_hybrid_input(x, s, r, data.shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::katsuura_func(y.subspan(off[0], len[0]), s, r, false, false, scratch) +
           cec::happycat_func(y.subspan(off[1], len[1]), s, r, false, false, scratch) +
           cec::grie_rosen_func(y.subspan(off[2], len[2]), s, r, false, false, scratch) +
           cec::schwefel_func(y.subspan(off[3], len[3]), s, r, false, false, scratch) +
           cec::ackley_func(y.subspan(off[4], len[4]), s, r, false, false, scratch);
}

double eval_cec22_cf1(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 5> delta = {10.0, 20.0, 30.0, 40.0, 50.0};
    constexpr std::array<double, 5> bias = {0.0, 200.0, 300.0, 100.0, 400.0};
    std::array<double, 5> fit{};
    fit[0] = 10000.0 *
             cec::rosenbrock_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch) / 1.0e4;
    fit[1] =
        10000.0 * cec::ellips_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch) / 1.0e10;
    fit[2] = 10000.0 *
             cec::bent_cigar_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch) / 1.0e30;
    fit[3] =
        10000.0 * cec::discus_func(x, shift_slice(data, 3), rot_slice(data, 3), true, true, scratch) / 1.0e10;
    fit[4] = 10000.0 * cec::ellips_func(x, shift_slice(data, 4), rot_slice(data, 4), true, false, scratch) /
             1.0e10;
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cec22_cf2(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 3> delta = {20.0, 10.0, 10.0};
    constexpr std::array<double, 3> bias = {0.0, 200.0, 100.0};
    std::array<double, 3> fit{};
    fit[0] = cec::schwefel_func(x, shift_slice(data, 0), rot_slice(data, 0), true, false, scratch);
    fit[1] = cec::rastrigin_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch);
    fit[2] = cec::hgbat_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch);
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cec22_cf3(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 5> delta = {20.0, 20.0, 30.0, 30.0, 20.0};
    constexpr std::array<double, 5> bias = {0.0, 200.0, 300.0, 400.0, 200.0};
    std::array<double, 5> fit{};
    fit[0] = 10000.0 * cec::escaffer6_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch) /
             2.0e7;
    fit[1] = cec::schwefel_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch);
    fit[2] =
        1000.0 * cec::griewank_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch) / 100.0;
    fit[3] = cec::rosenbrock_func(x, shift_slice(data, 3), rot_slice(data, 3), true, true, scratch);
    fit[4] = 10000.0 * cec::rastrigin_func(x, shift_slice(data, 4), rot_slice(data, 4), true, true, scratch) /
             1.0e3;
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cec22_cf4(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 6> delta = {10.0, 20.0, 30.0, 40.0, 50.0, 60.0};
    constexpr std::array<double, 6> bias = {0.0, 300.0, 500.0, 100.0, 400.0, 200.0};
    std::array<double, 6> fit{};
    fit[0] =
        10000.0 * cec::hgbat_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch) / 1000.0;
    fit[1] = 10000.0 * cec::rastrigin_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch) /
             1.0e3;
    fit[2] = 10000.0 * cec::schwefel_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch) /
             4.0e3;
    fit[3] = 10000.0 *
             cec::bent_cigar_func(x, shift_slice(data, 3), rot_slice(data, 3), true, true, scratch) / 1.0e30;
    fit[4] =
        10000.0 * cec::ellips_func(x, shift_slice(data, 4), rot_slice(data, 4), true, true, scratch) / 1.0e10;
    fit[5] = 10000.0 * cec::escaffer6_func(x, shift_slice(data, 5), rot_slice(data, 5), true, true, scratch) /
             2.0e7;
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

} // namespace

Cec2022Function::Cec2022Function(int function_id, uint32_t dimension, std::string_view data_dir)
    : function_id_(function_id) {
    if (not is_valid_cec2022_dimension(function_id, dimension)) {
        throw std::invalid_argument(
            std::format("Invalid CEC 2022 function/dimension combination: F{} D={}", function_id, dimension));
    }
    data_ = cec::load_cec_transform_data(cec::CecSuite::Cec2022, function_id, dimension, data_dir);
    n_dimensions_ = dimension;
    lowerbound_ = vd(dimension, -100.0);
    upperbound_ = vd(dimension, 100.0);
}

Cec2022Function::Cec2022Function(int function_id, uint32_t dimension,
                                 std::shared_ptr<const cec::CecTransformData> data)
    : function_id_(function_id), data_(std::move(data)) {
    n_dimensions_ = dimension;
    lowerbound_ = vd(dimension, -100.0);
    upperbound_ = vd(dimension, 100.0);
}

double Cec2022Function::evaluate(std::span<const double> x) const {
    if (x.size() != n_dimensions_) {
        throw std::invalid_argument(
            std::format("CEC 2022 F{} expects {} dimensions, got {}", function_id_, n_dimensions_, x.size()));
    }
    CecScratch scratch(n_dimensions_);
    const auto s = shift_slice(*data_, 0);
    const auto r = rot_slice(*data_, 0);
    double value = 0.0;

    switch (function_id_) {
    case 1:
        value = cec::zakharov_func(x, s, r, true, true, scratch);
        break;
    case 2:
        value = cec::rosenbrock_func(x, s, r, true, true, scratch);
        break;
    case 3:
        value = cec::schaffer_f7_func(x, s, r, true, true, scratch);
        break;
    case 4:
        value = cec::step_rastrigin_func(x, s, r, true, true, scratch);
        break;
    case 5:
        value = cec::levy_func(x, s, r, true, true, 0.0, scratch);
        break;
    case 6:
        value = eval_cec22_hf1(x, *data_, scratch);
        break;
    case 7:
        value = eval_cec22_hf2(x, *data_, scratch);
        break;
    case 8:
        value = eval_cec22_hf3(x, *data_, scratch);
        break;
    case 9:
        value = eval_cec22_cf1(x, *data_, scratch);
        break;
    case 10:
        value = eval_cec22_cf2(x, *data_, scratch);
        break;
    case 11:
        value = eval_cec22_cf3(x, *data_, scratch);
        break;
    case 12:
        value = eval_cec22_cf4(x, *data_, scratch);
        break;
    default:
        break;
    }
    return value + CEC2022_OPTIMA[static_cast<std::size_t>(function_id_ - 1)];
}

std::string Cec2022Function::name() const {
    return std::format("{} (D={})", CEC2022_NAMES[static_cast<std::size_t>(function_id_ - 1)], n_dimensions_);
}

std::string Cec2022Function::description() const {
    return std::format("{} on [-100, 100]^{}, f* = {:.1f}.",
                       CEC2022_NAMES[static_cast<std::size_t>(function_id_ - 1)], n_dimensions_,
                       CEC2022_OPTIMA[static_cast<std::size_t>(function_id_ - 1)]);
}

std::optional<double> Cec2022Function::optimum_value() const {
    return CEC2022_OPTIMA[static_cast<std::size_t>(function_id_ - 1)];
}

std::optional<vd> Cec2022Function::optimum_position() const {
    const auto s = shift_slice(*data_, 0);
    return vd(s.begin(), s.end());
}

std::unique_ptr<ProblemBase> Cec2022Function::clone() const {
    return std::unique_ptr<ProblemBase>(new Cec2022Function(function_id_, n_dimensions_, data_));
}
