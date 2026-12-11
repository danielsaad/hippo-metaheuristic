#include "benchmark/benchmark_functions.hpp"
#include "benchmark/benchmark_function_factory.hpp"
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace {

constexpr double sq(double x) noexcept { return x * x; }

constexpr double pow4(double x) noexcept {
    const double x2 = x * x;
    return x2 * x2;
}

constexpr double pow6(double x) noexcept {
    const double x2 = x * x;
    return x2 * x2 * x2;
}

constexpr double pow_int(double base, size_t exp) noexcept {
    double result = 1.0;
    double cur = base;
    size_t e = exp;
    while (e > 0) {
        if ((e & 1U) != 0U) {
            result *= cur;
        }
        cur *= cur;
        e >>= 1U;
    }
    return result;
}

constexpr double HARTMANN_A[4][6] = {
    {10.0, 3.0, 17.0, 3.5, 1.7, 8.0},
    {0.05, 10.0, 17.0, 0.1, 8.0, 14.0},
    {3.0, 3.5, 1.7, 10.0, 17.0, 8.0},
    {17.0, 8.0, 0.05, 10.0, 0.1, 14.0},
};

constexpr double HARTMANN_P[4][6] = {
    {0.1312, 0.1696, 0.5569, 0.0124, 0.8283, 0.5886},
    {0.2329, 0.4135, 0.8307, 0.3736, 0.1004, 0.9991},
    {0.2348, 0.1451, 0.3522, 0.2883, 0.3047, 0.6650},
    {0.4047, 0.8828, 0.8732, 0.5743, 0.1091, 0.0381},
};

constexpr double HARTMANN_C[4] = {1.0, 1.2, 3.0, 3.2};

template <size_t Dimensions> double evaluate_hartmann(std::span<const double> x) noexcept {
    double sum = 0.0;
    for (size_t i = 0; i < 4; ++i) {
        double exponent = 0.0;
        for (size_t j = 0; j < Dimensions; ++j) {
            exponent += HARTMANN_A[i][j] * sq(x[j] - HARTMANN_P[i][j]);
        }
        sum += HARTMANN_C[i] * std::exp(-exponent);
    }
    return -sum;
}

} // namespace

// 1. Sphere
SphereFunction::SphereFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -100.0);
    upperbound_ = vd(n_dimensions_, 100.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double SphereFunction::evaluate(std::span<const double> x) const {
    double sum = 0.0;
    for (double xi : x) {
        sum += xi * xi;
    }
    return sum;
}

string SphereFunction::name() const { return "Sphere Function"; }

string SphereFunction::description() const { return "Sphere function"; }

std::unique_ptr<ProblemBase> SphereFunction::clone() const { return std::make_unique<SphereFunction>(*this); }

// 2. Rosenbrock
RosenbrockFunction::RosenbrockFunction() {
    n_dimensions_ = 5;
    lowerbound_ = vd(n_dimensions_, -30.0);
    upperbound_ = vd(n_dimensions_, 30.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 1.0);
}

double RosenbrockFunction::evaluate(std::span<const double> x) const {
    double sum = 0.0;
    for (size_t i = 0; i + 1 < x.size(); ++i) {
        const double diff1 = x[i + 1] - x[i] * x[i];
        const double diff2 = 1.0 - x[i];
        sum += 100.0 * diff1 * diff1 + diff2 * diff2;
    }
    return sum;
}

string RosenbrockFunction::name() const { return "Rosenbrock Function"; }

string RosenbrockFunction::description() const { return "Rosenbrock function"; }

std::unique_ptr<ProblemBase> RosenbrockFunction::clone() const {
    return std::make_unique<RosenbrockFunction>(*this);
}

// 3. Rastrigin
RastriginFunction::RastriginFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -5.12);
    upperbound_ = vd(n_dimensions_, 5.12);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double RastriginFunction::evaluate(std::span<const double> x) const {
    constexpr double two_pi = 2.0 * std::numbers::pi;
    double sum = 10.0 * static_cast<double>(x.size());
    for (double xi : x) {
        sum += xi * xi - 10.0 * std::cos(two_pi * xi);
    }
    return sum;
}

string RastriginFunction::name() const { return "Rastrigin Function"; }

string RastriginFunction::description() const { return "Rastrigin function"; }

std::unique_ptr<ProblemBase> RastriginFunction::clone() const {
    return std::make_unique<RastriginFunction>(*this);
}

// 4. Goldstein-Price
GoldsteinPriceFunction::GoldsteinPriceFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -2.0);
    upperbound_ = vd(n_dimensions_, 2.0);
    optimum_value_ = 3.0;
    optimum_position_ = {0.0, -1.0};
}

double GoldsteinPriceFunction::evaluate(std::span<const double> v) const {
    const double x = v[0];
    const double y = v[1];
    const double term1 =
        1.0 + sq(x + y + 1.0) * (19.0 - 14.0 * x + 3.0 * sq(x) - 14.0 * y + 6.0 * x * y + 3.0 * sq(y));
    const double term2 = 30.0 + sq(2.0 * x - 3.0 * y) *
                                    (18.0 - 32.0 * x + 12.0 * sq(x) + 48.0 * y - 36.0 * x * y + 27.0 * sq(y));
    return term1 * term2;
}

string GoldsteinPriceFunction::name() const { return "Goldstein-Price Function"; }

string GoldsteinPriceFunction::description() const { return "Goldstein-Price function"; }

std::unique_ptr<ProblemBase> GoldsteinPriceFunction::clone() const {
    return std::make_unique<GoldsteinPriceFunction>(*this);
}

// 5. Schwefel
SchwefelFunction::SchwefelFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -500.0);
    upperbound_ = vd(n_dimensions_, 500.0);
    optimum_value_ = 0.000381826986881606;
    optimum_position_ = vd(n_dimensions_, 420.968746359982025);
}

double SchwefelFunction::evaluate(std::span<const double> x) const {
    double sum = 0.0;
    for (double xi : x) {
        sum += xi * std::sin(std::sqrt(std::fabs(xi)));
    }
    return 418.9829 * static_cast<double>(x.size()) - sum;
}

string SchwefelFunction::name() const { return "Schwefel Function"; }

string SchwefelFunction::description() const {
    return "Shifted Schwefel function, the 418.9829*d term is excluded";
}

std::unique_ptr<ProblemBase> SchwefelFunction::clone() const {
    return std::make_unique<SchwefelFunction>(*this);
}

// 6. Schwefel 2.22
Schwefel222Function::Schwefel222Function() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -100.0);
    upperbound_ = vd(n_dimensions_, 100.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double Schwefel222Function::evaluate(std::span<const double> x) const {
    double sum = 0.0;
    for (double xi : x) {
        sum += sq(std::floor(xi + 0.5));
    }
    return sum;
}

string Schwefel222Function::name() const { return "Schwefel's Problem 2.22 Function"; }

string Schwefel222Function::description() const {
    return "Schwefel's Problem 2.22 function. It rounds each variable to the nearest integer.";
}

std::unique_ptr<ProblemBase> Schwefel222Function::clone() const {
    return std::make_unique<Schwefel222Function>(*this);
}

// 7. Eason
EasonFunction::EasonFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -100.0);
    upperbound_ = vd(n_dimensions_, 100.0);
    optimum_value_ = -1.0;
    optimum_position_ = {std::numbers::pi, std::numbers::pi};
}

double EasonFunction::evaluate(std::span<const double> x) const {
    return -std::cos(x[0]) * std::cos(x[1]) *
           std::exp(-(sq(x[0] - std::numbers::pi) + sq(x[1] - std::numbers::pi)));
}

string EasonFunction::name() const { return "Eason's Function"; }

string EasonFunction::description() const {
    return "Eason's Function. Global minimum f(x)=-1 at (pi,pi). It is like a black-hole affecting the "
           "space-time, overall planar, but with a singularity at (pi,pi).";
}

std::unique_ptr<ProblemBase> EasonFunction::clone() const { return std::make_unique<EasonFunction>(*this); }

// 8. Michalewicz
MichalewiczFunction::MichalewiczFunction() {
    n_dimensions_ = 10;
    lowerbound_ = vd(n_dimensions_, 0.0);
    upperbound_ = vd(n_dimensions_, std::numbers::pi);
    optimum_value_ = -9.660151715641349;
    optimum_position_ = {
        2.20290552014618,  std::numbers::pi * 0.5, 1.284991566993234, 1.923058472520194,
        1.720469771669635, std::numbers::pi * 0.5, 1.454413977048979, 1.75608652222608,
        1.655717418441177, std::numbers::pi * 0.5,
    };
}

double MichalewiczFunction::evaluate(std::span<const double> x) const {
    constexpr double inv_pi = std::numbers::inv_pi;
    double sum = 0.0;
    double i = 1.0;
    for (double xi : x) {
        const double s = std::sin(i * xi * xi * inv_pi);
        const double s2 = s * s;
        const double s4 = s2 * s2;
        const double s8 = s4 * s4;
        sum += std::sin(xi) * (s8 * s8 * s4);
        i += 1.0;
    }
    return -sum;
}

string MichalewiczFunction::name() const { return "Michalewicz Function"; }

string MichalewiczFunction::description() const { return "Michalewicz Function"; }

std::unique_ptr<ProblemBase> MichalewiczFunction::clone() const {
    return std::make_unique<MichalewiczFunction>(*this);
}

// 9. Hyper-Ellipsoid
HyperEllipsoidFunction::HyperEllipsoidFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -5.12);
    upperbound_ = vd(n_dimensions_, 5.12);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double HyperEllipsoidFunction::evaluate(std::span<const double> x) const {
    double sum = 0.0;
    double i = 1.0;
    for (double xi : x) {
        sum += i * xi * xi;
        i += 1.0;
    }
    return sum;
}

string HyperEllipsoidFunction::name() const { return "Hyper-Ellipsoid Function"; }

string HyperEllipsoidFunction::description() const { return "Hyper-Ellipsoid Function"; }

std::unique_ptr<ProblemBase> HyperEllipsoidFunction::clone() const {
    return std::make_unique<HyperEllipsoidFunction>(*this);
}

// 10. Rotated Hyper-Ellipsoid
RotatedHyperEllipsoidFunction::RotatedHyperEllipsoidFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -65.536);
    upperbound_ = vd(n_dimensions_, 65.536);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double RotatedHyperEllipsoidFunction::evaluate(std::span<const double> x) const {
    double sum = 0.0;
    double inner_sum = 0.0;
    for (double xi : x) {
        inner_sum += xi * xi;
        sum += inner_sum;
    }
    return sum;
}

string RotatedHyperEllipsoidFunction::name() const { return "Rotated Hyper-Ellipsoid Function"; }

string RotatedHyperEllipsoidFunction::description() const { return "Rotated Hyper-Ellipsoid Function"; }

std::unique_ptr<ProblemBase> RotatedHyperEllipsoidFunction::clone() const {
    return std::make_unique<RotatedHyperEllipsoidFunction>(*this);
}

// 11. Ackley
AckleyFunction::AckleyFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -32.768);
    upperbound_ = vd(n_dimensions_, 32.768);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double AckleyFunction::evaluate(std::span<const double> x) const {
    constexpr double a = 20.0;
    constexpr double b = 0.2;
    constexpr double c = 2.0 * std::numbers::pi;
    double sum1 = 0.0;
    double sum2 = 0.0;
    for (double xi : x) {
        sum1 += xi * xi;
        sum2 += std::cos(c * xi);
    }
    const double inv_n = 1.0 / static_cast<double>(x.size());
    const double term1 = -a * std::exp(-b * std::sqrt(sum1 * inv_n));
    const double term2 = -std::exp(sum2 * inv_n);
    return term1 + term2 + a + std::numbers::e;
}

string AckleyFunction::name() const { return "Ackley Function"; }

string AckleyFunction::description() const { return "Ackley function"; }

std::unique_ptr<ProblemBase> AckleyFunction::clone() const { return std::make_unique<AckleyFunction>(*this); }

// 12. Griewank
GriewankFunction::GriewankFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -600.0);
    upperbound_ = vd(n_dimensions_, 600.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double GriewankFunction::evaluate(std::span<const double> x) const {
    double sum = 0.0;
    double prod = 1.0;
    for (size_t i = 0; i < x.size(); ++i) {
        sum += (x[i] * x[i]) / 4000.0;
        prod *= std::cos(x[i] / std::sqrt(static_cast<double>(i + 1)));
    }
    return sum - prod + 1.0;
}

string GriewankFunction::name() const { return "Griewank Function"; }

string GriewankFunction::description() const { return "Griewank function"; }

std::unique_ptr<ProblemBase> GriewankFunction::clone() const {
    return std::make_unique<GriewankFunction>(*this);
}

// 13. Branin
BraninFunction::BraninFunction() {
    n_dimensions_ = 2;
    lowerbound_ = {-5.0, 0.0};
    upperbound_ = {10.0, 15.0};
    optimum_value_ = 5.0 / (4.0 * std::numbers::pi);
    optimum_position_ = {std::numbers::pi, 2.275};
}

double BraninFunction::evaluate(std::span<const double> x) const {
    constexpr double a = 1.0;
    constexpr double b = 5.1 / (4.0 * std::numbers::pi * std::numbers::pi);
    constexpr double c = 5.0 / std::numbers::pi;
    constexpr double r = 6.0;
    constexpr double s = 10.0;
    constexpr double t = 1.0 / (8.0 * std::numbers::pi);
    return a * sq(x[1] - b * x[0] * x[0] + c * x[0] - r) + s * (1.0 - t) * std::cos(x[0]) + s;
}

string BraninFunction::name() const { return "Branin Function"; }

string BraninFunction::description() const { return "Branin function"; }

std::unique_ptr<ProblemBase> BraninFunction::clone() const { return std::make_unique<BraninFunction>(*this); }

// 14. Six-Hump Camel
SixHumpCamelFunction::SixHumpCamelFunction() {
    n_dimensions_ = 2;
    lowerbound_ = {-3.0, -2.0};
    upperbound_ = {3.0, 2.0};
    optimum_value_ = -1.0316284534898774;
    optimum_position_ = {0.08984201310031806, -0.7126564030207396};
}

double SixHumpCamelFunction::evaluate(std::span<const double> x) const {
    const double x1 = x[0];
    const double x2 = x[1];
    const double x1_sq = x1 * x1;
    const double x2_sq = x2 * x2;
    return (4.0 - 2.1 * x1_sq + (x1_sq * x1_sq) / 3.0) * x1_sq + x1 * x2 + (-4.0 + 4.0 * x2_sq) * x2_sq;
}

string SixHumpCamelFunction::name() const { return "Six-Hump Camel Function"; }

string SixHumpCamelFunction::description() const { return "Six-Hump Camel function"; }

std::unique_ptr<ProblemBase> SixHumpCamelFunction::clone() const {
    return std::make_unique<SixHumpCamelFunction>(*this);
}

// 15. Bukin N. 6
BukinN6Function::BukinN6Function() {
    lowerbound_ = {-15.0, -3.0};
    upperbound_ = {-5.0, 3.0};
    n_dimensions_ = static_cast<uint32_t>(lowerbound_.size());
    optimum_value_ = 0.0;
    optimum_position_ = {-10.0, 1.0};
}

double BukinN6Function::evaluate(std::span<const double> x) const {
    return 100.0 * std::sqrt(std::fabs(x[1] - 0.01 * x[0] * x[0])) + 0.01 * std::fabs(x[0] + 10.0);
}

string BukinN6Function::name() const { return "Bukin N. 6 Function"; }

string BukinN6Function::description() const { return "Bukin N. 6 Function"; }

std::unique_ptr<ProblemBase> BukinN6Function::clone() const {
    return std::make_unique<BukinN6Function>(*this);
}

// 16. Cross-in-Tray
CrossInTrayFunction::CrossInTrayFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = -2.062611870822739;
    optimum_position_ = {1.349406608602084, 1.349406608602084};
}

double CrossInTrayFunction::evaluate(std::span<const double> x) const {
    const double e = std::exp(std::fabs(100.0 - std::sqrt(x[0] * x[0] + x[1] * x[1]) * std::numbers::inv_pi));
    return -0.0001 * std::pow(std::fabs(std::sin(x[0]) * std::sin(x[1]) * e) + 1.0, 0.1);
}

string CrossInTrayFunction::name() const { return "Cross-in-Tray Function"; }

string CrossInTrayFunction::description() const { return "Cross-in-Tray Function"; }

std::unique_ptr<ProblemBase> CrossInTrayFunction::clone() const {
    return std::make_unique<CrossInTrayFunction>(*this);
}

// 17. Drop-Wave
DropWaveFunction::DropWaveFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -5.12);
    upperbound_ = vd(n_dimensions_, 5.12);
    optimum_value_ = -1.0;
    optimum_position_ = {0.0, 0.0};
}

double DropWaveFunction::evaluate(std::span<const double> x) const {
    const double r = x[0] * x[0] + x[1] * x[1];
    return -(1.0 + std::cos(12.0 * std::sqrt(r))) / (0.5 * r + 2.0);
}

string DropWaveFunction::name() const { return "Drop-Wave Function"; }

string DropWaveFunction::description() const { return "Drop-Wave Function"; }

std::unique_ptr<ProblemBase> DropWaveFunction::clone() const {
    return std::make_unique<DropWaveFunction>(*this);
}

// 18. Eggholder
EggholderFunction::EggholderFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -512.0);
    upperbound_ = vd(n_dimensions_, 512.0);
    optimum_value_ = -959.6406627208507;
    optimum_position_ = {512.0, 404.231805123817};
}

double EggholderFunction::evaluate(std::span<const double> x) const {
    return -(x[1] + 47.0) * std::sin(std::sqrt(std::fabs(x[1] + x[0] * 0.5 + 47.0))) -
           x[0] * std::sin(std::sqrt(std::fabs(x[0] - x[1] - 47.0)));
}

string EggholderFunction::name() const { return "Eggholder Function"; }

string EggholderFunction::description() const { return "Eggholder Function"; }

std::unique_ptr<ProblemBase> EggholderFunction::clone() const {
    return std::make_unique<EggholderFunction>(*this);
}

// 19. Gramacy & Lee (2012)
GramacyLeeFunction::GramacyLeeFunction() {
    n_dimensions_ = 1;
    lowerbound_ = vd(n_dimensions_, 0.5);
    upperbound_ = vd(n_dimensions_, 2.5);
    optimum_value_ = -0.8690111349894997;
    optimum_position_ = {0.548563444114526};
}

double GramacyLeeFunction::evaluate(std::span<const double> x) const {
    return std::sin(10.0 * std::numbers::pi * x[0]) / (2.0 * x[0]) + pow4(x[0] - 1.0);
}

string GramacyLeeFunction::name() const { return "Gramacy & Lee (2012) Function"; }

string GramacyLeeFunction::description() const { return "Gramacy & Lee (2012) Function"; }

std::unique_ptr<ProblemBase> GramacyLeeFunction::clone() const {
    return std::make_unique<GramacyLeeFunction>(*this);
}

// 20. Holder Table
HolderTableFunction::HolderTableFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = -19.20850256788675;
    optimum_position_ = {8.055023472141116, 9.664590028909654};
}

double HolderTableFunction::evaluate(std::span<const double> x) const {
    return -std::fabs(std::sin(x[0]) * std::cos(x[1]) *
                      std::exp(std::fabs(1.0 - std::sqrt(x[0] * x[0] + x[1] * x[1]) * std::numbers::inv_pi)));
}

string HolderTableFunction::name() const { return "Holder Table Function"; }

string HolderTableFunction::description() const { return "Holder Table Function"; }

std::unique_ptr<ProblemBase> HolderTableFunction::clone() const {
    return std::make_unique<HolderTableFunction>(*this);
}

// 21. Langermann
LangermannFunction::LangermannFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, 0.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = -5.162126159963983;
    optimum_position_ = {2.0029921178510786, 1.0060959390313204};
}

double LangermannFunction::evaluate(std::span<const double> x) const {
    static constexpr double c[5] = {1.0, 2.0, 5.0, 2.0, 3.0};
    static constexpr double a[5][2] = {{3.0, 5.0}, {5.0, 2.0}, {2.0, 1.0}, {1.0, 4.0}, {7.0, 9.0}};
    double sum = 0.0;
    for (int i = 0; i < 5; ++i) {
        const double d2 = sq(x[0] - a[i][0]) + sq(x[1] - a[i][1]);
        sum += c[i] * std::exp(-d2 * std::numbers::inv_pi) * std::cos(std::numbers::pi * d2);
    }
    return -sum;
}

string LangermannFunction::name() const { return "Langermann Function"; }

string LangermannFunction::description() const { return "Langermann Function"; }

std::unique_ptr<ProblemBase> LangermannFunction::clone() const {
    return std::make_unique<LangermannFunction>(*this);
}

// 22. Levy
LevyFunction::LevyFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 1.0);
}

double LevyFunction::evaluate(std::span<const double> x) const {
    auto w = [&](size_t i) { return 1.0 + (x[i] - 1.0) * 0.25; };
    const double w0 = w(0);
    double sum = sq(std::sin(std::numbers::pi * w0));
    for (size_t i = 0; i + 1 < x.size(); ++i) {
        const double wi = w(i);
        sum += sq(wi - 1.0) * (1.0 + 10.0 * sq(std::sin(std::numbers::pi * wi + 1.0)));
    }
    const double wn = w(x.size() - 1);
    return sum + sq(wn - 1.0) * (1.0 + sq(std::sin(2.0 * std::numbers::pi * wn)));
}

string LevyFunction::name() const { return "Levy Function"; }

string LevyFunction::description() const { return "Levy Function"; }

std::unique_ptr<ProblemBase> LevyFunction::clone() const { return std::make_unique<LevyFunction>(*this); }

// 23. Levy N. 13
LevyN13Function::LevyN13Function() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = 0.0;
    optimum_position_ = {1.0, 1.0};
}

double LevyN13Function::evaluate(std::span<const double> x) const {
    return sq(std::sin(3.0 * std::numbers::pi * x[0])) +
           sq(x[0] - 1.0) * (1.0 + sq(std::sin(3.0 * std::numbers::pi * x[1]))) +
           sq(x[1] - 1.0) * (1.0 + sq(std::sin(2.0 * std::numbers::pi * x[1])));
}

string LevyN13Function::name() const { return "Levy Function N. 13"; }

string LevyN13Function::description() const { return "Levy Function N. 13"; }

std::unique_ptr<ProblemBase> LevyN13Function::clone() const {
    return std::make_unique<LevyN13Function>(*this);
}

// 24. Schaeffer N. 2
SchaefferN2Function::SchaefferN2Function() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -100.0);
    upperbound_ = vd(n_dimensions_, 100.0);
    optimum_value_ = 0.0;
    optimum_position_ = {0.0, 0.0};
}

double SchaefferN2Function::evaluate(std::span<const double> x) const {
    const double r = x[0] * x[0] + x[1] * x[1];
    const double radius = std::sqrt(r);
    const double value = sq(std::sin(radius)) - 0.5;
    return 0.5 + value / sq(1.0 + 0.001 * r);
}

string SchaefferN2Function::name() const { return "Schaeffer Function N. 2"; }

string SchaefferN2Function::description() const { return "Schaeffer Function N. 2"; }

std::unique_ptr<ProblemBase> SchaefferN2Function::clone() const {
    return std::make_unique<SchaefferN2Function>(*this);
}

// 25. Schaeffer N. 4
SchaefferN4Function::SchaefferN4Function() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -100.0);
    upperbound_ = vd(n_dimensions_, 100.0);
    optimum_value_ = 0.002455858169504888;
    optimum_position_ = {1.5692309531641273, 0.0};
}

double SchaefferN4Function::evaluate(std::span<const double> x) const {
    const double r = x[0] * x[0] + x[1] * x[1];
    const double radius = std::sqrt(r);
    const double value = sq(std::sin(std::cos(radius))) - 0.5;
    return 0.5 + value / sq(1.0 + 0.001 * r);
}

string SchaefferN4Function::name() const { return "Schaeffer Function N. 4"; }

string SchaefferN4Function::description() const { return "Schaeffer Function N. 4"; }

std::unique_ptr<ProblemBase> SchaefferN4Function::clone() const {
    return std::make_unique<SchaefferN4Function>(*this);
}

// 26. Shubert
ShubertFunction::ShubertFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = -186.7309088310239;
    optimum_position_ = {-7.708313736202932, -7.083506407715986};
}

double ShubertFunction::evaluate(std::span<const double> x) const {
    double p0 = 0.0;
    double p1 = 0.0;
    for (int i = 1; i <= 5; ++i) {
        p0 += i * std::cos((i + 1) * x[0] + i);
        p1 += i * std::cos((i + 1) * x[1] + i);
    }
    return p0 * p1;
}

string ShubertFunction::name() const { return "Shubert Function"; }

string ShubertFunction::description() const { return "Shubert Function"; }

std::unique_ptr<ProblemBase> ShubertFunction::clone() const {
    return std::make_unique<ShubertFunction>(*this);
}

// 27. Bohachevsky
BohachevskyFunction::BohachevskyFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -100.0);
    upperbound_ = vd(n_dimensions_, 100.0);
    optimum_value_ = 0.0;
    optimum_position_ = {0.0, 0.0};
}

double BohachevskyFunction::evaluate(std::span<const double> x) const {
    return x[0] * x[0] + 2.0 * x[1] * x[1] - 0.3 * std::cos(3.0 * std::numbers::pi * x[0]) -
           0.4 * std::cos(4.0 * std::numbers::pi * x[1]) + 0.7;
}

string BohachevskyFunction::name() const { return "Bohachevsky Function"; }

string BohachevskyFunction::description() const { return "Bohachevsky Function"; }

std::unique_ptr<ProblemBase> BohachevskyFunction::clone() const {
    return std::make_unique<BohachevskyFunction>(*this);
}

// 28. Perm 0,d,beta
Perm0DBetaFunction::Perm0DBetaFunction() {
    n_dimensions_ = 4;
    lowerbound_ = vd(n_dimensions_, -4.0);
    upperbound_ = vd(n_dimensions_, 4.0);
    optimum_value_ = 0.0;
    optimum_position_ = {1.0, 2.0, 3.0, 4.0};
}

double Perm0DBetaFunction::evaluate(std::span<const double> x) const {
    constexpr double beta = 10.0;
    double outer = 0.0;
    for (size_t i = 1; i <= x.size(); ++i) {
        double inner = 0.0;
        for (size_t j = 1; j <= x.size(); ++j) {
            const double jd = static_cast<double>(j);
            inner += (pow_int(jd, i) + beta) * (pow_int(x[j - 1] / jd, i) - 1.0);
        }
        outer += inner * inner;
    }
    return outer;
}

string Perm0DBetaFunction::name() const { return "Perm Function 0,d,beta"; }

string Perm0DBetaFunction::description() const { return "Perm Function 0,d,beta"; }

std::unique_ptr<ProblemBase> Perm0DBetaFunction::clone() const {
    return std::make_unique<Perm0DBetaFunction>(*this);
}

// 29. Sum of Different Powers
SumDifferentPowersFunction::SumDifferentPowersFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -1.0);
    upperbound_ = vd(n_dimensions_, 1.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double SumDifferentPowersFunction::evaluate(std::span<const double> x) const {
    double s = 0.0;
    for (size_t i = 0; i < x.size(); ++i) {
        s += pow_int(std::fabs(x[i]), i + 2);
    }
    return s;
}

string SumDifferentPowersFunction::name() const { return "Sum of Different Powers Function"; }

string SumDifferentPowersFunction::description() const { return "Sum of Different Powers Function"; }

std::unique_ptr<ProblemBase> SumDifferentPowersFunction::clone() const {
    return std::make_unique<SumDifferentPowersFunction>(*this);
}

// 30. Sum Squares
SumSquaresFunction::SumSquaresFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double SumSquaresFunction::evaluate(std::span<const double> x) const {
    double s = 0.0;
    for (size_t i = 0; i < x.size(); ++i) {
        s += static_cast<double>(i + 1) * x[i] * x[i];
    }
    return s;
}

string SumSquaresFunction::name() const { return "Sum Squares Function"; }

string SumSquaresFunction::description() const { return "Sum Squares Function"; }

std::unique_ptr<ProblemBase> SumSquaresFunction::clone() const {
    return std::make_unique<SumSquaresFunction>(*this);
}

// 31. Trid
TridFunction::TridFunction() {
    n_dimensions_ = 6;
    lowerbound_ = vd(n_dimensions_, -36.0);
    upperbound_ = vd(n_dimensions_, 36.0);
    optimum_value_ = -50.0;
    optimum_position_ = {6.0, 10.0, 12.0, 12.0, 10.0, 6.0};
}

double TridFunction::evaluate(std::span<const double> x) const {
    double s = 0.0;
    for (double v : x) {
        s += sq(v - 1.0);
    }
    for (size_t i = 1; i < x.size(); ++i) {
        s -= x[i] * x[i - 1];
    }
    return s;
}

string TridFunction::name() const { return "Trid Function"; }

string TridFunction::description() const { return "Trid Function"; }

std::unique_ptr<ProblemBase> TridFunction::clone() const { return std::make_unique<TridFunction>(*this); }

// 32. Booth
BoothFunction::BoothFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = 0.0;
    optimum_position_ = {1.0, 3.0};
}

double BoothFunction::evaluate(std::span<const double> x) const {
    return sq(x[0] + 2.0 * x[1] - 7.0) + sq(2.0 * x[0] + x[1] - 5.0);
}

string BoothFunction::name() const { return "Booth Function"; }

string BoothFunction::description() const { return "Booth Function"; }

std::unique_ptr<ProblemBase> BoothFunction::clone() const { return std::make_unique<BoothFunction>(*this); }

// 33. Matyas
MatyasFunction::MatyasFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = 0.0;
    optimum_position_ = {0.0, 0.0};
}

double MatyasFunction::evaluate(std::span<const double> x) const {
    return 0.26 * (x[0] * x[0] + x[1] * x[1]) - 0.48 * x[0] * x[1];
}

string MatyasFunction::name() const { return "Matyas Function"; }

string MatyasFunction::description() const { return "Matyas Function"; }

std::unique_ptr<ProblemBase> MatyasFunction::clone() const { return std::make_unique<MatyasFunction>(*this); }

// 34. McCormick
McCormickFunction::McCormickFunction() {
    lowerbound_ = {-1.5, -3.0};
    upperbound_ = {4.0, 4.0};
    n_dimensions_ = static_cast<uint32_t>(lowerbound_.size());
    optimum_value_ = -1.9132229549810367;
    optimum_position_ = {-0.5471975511965976, -1.5471975511965976};
}

double McCormickFunction::evaluate(std::span<const double> x) const {
    return std::sin(x[0] + x[1]) + sq(x[0] - x[1]) - 1.5 * x[0] + 2.5 * x[1] + 1.0;
}

string McCormickFunction::name() const { return "McCormick Function"; }

string McCormickFunction::description() const { return "McCormick Function"; }

std::unique_ptr<ProblemBase> McCormickFunction::clone() const {
    return std::make_unique<McCormickFunction>(*this);
}

// 35. Power Sum
PowerSumFunction::PowerSumFunction() {
    n_dimensions_ = 4;
    lowerbound_ = vd(n_dimensions_, 0.0);
    upperbound_ = vd(n_dimensions_, 4.0);
    optimum_value_ = 0.0;
    optimum_position_ = {1.0, 2.0, 2.0, 3.0};
}

double PowerSumFunction::evaluate(std::span<const double> x) const {
    static constexpr double b[4] = {8.0, 18.0, 44.0, 114.0};
    double t1 = 0.0;
    double t2 = 0.0;
    double t3 = 0.0;
    double t4 = 0.0;
    for (double v : x) {
        const double v2 = v * v;
        t1 += v;
        t2 += v2;
        t3 += v2 * v;
        t4 += v2 * v2;
    }
    return sq(t1 - b[0]) + sq(t2 - b[1]) + sq(t3 - b[2]) + sq(t4 - b[3]);
}

string PowerSumFunction::name() const { return "Power Sum Function"; }

string PowerSumFunction::description() const { return "Power Sum Function"; }

std::unique_ptr<ProblemBase> PowerSumFunction::clone() const {
    return std::make_unique<PowerSumFunction>(*this);
}

// 36. Zakharov
ZakharovFunction::ZakharovFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -5.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double ZakharovFunction::evaluate(std::span<const double> x) const {
    double s = 0.0;
    double w = 0.0;
    for (size_t i = 0; i < x.size(); ++i) {
        s += x[i] * x[i];
        w += 0.5 * static_cast<double>(i + 1) * x[i];
    }
    const double w2 = w * w;
    return s + w2 + w2 * w2;
}

string ZakharovFunction::name() const { return "Zakharov Function"; }

string ZakharovFunction::description() const { return "Zakharov Function"; }

std::unique_ptr<ProblemBase> ZakharovFunction::clone() const {
    return std::make_unique<ZakharovFunction>(*this);
}

// 37. Three-Hump Camel
ThreeHumpCamelFunction::ThreeHumpCamelFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -5.0);
    upperbound_ = vd(n_dimensions_, 5.0);
    optimum_value_ = 0.0;
    optimum_position_ = {0.0, 0.0};
}

double ThreeHumpCamelFunction::evaluate(std::span<const double> x) const {
    const double x0_sq = x[0] * x[0];
    return 2.0 * x0_sq - 1.05 * x0_sq * x0_sq + (x0_sq * x0_sq * x0_sq) / 6.0 + x[0] * x[1] + x[1] * x[1];
}

string ThreeHumpCamelFunction::name() const { return "Three-Hump Camel Function"; }

string ThreeHumpCamelFunction::description() const { return "Three-Hump Camel Function"; }

std::unique_ptr<ProblemBase> ThreeHumpCamelFunction::clone() const {
    return std::make_unique<ThreeHumpCamelFunction>(*this);
}

// 38. Dixon-Price
DixonPriceFunction::DixonPriceFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = 0.0;
    vd opt(n_dimensions_, 1.0);
    for (size_t i = 1; i < n_dimensions_; ++i) {
        opt[i] = std::sqrt(0.5 * opt[i - 1]);
    }
    optimum_position_ = std::move(opt);
}

double DixonPriceFunction::evaluate(std::span<const double> x) const {
    double s = sq(x[0] - 1.0);
    for (size_t i = 1; i < x.size(); ++i) {
        s += static_cast<double>(i + 1) * sq(2.0 * x[i] * x[i] - x[i - 1]);
    }
    return s;
}

string DixonPriceFunction::name() const { return "Dixon-Price Function"; }

string DixonPriceFunction::description() const { return "Dixon-Price Function"; }

std::unique_ptr<ProblemBase> DixonPriceFunction::clone() const {
    return std::make_unique<DixonPriceFunction>(*this);
}

// 39. De Jong N. 5
DeJongN5Function::DeJongN5Function() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -65.536);
    upperbound_ = vd(n_dimensions_, 65.536);
    optimum_value_ = 0.48566516384767233;
    optimum_position_ = {-1.3659658105733854, -1.4741510716539545};
}

double DeJongN5Function::evaluate(std::span<const double> x) const {
    double s = 0.0;
    for (int i = 0; i < 25; ++i) {
        const double a = static_cast<double>(i % 5 - 2);
        const double b = static_cast<double>(i / 5 - 2);
        s += 1.0 / (static_cast<double>(i + 1) + pow6(x[0] - a) + pow6(x[1] - b));
    }
    return 1.0 / (0.002 + s);
}

string DeJongN5Function::name() const { return "De Jong Function N. 5"; }

string DeJongN5Function::description() const { return "De Jong Function N. 5"; }

std::unique_ptr<ProblemBase> DeJongN5Function::clone() const {
    return std::make_unique<DeJongN5Function>(*this);
}

// 40. Beale
BealeFunction::BealeFunction() {
    n_dimensions_ = 2;
    lowerbound_ = vd(n_dimensions_, -4.5);
    upperbound_ = vd(n_dimensions_, 4.5);
    optimum_value_ = 0.0;
    optimum_position_ = {3.0, 0.5};
}

double BealeFunction::evaluate(std::span<const double> x) const {
    const double y = x[1];
    const double y2 = y * y;
    return sq(1.5 - x[0] + x[0] * y) + sq(2.25 - x[0] + x[0] * y2) + sq(2.625 - x[0] + x[0] * y2 * y);
}

string BealeFunction::name() const { return "Beale Function"; }

string BealeFunction::description() const { return "Beale Function"; }

std::unique_ptr<ProblemBase> BealeFunction::clone() const { return std::make_unique<BealeFunction>(*this); }

// 41. Colville
ColvilleFunction::ColvilleFunction() {
    n_dimensions_ = 4;
    lowerbound_ = vd(n_dimensions_, -10.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 1.0);
}

double ColvilleFunction::evaluate(std::span<const double> x) const {
    return 100.0 * sq(x[0] * x[0] - x[1]) + sq(x[0] - 1.0) + sq(x[2] - 1.0) + 90.0 * sq(x[2] * x[2] - x[3]) +
           10.1 * (sq(x[1] - 1.0) + sq(x[3] - 1.0)) + 19.8 * (x[1] - 1.0) * (x[3] - 1.0);
}

string ColvilleFunction::name() const { return "Colville Function"; }

string ColvilleFunction::description() const { return "Colville Function"; }

std::unique_ptr<ProblemBase> ColvilleFunction::clone() const {
    return std::make_unique<ColvilleFunction>(*this);
}

// 42. Forrester et al. (2008)
ForresterFunction::ForresterFunction() {
    n_dimensions_ = 1;
    lowerbound_ = vd(n_dimensions_, 0.0);
    upperbound_ = vd(n_dimensions_, 1.0);
    optimum_value_ = -6.020740055767083;
    optimum_position_ = {0.757248757841856};
}

double ForresterFunction::evaluate(std::span<const double> x) const {
    return sq(6.0 * x[0] - 2.0) * std::sin(12.0 * x[0] - 4.0);
}

string ForresterFunction::name() const { return "Forrester et al. (2008) Function"; }

string ForresterFunction::description() const { return "Forrester et al. (2008) Function"; }

std::unique_ptr<ProblemBase> ForresterFunction::clone() const {
    return std::make_unique<ForresterFunction>(*this);
}

// 43. Hartmann 3-D
Hartmann3DFunction::Hartmann3DFunction() {
    n_dimensions_ = 3;
    lowerbound_ = vd(n_dimensions_, 0.0);
    upperbound_ = vd(n_dimensions_, 1.0);
    optimum_value_ = -3.9592321900087843;
    optimum_position_ = {0.1861317720106997, 0.2037615631454064, 0.5604625626767599};
}

double Hartmann3DFunction::evaluate(std::span<const double> x) const { return evaluate_hartmann<3>(x); }

string Hartmann3DFunction::name() const { return "Hartmann 3-D Function"; }

string Hartmann3DFunction::description() const { return "Hartmann 3-D Function"; }

std::unique_ptr<ProblemBase> Hartmann3DFunction::clone() const {
    return std::make_unique<Hartmann3DFunction>(*this);
}

// 44. Hartmann 4-D
Hartmann4DFunction::Hartmann4DFunction() {
    n_dimensions_ = 4;
    lowerbound_ = vd(n_dimensions_, 0.0);
    upperbound_ = vd(n_dimensions_, 1.0);
    optimum_value_ = -3.7298405844855926;
    optimum_position_ = {0.1873952696137886, 0.1941515225054425, 0.5579177760753384, 0.2647796202689952};
}

double Hartmann4DFunction::evaluate(std::span<const double> x) const { return evaluate_hartmann<4>(x); }

string Hartmann4DFunction::name() const { return "Hartmann 4-D Function"; }

string Hartmann4DFunction::description() const { return "Hartmann 4-D Function"; }

std::unique_ptr<ProblemBase> Hartmann4DFunction::clone() const {
    return std::make_unique<Hartmann4DFunction>(*this);
}

// 45. Hartmann 6-D
Hartmann6DFunction::Hartmann6DFunction() {
    n_dimensions_ = 6;
    lowerbound_ = vd(n_dimensions_, 0.0);
    upperbound_ = vd(n_dimensions_, 1.0);
    optimum_value_ = -3.3223680114155139;
    optimum_position_ = {0.2016895082787176, 0.1500106866180134, 0.4768739781243083,
                         0.2753324299136224, 0.311651613267918,  0.6573005307902035};
}

double Hartmann6DFunction::evaluate(std::span<const double> x) const { return evaluate_hartmann<6>(x); }

string Hartmann6DFunction::name() const { return "Hartmann 6-D Function"; }

string Hartmann6DFunction::description() const { return "Hartmann 6-D Function"; }

std::unique_ptr<ProblemBase> Hartmann6DFunction::clone() const {
    return std::make_unique<Hartmann6DFunction>(*this);
}

// 46. Perm d,beta
PermDBetaFunction::PermDBetaFunction() {
    n_dimensions_ = 4;
    lowerbound_ = vd(n_dimensions_, -4.0);
    upperbound_ = vd(n_dimensions_, 4.0);
    optimum_value_ = 0.0;
    optimum_position_ = {1.0, 0.5, 1.0 / 3.0, 0.25};
}

double PermDBetaFunction::evaluate(std::span<const double> x) const {
    constexpr double beta = 10.0;
    double outer = 0.0;
    for (size_t i = 1; i <= x.size(); ++i) {
        double inner = 0.0;
        for (size_t j = 1; j <= x.size(); ++j) {
            const double jd = static_cast<double>(j);
            inner += (jd + beta) * (pow_int(x[j - 1], i) - pow_int(1.0 / jd, i));
        }
        outer += inner * inner;
    }
    return outer;
}

string PermDBetaFunction::name() const { return "Perm Function d,beta"; }

string PermDBetaFunction::description() const { return "Perm Function d,beta"; }

std::unique_ptr<ProblemBase> PermDBetaFunction::clone() const {
    return std::make_unique<PermDBetaFunction>(*this);
}

// 47. Shekel
ShekelFunction::ShekelFunction() {
    n_dimensions_ = 4;
    lowerbound_ = vd(n_dimensions_, 0.0);
    upperbound_ = vd(n_dimensions_, 10.0);
    optimum_value_ = -10.536409816692043;
    optimum_position_ = {4.000746524100082, 4.000592927521216, 3.999663390535462, 3.999509792916311};
}

double ShekelFunction::evaluate(std::span<const double> x) const {
    static constexpr double a[10][4] = {
        {4.0, 4.0, 4.0, 4.0}, {1.0, 1.0, 1.0, 1.0}, {8.0, 8.0, 8.0, 8.0}, {6.0, 6.0, 6.0, 6.0},
        {3.0, 7.0, 3.0, 7.0}, {2.0, 9.0, 2.0, 9.0}, {5.0, 5.0, 3.0, 3.0}, {8.0, 1.0, 8.0, 1.0},
        {6.0, 2.0, 6.0, 2.0}, {7.0, 3.6, 7.0, 3.6},
    };
    static constexpr double c[10] = {0.1, 0.2, 0.2, 0.4, 0.4, 0.6, 0.3, 0.7, 0.5, 0.5};
    double s = 0.0;
    for (int i = 0; i < 10; ++i) {
        double q = c[i];
        for (int j = 0; j < 4; ++j) {
            q += sq(x[j] - a[i][j]);
        }
        s -= 1.0 / q;
    }
    return s;
}

string ShekelFunction::name() const { return "Shekel Function"; }

string ShekelFunction::description() const { return "Shekel Function"; }

std::unique_ptr<ProblemBase> ShekelFunction::clone() const { return std::make_unique<ShekelFunction>(*this); }

// 48. Powell
PowellFunction::PowellFunction() {
    n_dimensions_ = 4;
    lowerbound_ = vd(n_dimensions_, -4.0);
    upperbound_ = vd(n_dimensions_, 5.0);
    optimum_value_ = 0.0;
    optimum_position_ = vd(n_dimensions_, 0.0);
}

double PowellFunction::evaluate(std::span<const double> x) const {
    return sq(x[0] + 10.0 * x[1]) + 5.0 * sq(x[2] - x[3]) + pow4(x[1] - 2.0 * x[2]) +
           10.0 * pow4(x[0] - x[3]);
}

string PowellFunction::name() const { return "Powell Function"; }

string PowellFunction::description() const { return "Powell Function"; }

std::unique_ptr<ProblemBase> PowellFunction::clone() const { return std::make_unique<PowellFunction>(*this); }

// 49. Styblinski-Tang
StyblinskiTangFunction::StyblinskiTangFunction() {
    n_dimensions_ = 30;
    lowerbound_ = vd(n_dimensions_, -5.0);
    upperbound_ = vd(n_dimensions_, 5.0);
    optimum_value_ = -1174.9849711131426;
    optimum_position_ = vd(n_dimensions_, -2.903534027771177);
}

double StyblinskiTangFunction::evaluate(std::span<const double> x) const {
    double s = 0.0;
    for (double v : x) {
        s += pow4(v) - 16.0 * v * v + 5.0 * v;
    }
    return s * 0.5;
}

string StyblinskiTangFunction::name() const { return "Styblinski-Tang Function"; }

string StyblinskiTangFunction::description() const { return "Styblinski-Tang Function"; }

std::unique_ptr<ProblemBase> StyblinskiTangFunction::clone() const {
    return std::make_unique<StyblinskiTangFunction>(*this);
}
