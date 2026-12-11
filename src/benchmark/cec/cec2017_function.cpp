#include "benchmark/cec/cec2017_function.hpp"
#include "benchmark/benchmark_spec.hpp"
#include "benchmark/cec/cec_base_functions.hpp"

#include <array>
#include <cmath>
#include <format>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

using cec::CecScratch;

constexpr std::array<const char *, 30> CEC2017_NAMES = {
    "CEC 2017 F1: Shifted and Rotated Bent Cigar",
    "CEC 2017 F2: Shifted and Rotated Sum of Different Power (Deprecated)",
    "CEC 2017 F3: Shifted and Rotated Zakharov",
    "CEC 2017 F4: Shifted and Rotated Rosenbrock",
    "CEC 2017 F5: Shifted and Rotated Rastrigin",
    "CEC 2017 F6: Shifted and Rotated Expanded Scaffer's F6",
    "CEC 2017 F7: Shifted and Rotated Lunacek Bi-Rastrigin",
    "CEC 2017 F8: Shifted and Rotated Non-Continuous Rastrigin",
    "CEC 2017 F9: Shifted and Rotated Levy",
    "CEC 2017 F10: Shifted and Rotated Schwefel",
    "CEC 2017 F11: Hybrid Function 1 (N=3)",
    "CEC 2017 F12: Hybrid Function 2 (N=3)",
    "CEC 2017 F13: Hybrid Function 3 (N=3)",
    "CEC 2017 F14: Hybrid Function 4 (N=4)",
    "CEC 2017 F15: Hybrid Function 5 (N=4)",
    "CEC 2017 F16: Hybrid Function 6 (N=4)",
    "CEC 2017 F17: Hybrid Function 7 (N=5)",
    "CEC 2017 F18: Hybrid Function 8 (N=5)",
    "CEC 2017 F19: Hybrid Function 9 (N=5)",
    "CEC 2017 F20: Hybrid Function 10 (N=6)",
    "CEC 2017 F21: Composition Function 1 (N=3)",
    "CEC 2017 F22: Composition Function 2 (N=3)",
    "CEC 2017 F23: Composition Function 3 (N=4)",
    "CEC 2017 F24: Composition Function 4 (N=4)",
    "CEC 2017 F25: Composition Function 5 (N=5)",
    "CEC 2017 F26: Composition Function 6 (N=5)",
    "CEC 2017 F27: Composition Function 7 (N=6)",
    "CEC 2017 F28: Composition Function 8 (N=6)",
    "CEC 2017 F29: Composition Function 9 (N=3)",
    "CEC 2017 F30: Composition Function 10 (N=3)",
};

std::span<const double> shift_slice(const cec::CecTransformData &data, std::size_t comp) {
    const std::size_t nx = data.dimension;
    return std::span<const double>(data.shift).subspan(comp * nx, nx);
}

std::span<const double> rot_slice(const cec::CecTransformData &data, std::size_t comp) {
    const std::size_t nx = data.dimension;
    return std::span<const double>(data.rotation).subspan(comp * nx * nx, nx * nx);
}

std::span<const int> shuffle_slice(const cec::CecTransformData &data, std::size_t comp) {
    const std::size_t nx = data.dimension;
    return std::span<const int>(data.shuffle).subspan(comp * nx, nx);
}

double eval_hf01(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 3> props = {0.2, 0.4, 0.4};
    std::array<std::size_t, 3> off{};
    std::array<std::size_t, 3> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::zakharov_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::rosenbrock_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch);
}

double eval_hf02(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 3> props = {0.3, 0.3, 0.4};
    std::array<std::size_t, 3> off{};
    std::array<std::size_t, 3> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::ellips_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::schwefel_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::bent_cigar_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch);
}

double eval_hf03(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 3> props = {0.3, 0.3, 0.4};
    std::array<std::size_t, 3> off{};
    std::array<std::size_t, 3> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::bent_cigar_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::rosenbrock_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::bi_rastrigin_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch);
}

double eval_hf04(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 4> props = {0.2, 0.2, 0.2, 0.4};
    std::array<std::size_t, 4> off{};
    std::array<std::size_t, 4> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::ellips_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::ackley_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::schaffer_f7_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[3], len[3]), shift, rot, false, false, scratch);
}

double eval_hf05(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 4> props = {0.2, 0.2, 0.3, 0.3};
    std::array<std::size_t, 4> off{};
    std::array<std::size_t, 4> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::bent_cigar_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::hgbat_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch) +
           cec::rosenbrock_func(y.subspan(off[3], len[3]), shift, rot, false, false, scratch);
}

double eval_hf06(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 4> props = {0.2, 0.2, 0.3, 0.3};
    std::array<std::size_t, 4> off{};
    std::array<std::size_t, 4> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::escaffer6_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::hgbat_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::rosenbrock_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch) +
           cec::schwefel_func(y.subspan(off[3], len[3]), shift, rot, false, false, scratch);
}

double eval_hf07(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 5> props = {0.1, 0.2, 0.2, 0.2, 0.3};
    std::array<std::size_t, 5> off{};
    std::array<std::size_t, 5> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::katsuura_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::ackley_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::grie_rosen_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch) +
           cec::schwefel_func(y.subspan(off[3], len[3]), shift, rot, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[4], len[4]), shift, rot, false, false, scratch);
}

double eval_hf08(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 5> props = {0.2, 0.2, 0.2, 0.2, 0.2};
    std::array<std::size_t, 5> off{};
    std::array<std::size_t, 5> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::ellips_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::ackley_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch) +
           cec::hgbat_func(y.subspan(off[3], len[3]), shift, rot, false, false, scratch) +
           cec::discus_func(y.subspan(off[4], len[4]), shift, rot, false, false, scratch);
}

double eval_hf09(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 5> props = {0.2, 0.2, 0.2, 0.2, 0.2};
    std::array<std::size_t, 5> off{};
    std::array<std::size_t, 5> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::bent_cigar_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::grie_rosen_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch) +
           cec::weierstrass_func(y.subspan(off[3], len[3]), shift, rot, false, false, scratch) +
           cec::escaffer6_func(y.subspan(off[4], len[4]), shift, rot, false, false, scratch);
}

double eval_hf10(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 std::span<const int> shuffle, CecScratch &scratch) {
    constexpr std::array<double, 6> props = {0.1, 0.1, 0.2, 0.2, 0.2, 0.2};
    std::array<std::size_t, 6> off{};
    std::array<std::size_t, 6> len{};
    cec::compute_hybrid_splits(x.size(), props, off, len);
    cec::prepare_hybrid_input(x, shift, rot, shuffle, true, true, scratch);
    const std::span<const double> y(scratch.y);
    return cec::hgbat_func(y.subspan(off[0], len[0]), shift, rot, false, false, scratch) +
           cec::katsuura_func(y.subspan(off[1], len[1]), shift, rot, false, false, scratch) +
           cec::ackley_func(y.subspan(off[2], len[2]), shift, rot, false, false, scratch) +
           cec::rastrigin_func(y.subspan(off[3], len[3]), shift, rot, false, false, scratch) +
           cec::schwefel_func(y.subspan(off[4], len[4]), shift, rot, false, false, scratch) +
           cec::schaffer_f7_func(y.subspan(off[5], len[5]), shift, rot, false, false, scratch);
}

double eval_cf01(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 3> delta = {10.0, 20.0, 30.0};
    constexpr std::array<double, 3> bias = {0.0, 100.0, 200.0};
    std::array<double, 3> fit{};
    fit[0] = cec::rosenbrock_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch);
    fit[1] =
        10000.0 * cec::ellips_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch) / 1.0e10;
    fit[2] = cec::rastrigin_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch);
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cf02(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 3> delta = {10.0, 20.0, 30.0};
    constexpr std::array<double, 3> bias = {0.0, 100.0, 200.0};
    std::array<double, 3> fit{};
    fit[0] = cec::rastrigin_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch);
    fit[1] =
        1000.0 * cec::griewank_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch) / 100.0;
    fit[2] = cec::schwefel_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch);
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cf03(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 4> delta = {10.0, 20.0, 30.0, 40.0};
    constexpr std::array<double, 4> bias = {0.0, 100.0, 200.0, 300.0};
    std::array<double, 4> fit{};
    fit[0] = cec::rosenbrock_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch);
    fit[1] =
        1000.0 * cec::ackley_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch) / 100.0;
    fit[2] = cec::schwefel_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch);
    fit[3] = cec::rastrigin_func(x, shift_slice(data, 3), rot_slice(data, 3), true, true, scratch);
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cf04(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 4> delta = {10.0, 20.0, 30.0, 40.0};
    constexpr std::array<double, 4> bias = {0.0, 100.0, 200.0, 300.0};
    std::array<double, 4> fit{};
    fit[0] =
        1000.0 * cec::ackley_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch) / 100.0;
    fit[1] =
        10000.0 * cec::ellips_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch) / 1.0e10;
    fit[2] =
        1000.0 * cec::griewank_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch) / 100.0;
    fit[3] = cec::rastrigin_func(x, shift_slice(data, 3), rot_slice(data, 3), true, true, scratch);
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cf05(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 5> delta = {10.0, 20.0, 30.0, 40.0, 50.0};
    constexpr std::array<double, 5> bias = {0.0, 100.0, 200.0, 300.0, 400.0};
    std::array<double, 5> fit{};
    fit[0] = 10000.0 * cec::rastrigin_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch) /
             1.0e3;
    fit[1] =
        1000.0 * cec::happycat_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch) / 1.0e3;
    fit[2] =
        1000.0 * cec::ackley_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch) / 100.0;
    fit[3] =
        10000.0 * cec::discus_func(x, shift_slice(data, 3), rot_slice(data, 3), true, true, scratch) / 1.0e10;
    fit[4] = cec::rosenbrock_func(x, shift_slice(data, 4), rot_slice(data, 4), true, true, scratch);
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cf06(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 5> delta = {10.0, 20.0, 20.0, 30.0, 40.0};
    constexpr std::array<double, 5> bias = {0.0, 100.0, 200.0, 300.0, 400.0};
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

double eval_cf07(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 6> delta = {10.0, 20.0, 30.0, 40.0, 50.0, 60.0};
    constexpr std::array<double, 6> bias = {0.0, 100.0, 200.0, 300.0, 400.0, 500.0};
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

double eval_cf08(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 6> delta = {10.0, 20.0, 30.0, 40.0, 50.0, 60.0};
    constexpr std::array<double, 6> bias = {0.0, 100.0, 200.0, 300.0, 400.0, 500.0};
    std::array<double, 6> fit{};
    fit[0] =
        1000.0 * cec::ackley_func(x, shift_slice(data, 0), rot_slice(data, 0), true, true, scratch) / 100.0;
    fit[1] =
        1000.0 * cec::griewank_func(x, shift_slice(data, 1), rot_slice(data, 1), true, true, scratch) / 100.0;
    fit[2] =
        10000.0 * cec::discus_func(x, shift_slice(data, 2), rot_slice(data, 2), true, true, scratch) / 1.0e10;
    fit[3] = cec::rosenbrock_func(x, shift_slice(data, 3), rot_slice(data, 3), true, true, scratch);
    fit[4] =
        1000.0 * cec::happycat_func(x, shift_slice(data, 4), rot_slice(data, 4), true, true, scratch) / 1.0e3;
    fit[5] = 10000.0 * cec::escaffer6_func(x, shift_slice(data, 5), rot_slice(data, 5), true, true, scratch) /
             2.0e7;
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cf09(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 3> delta = {10.0, 30.0, 50.0};
    constexpr std::array<double, 3> bias = {0.0, 100.0, 200.0};
    std::array<double, 3> fit{};
    fit[0] = eval_hf05(x, shift_slice(data, 0), rot_slice(data, 0), shuffle_slice(data, 0), scratch);
    fit[1] = eval_hf06(x, shift_slice(data, 1), rot_slice(data, 1), shuffle_slice(data, 1), scratch);
    fit[2] = eval_hf07(x, shift_slice(data, 2), rot_slice(data, 2), shuffle_slice(data, 2), scratch);
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_cf10(std::span<const double> x, const cec::CecTransformData &data, CecScratch &scratch) {
    constexpr std::array<double, 3> delta = {10.0, 30.0, 50.0};
    constexpr std::array<double, 3> bias = {0.0, 100.0, 200.0};
    std::array<double, 3> fit{};
    fit[0] = eval_hf05(x, shift_slice(data, 0), rot_slice(data, 0), shuffle_slice(data, 0), scratch);
    fit[1] = eval_hf08(x, shift_slice(data, 1), rot_slice(data, 1), shuffle_slice(data, 1), scratch);
    fit[2] = eval_hf09(x, shift_slice(data, 2), rot_slice(data, 2), shuffle_slice(data, 2), scratch);
    return cec::compose_functions(x, data.shift, delta, bias, fit);
}

double eval_basic(int func_id, std::span<const double> x, const cec::CecTransformData &data,
                  CecScratch &scratch) {
    const auto s = shift_slice(data, 0);
    const auto r = rot_slice(data, 0);
    switch (func_id) {
    case 1:
        return cec::bent_cigar_func(x, s, r, true, true, scratch);
    case 2:
        return cec::sum_diff_pow_func(x, s, r, true, true, scratch);
    case 3:
        return cec::zakharov_func(x, s, r, true, true, scratch);
    case 4:
        return cec::rosenbrock_func(x, s, r, true, true, scratch);
    case 5:
        return cec::rastrigin_func(x, s, r, true, true, scratch);
    case 6:
        return cec::schaffer_f7_func(x, s, r, true, true, scratch);
    case 7:
        return cec::bi_rastrigin_func(x, s, r, true, true, scratch);
    case 8:
        return cec::step_rastrigin_func(x, s, r, true, true, scratch);
    case 9:
        return cec::levy_func(x, s, r, true, true, 1.0, scratch);
    case 10:
        return cec::schwefel_func(x, s, r, true, true, scratch);
    default:
        return 0.0;
    }
}

double eval_hybrid(int func_id, std::span<const double> x, const cec::CecTransformData &data,
                   CecScratch &scratch) {
    const auto s = shift_slice(data, 0);
    const auto r = rot_slice(data, 0);
    const auto sh = shuffle_slice(data, 0);
    switch (func_id) {
    case 11:
        return eval_hf01(x, s, r, sh, scratch);
    case 12:
        return eval_hf02(x, s, r, sh, scratch);
    case 13:
        return eval_hf03(x, s, r, sh, scratch);
    case 14:
        return eval_hf04(x, s, r, sh, scratch);
    case 15:
        return eval_hf05(x, s, r, sh, scratch);
    case 16:
        return eval_hf06(x, s, r, sh, scratch);
    case 17:
        return eval_hf07(x, s, r, sh, scratch);
    case 18:
        return eval_hf08(x, s, r, sh, scratch);
    case 19:
        return eval_hf09(x, s, r, sh, scratch);
    case 20:
        return eval_hf10(x, s, r, sh, scratch);
    default:
        return 0.0;
    }
}

double eval_composition(int func_id, std::span<const double> x, const cec::CecTransformData &data,
                        CecScratch &scratch) {
    switch (func_id) {
    case 21:
        return eval_cf01(x, data, scratch);
    case 22:
        return eval_cf02(x, data, scratch);
    case 23:
        return eval_cf03(x, data, scratch);
    case 24:
        return eval_cf04(x, data, scratch);
    case 25:
        return eval_cf05(x, data, scratch);
    case 26:
        return eval_cf06(x, data, scratch);
    case 27:
        return eval_cf07(x, data, scratch);
    case 28:
        return eval_cf08(x, data, scratch);
    case 29:
        return eval_cf09(x, data, scratch);
    case 30:
        return eval_cf10(x, data, scratch);
    default:
        return 0.0;
    }
}

std::size_t select_pivot_row(const std::vector<double> &a, std::size_t n, std::size_t col) noexcept {
    std::size_t pivot_row = col;
    double max_abs = std::fabs(a[col * n + col]);
    for (std::size_t row = col + 1; row < n; ++row) {
        const double candidate = std::fabs(a[row * n + col]);
        if (candidate > max_abs) {
            max_abs = candidate;
            pivot_row = row;
        }
    }
    return pivot_row;
}

void swap_matrix_rows(std::vector<double> &a, std::vector<double> &rhs, std::size_t n, std::size_t row_a,
                      std::size_t row_b, std::size_t start_col) noexcept {
    if (row_a == row_b) {
        return;
    }
    for (std::size_t k = start_col; k < n; ++k) {
        std::swap(a[row_a * n + k], a[row_b * n + k]);
    }
    std::swap(rhs[row_a], rhs[row_b]);
}

std::vector<double> solve_linear_ones(std::span<const double> matrix, std::size_t n) {
    std::vector<double> a(matrix.begin(), matrix.end());
    std::vector<double> rhs(n, 1.0);

    for (std::size_t col = 0; col < n; ++col) {
        const std::size_t pivot_row = select_pivot_row(a, n, col);
        swap_matrix_rows(a, rhs, n, col, pivot_row, col);
        const double diag = a[col * n + col];
        for (std::size_t row = col + 1; row < n; ++row) {
            const double factor = a[row * n + col] / diag;
            for (std::size_t k = col + 1; k < n; ++k) {
                a[row * n + k] -= factor * a[col * n + k];
            }
            rhs[row] -= factor * rhs[col];
        }
    }

    std::vector<double> x(n, 0.0);
    for (std::size_t idx = n; idx-- > 0;) {
        double sum = rhs[idx];
        for (std::size_t k = idx + 1; k < n; ++k) {
            sum -= a[idx * n + k] * x[k];
        }
        x[idx] = sum / a[idx * n + idx];
    }
    return x;
}

} // namespace

Cec2017Function::Cec2017Function(int function_id, uint32_t dimension, std::string_view data_dir)
    : function_id_(function_id) {
    if (not is_valid_cec2017_dimension(function_id, dimension)) {
        throw std::invalid_argument(
            std::format("Invalid CEC 2017 function/dimension combination: F{} D={}", function_id, dimension));
    }
    data_ = cec::load_cec_transform_data(cec::CecSuite::Cec2017, function_id, dimension, data_dir);
    n_dimensions_ = dimension;
    lowerbound_ = vd(dimension, -100.0);
    upperbound_ = vd(dimension, 100.0);
}

Cec2017Function::Cec2017Function(int function_id, uint32_t dimension,
                                 std::shared_ptr<const cec::CecTransformData> data)
    : function_id_(function_id), data_(std::move(data)) {
    n_dimensions_ = dimension;
    lowerbound_ = vd(dimension, -100.0);
    upperbound_ = vd(dimension, 100.0);
}

double Cec2017Function::evaluate(std::span<const double> x) const {
    if (x.size() != n_dimensions_) {
        throw std::invalid_argument(
            std::format("CEC 2017 F{} expects {} dimensions, got {}", function_id_, n_dimensions_, x.size()));
    }
    CecScratch scratch(n_dimensions_);
    double value = 0.0;
    if (function_id_ <= 10) {
        value = eval_basic(function_id_, x, *data_, scratch);
    } else if (function_id_ <= 20) {
        value = eval_hybrid(function_id_, x, *data_, scratch);
    } else {
        value = eval_composition(function_id_, x, *data_, scratch);
    }
    return value + 100.0 * static_cast<double>(function_id_);
}

std::string Cec2017Function::name() const {
    return std::format("{} (D={})", CEC2017_NAMES[static_cast<std::size_t>(function_id_ - 1)], n_dimensions_);
}

std::string Cec2017Function::description() const {
    return std::format("{} on [-100, 100]^{}, f* = {:.1f}.",
                       CEC2017_NAMES[static_cast<std::size_t>(function_id_ - 1)], n_dimensions_,
                       100.0 * static_cast<double>(function_id_));
}

std::optional<double> Cec2017Function::optimum_value() const {
    return 100.0 * static_cast<double>(function_id_);
}

std::optional<vd> Cec2017Function::optimum_position() const {
    const auto s = shift_slice(*data_, 0);
    vd opt(s.begin(), s.end());
    if (function_id_ == 9) {
        // In official CEC 2017 F9 (Levy), w_i = 1 + (z_i - 1)/4 reaches optimum at z = 1, so
        // x* = o + M^{-1} * 1. M_9 is non-orthogonal, so solve M * delta = 1 directly.
        const auto delta = solve_linear_ones(rot_slice(*data_, 0), n_dimensions_);
        for (std::size_t j = 0; j < n_dimensions_; ++j) {
            opt[j] += delta[j];
        }
    }
    return opt;
}

std::unique_ptr<ProblemBase> Cec2017Function::clone() const {
    return std::unique_ptr<ProblemBase>(new Cec2017Function(function_id_, n_dimensions_, data_));
}
