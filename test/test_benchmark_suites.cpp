#include "benchmark/bbob/bbob_function.hpp"
#include "benchmark/benchmark_function_factory.hpp"
#include "benchmark/benchmark_spec.hpp"
#include "benchmark/cec/cec2017_function.hpp"
#include "benchmark/cec/cec2022_function.hpp"
#include "core/logging.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <format>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

std::vector<double> make_sample_point(const ProblemBase &problem, std::mt19937_64 &rng, double shrink = 0.8) {
    const auto &lb = problem.lowerbound();
    const auto &ub = problem.upperbound();
    std::vector<double> point(problem.n_dimensions(), 0.0);
    for (std::size_t i = 0; i < point.size(); ++i) {
        const double mid = 0.5 * (lb[i] + ub[i]);
        const double half = 0.5 * (ub[i] - lb[i]) * shrink;
        std::uniform_real_distribution<double> dist(mid - half, mid + half);
        point[i] = dist(rng);
    }
    return point;
}

void verify_common_contract(const BenchmarkFunctionBase &fn, uint32_t expected_dim, double expected_lb,
                            double expected_ub) {
    EXPECT_EQ(fn.n_dimensions(), expected_dim);
    EXPECT_FALSE(fn.name().empty());
    EXPECT_FALSE(fn.description().empty());
    ASSERT_EQ(fn.lowerbound().size(), expected_dim);
    ASSERT_EQ(fn.upperbound().size(), expected_dim);

    for (std::size_t i = 0; i < expected_dim; ++i) {
        EXPECT_DOUBLE_EQ(fn.lowerbound()[i], expected_lb);
        EXPECT_DOUBLE_EQ(fn.upperbound()[i], expected_ub);
    }

    const std::vector<double> wrong_dim(expected_dim + 1, 0.0);
    EXPECT_THROW((void)fn.evaluate(wrong_dim), std::invalid_argument);
    const std::vector<double> empty_dim;
    EXPECT_THROW((void)fn.evaluate(empty_dim), std::invalid_argument);
}

void verify_optimum_and_samples(const BenchmarkFunctionBase &fn, double expected_f_opt, double opt_abs_tol,
                                double opt_rel_tol, std::mt19937_64 &rng) {
    const auto opt_val = fn.optimum_value();
    const auto opt_pos = fn.optimum_position();
    ASSERT_TRUE(opt_val.has_value());
    ASSERT_TRUE(opt_pos.has_value());

    const double val_tol = std::max(1.0e-12, 1.0e-12 * std::max(1.0, std::fabs(expected_f_opt)));
    EXPECT_NEAR(*opt_val, expected_f_opt, val_tol);
    ASSERT_EQ(opt_pos->size(), fn.n_dimensions());

    const double opt_tol = std::max(opt_abs_tol, opt_rel_tol * std::max(1.0, std::fabs(expected_f_opt)));
    const double f_at_opt = fn.evaluate(*opt_pos);
    EXPECT_TRUE(std::isfinite(f_at_opt));
    EXPECT_NEAR(f_at_opt, expected_f_opt, opt_tol);

    // Deterministic repeatability and clone parity.
    EXPECT_DOUBLE_EQ(fn.evaluate(*opt_pos), f_at_opt);

    const auto cloned = fn.clone();
    ASSERT_NE(cloned, nullptr);
    EXPECT_EQ(cloned->n_dimensions(), fn.n_dimensions());
    EXPECT_DOUBLE_EQ(cloned->evaluate(*opt_pos), f_at_opt);

    const std::vector<double> origin(fn.n_dimensions(), 0.0);
    const double f_origin = fn.evaluate(origin);
    EXPECT_TRUE(std::isfinite(f_origin));
    EXPECT_DOUBLE_EQ(cloned->evaluate(origin), f_origin);

    for (int sample = 0; sample < 3; ++sample) {
        const auto pt = make_sample_point(fn, rng);
        const double val = fn.evaluate(pt);
        EXPECT_TRUE(std::isfinite(val));
        EXPECT_DOUBLE_EQ(cloned->evaluate(pt), val);
        EXPECT_GE(val, expected_f_opt - opt_tol);
    }
}

void verify_classic_function(int id, std::mt19937_64 &rng) {
    SCOPED_TRACE(std::format("classic:{}", id));
    const auto fn = BenchmarkFunctionFactory::create(parse_benchmark_spec(std::to_string(id)));
    ASSERT_NE(fn, nullptr);
    EXPECT_GE(fn->n_dimensions(), 1U);
    EXPECT_FALSE(fn->name().empty());
    EXPECT_FALSE(fn->description().empty());
    ASSERT_EQ(fn->lowerbound().size(), fn->n_dimensions());
    ASSERT_EQ(fn->upperbound().size(), fn->n_dimensions());

    for (std::size_t i = 0; i < fn->n_dimensions(); ++i) {
        EXPECT_LT(fn->lowerbound()[i], fn->upperbound()[i]);
    }

    const auto opt_val = fn->optimum_value();
    const auto opt_pos = fn->optimum_position();
    ASSERT_TRUE(opt_val.has_value());
    ASSERT_TRUE(opt_pos.has_value());
    ASSERT_EQ(opt_pos->size(), fn->n_dimensions());

    for (std::size_t i = 0; i < fn->n_dimensions(); ++i) {
        EXPECT_GE((*opt_pos)[i], fn->lowerbound()[i] - 1.0e-12);
        EXPECT_LE((*opt_pos)[i], fn->upperbound()[i] + 1.0e-12);
    }

    const double opt_tol = std::max(1.0e-6, 1.0e-9 * std::max(1.0, std::fabs(*opt_val)));
    const double f_at_opt = fn->evaluate(*opt_pos);
    EXPECT_TRUE(std::isfinite(f_at_opt));
    EXPECT_NEAR(f_at_opt, *opt_val, opt_tol);

    const auto cloned = fn->clone();
    ASSERT_NE(cloned, nullptr);
    EXPECT_DOUBLE_EQ(cloned->evaluate(*opt_pos), f_at_opt);

    const double sample_margin = std::max(1.0e-9, 1.0e-10 * std::max(1.0, std::fabs(*opt_val)));
    for (int sample = 0; sample < 5; ++sample) {
        const auto pt = make_sample_point(*fn, rng, 0.9);
        const double val = fn->evaluate(pt);
        EXPECT_TRUE(std::isfinite(val));
        EXPECT_DOUBLE_EQ(cloned->evaluate(pt), val);
        EXPECT_GE(val, *opt_val - sample_margin);
    }
}

void verify_bbob_case(int fid, uint32_t dim, uint32_t instance, std::mt19937_64 &rng) {
    SCOPED_TRACE(std::format("bbob:f{} D={} inst={}", fid, dim, instance));
    const auto spec = parse_benchmark_spec(std::format("bbob:f{}", fid), dim, instance);
    const auto fn = BenchmarkFunctionFactory::create(spec);
    ASSERT_NE(fn, nullptr);

    verify_common_contract(*fn, dim, -5.0, 5.0);

    const auto opt_val = fn->optimum_value();
    const auto opt_pos = fn->optimum_position();
    ASSERT_TRUE(opt_val.has_value());
    ASSERT_TRUE(opt_pos.has_value());
    for (const double coord : *opt_pos) {
        EXPECT_GE(coord, -5.0 - 1.0e-12);
        EXPECT_LE(coord, 5.0 + 1.0e-12);
    }
    verify_optimum_and_samples(*fn, *opt_val, 1.0e-5, 1.0e-8, rng);
}

TEST(BenchmarkSpecTest, ValidSpecificationsAndFormatting) {
    const auto classic_num = parse_benchmark_spec("3");
    EXPECT_EQ(classic_num.suite, BenchmarkSuite::Classic);
    EXPECT_EQ(classic_num.function_id, 3);
    EXPECT_FALSE(classic_num.dimension.has_value());
    EXPECT_EQ(format_benchmark_spec(classic_num), "classic:3");

    const auto classic_prefixed = parse_benchmark_spec("CLASSIC:49");
    EXPECT_EQ(classic_prefixed.suite, BenchmarkSuite::Classic);
    EXPECT_EQ(classic_prefixed.function_id, 49);

    const auto c17_default = parse_benchmark_spec("cec2017:f5");
    EXPECT_EQ(c17_default.suite, BenchmarkSuite::Cec2017);
    EXPECT_EQ(c17_default.function_id, 5);
    EXPECT_EQ(c17_default.dimension, 10U);
    EXPECT_EQ(format_benchmark_spec(c17_default), "cec2017:f5 (D=10)");

    const auto c17_no_f = parse_benchmark_spec("CEC2017:30", 30);
    EXPECT_EQ(c17_no_f.suite, BenchmarkSuite::Cec2017);
    EXPECT_EQ(c17_no_f.function_id, 30);
    EXPECT_EQ(c17_no_f.dimension, 30U);

    const auto c22_default = parse_benchmark_spec("cec2022:f12");
    EXPECT_EQ(c22_default.suite, BenchmarkSuite::Cec2022);
    EXPECT_EQ(c22_default.function_id, 12);
    EXPECT_EQ(c22_default.dimension, 10U);

    const auto c22_20 = parse_benchmark_spec("cec2022:6", 20);
    EXPECT_EQ(c22_20.suite, BenchmarkSuite::Cec2022);
    EXPECT_EQ(c22_20.function_id, 6);
    EXPECT_EQ(c22_20.dimension, 20U);

    const auto bbob_coco = parse_benchmark_spec("coco:F24", 15, 4);
    EXPECT_EQ(bbob_coco.suite, BenchmarkSuite::Bbob);
    EXPECT_EQ(bbob_coco.function_id, 24);
    EXPECT_EQ(bbob_coco.dimension, 15U);
    EXPECT_EQ(bbob_coco.instance, 4U);
    EXPECT_EQ(format_benchmark_spec(bbob_coco), "bbob:f24 (D=15, instance=4)");
}

TEST(BenchmarkSpecTest, InvalidSpecificationsThrow) {
    EXPECT_THROW((void)parse_benchmark_spec(""), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("0"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("50"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("-1"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("classic:f1"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("unknown:f1"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2017:f0"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2017:f31"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2017:f1", 5), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2017:f11", 2), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2017:f29", 2), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2017:f15", 20), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2017:f30", 20), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2022:f0"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2022:f13"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2022:f1", 30), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2022:f6", 2), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("cec2022:f8", 2), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("bbob:f0"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("bbob:f25"), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("bbob:f1", 1), std::invalid_argument);
    EXPECT_THROW((void)parse_benchmark_spec("bbob:f1", 10, 0), std::invalid_argument);
}

TEST(BenchmarkSpecTest, ClassicFixedDimensionHandling) {
    const auto sphere_mismatch = parse_benchmark_spec("classic:1", 99);
    EXPECT_THROW((void)BenchmarkFunctionFactory::create(sphere_mismatch), std::invalid_argument);

    const auto sphere_ref = BenchmarkFunctionFactory::create(SPHERE);
    ASSERT_NE(sphere_ref, nullptr);
    const auto sphere_match = parse_benchmark_spec("classic:1", sphere_ref->n_dimensions());
    const auto sphere_created = BenchmarkFunctionFactory::create(sphere_match);
    ASSERT_NE(sphere_created, nullptr);
    EXPECT_EQ(sphere_created->n_dimensions(), sphere_ref->n_dimensions());
}

TEST(ClassicBenchmarkSuiteTest, AllFortyNineFunctionsOptimaBoundsAndClone) {
    std::mt19937_64 rng(20261210ULL);
    for (int id = 1; id <= 49; ++id) {
        verify_classic_function(id, rng);
    }
}

TEST(Cec2017BenchmarkSuiteTest, StandardDimensionsAllThirtyFunctions) {
    const logging::ScopedQuiet quiet_guard(true);
    std::mt19937_64 rng(20261211ULL);

    for (const uint32_t dim : {10U, 30U}) {
        for (int fid = 1; fid <= 30; ++fid) {
            SCOPED_TRACE(std::format("cec2017:f{} D={}", fid, dim));
            const auto spec = parse_benchmark_spec(std::format("cec2017:f{}", fid), dim);
            const auto fn = BenchmarkFunctionFactory::create(spec);
            ASSERT_NE(fn, nullptr);
            verify_common_contract(*fn, dim, -100.0, 100.0);
            verify_optimum_and_samples(*fn, 100.0 * static_cast<double>(fid), 1.0e-5, 1.0e-8, rng);
        }
    }
}

TEST(Cec2017BenchmarkSuiteTest, AdditionalDimensionSubsets) {
    const logging::ScopedQuiet quiet_guard(true);
    std::mt19937_64 rng(20261212ULL);

    const std::vector<std::pair<int, uint32_t>> extra_cases = {
        {1, 2},  {5, 2},   {10, 2},  {21, 2},  {28, 2},  {1, 20},   {10, 20},  {20, 20},  {28, 20},
        {1, 50}, {11, 50}, {21, 50}, {30, 50}, {1, 100}, {12, 100}, {25, 100}, {30, 100},
    };
    for (const auto &[fid, dim] : extra_cases) {
        SCOPED_TRACE(std::format("cec2017:f{} D={}", fid, dim));
        const auto fn =
            BenchmarkFunctionFactory::create(parse_benchmark_spec(std::format("cec2017:f{}", fid), dim));
        ASSERT_NE(fn, nullptr);
        verify_common_contract(*fn, dim, -100.0, 100.0);
        verify_optimum_and_samples(*fn, 100.0 * static_cast<double>(fid), 1.0e-4, 1.0e-7, rng);
    }
}

TEST(Cec2017BenchmarkSuiteTest, MissingDataDirThrows) {
    const auto spec = parse_benchmark_spec("cec2017:f1", 10, 1, "/nonexistent/cec2017_dir");
    EXPECT_THROW((void)BenchmarkFunctionFactory::create(spec), std::runtime_error);
}

TEST(Cec2022BenchmarkSuiteTest, StandardDimensionsAllTwelveFunctions) {
    constexpr std::array<double, 12> OPTIMA = {
        300.0, 400.0, 600.0, 800.0, 900.0, 1800.0, 2000.0, 2200.0, 2300.0, 2400.0, 2600.0, 2700.0,
    };
    std::mt19937_64 rng(20261213ULL);

    for (const uint32_t dim : {10U, 20U}) {
        for (int fid = 1; fid <= 12; ++fid) {
            SCOPED_TRACE(std::format("cec2022:f{} D={}", fid, dim));
            const auto spec = parse_benchmark_spec(std::format("cec2022:f{}", fid), dim);
            const auto fn = BenchmarkFunctionFactory::create(spec);
            ASSERT_NE(fn, nullptr);
            verify_common_contract(*fn, dim, -100.0, 100.0);
            verify_optimum_and_samples(*fn, OPTIMA[static_cast<std::size_t>(fid - 1)], 1.0e-5, 1.0e-8, rng);
        }
    }
}

TEST(Cec2022BenchmarkSuiteTest, TwoDimensionalNonHybridFunctions) {
    constexpr std::array<double, 12> OPTIMA = {
        300.0, 400.0, 600.0, 800.0, 900.0, 1800.0, 2000.0, 2200.0, 2300.0, 2400.0, 2600.0, 2700.0,
    };
    std::mt19937_64 rng(20261214ULL);

    for (const int fid : {1, 2, 3, 4, 5, 9, 10, 11, 12}) {
        SCOPED_TRACE(std::format("cec2022:f{} D=2", fid));
        const auto fn =
            BenchmarkFunctionFactory::create(parse_benchmark_spec(std::format("cec2022:f{}", fid), 2));
        ASSERT_NE(fn, nullptr);
        verify_common_contract(*fn, 2, -100.0, 100.0);
        verify_optimum_and_samples(*fn, OPTIMA[static_cast<std::size_t>(fid - 1)], 1.0e-5, 1.0e-8, rng);
    }
}

TEST(Cec2022BenchmarkSuiteTest, MissingDataDirThrows) {
    const auto spec = parse_benchmark_spec("cec2022:f1", 10, 1, "/nonexistent/cec2022_dir");
    EXPECT_THROW((void)BenchmarkFunctionFactory::create(spec), std::runtime_error);
}

TEST(BbobBenchmarkSuiteTest, AllTwentyFourFunctionsAcrossDimensionsAndInstances) {
    std::mt19937_64 rng(20261215ULL);

    for (const uint32_t dim : {2U, 5U, 10U, 20U}) {
        for (const uint32_t instance : {1U, 2U, 5U}) {
            for (int fid = 1; fid <= 24; ++fid) {
                verify_bbob_case(fid, dim, instance, rng);
            }
        }
    }
}

TEST(BbobBenchmarkSuiteTest, DeterministicReconstructionAndInstanceVariation) {
    const std::vector<double> probe = {0.1, -0.2, 0.3, -0.4, 0.5, -0.6, 0.7, -0.8, 0.9, -1.0};

    for (int fid = 1; fid <= 24; ++fid) {
        SCOPED_TRACE(std::format("bbob:f{} determinism", fid));
        const BbobFunction a1(fid, 10, 1);
        const BbobFunction a2(fid, 10, 1);
        const BbobFunction b1(fid, 10, 2);

        EXPECT_EQ(a1.optimum_value(), a2.optimum_value());
        EXPECT_EQ(a1.optimum_position(), a2.optimum_position());
        EXPECT_DOUBLE_EQ(a1.evaluate(probe), a2.evaluate(probe));

        const bool differs = (a1.optimum_value() != b1.optimum_value()) or
                             (a1.optimum_position() != b1.optimum_position()) or
                             (a1.evaluate(probe) != b1.evaluate(probe));
        EXPECT_TRUE(differs);
    }
}

} // namespace
