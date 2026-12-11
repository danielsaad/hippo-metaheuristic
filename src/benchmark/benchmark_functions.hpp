#ifndef BENCHMARK_FUNCTIONS_H
#define BENCHMARK_FUNCTIONS_H

#include "core/problem.hpp"
#include "ho/function.hpp" // TODO Change this
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <tuple>
#include <vector>

using vd = std::vector<double>;
using std::string;

class BenchmarkFunctionBase : public ProblemBase {
  public:
    using ::ProblemBase::ProblemBase; // Inherit constructors
    virtual string name() const = 0;
    virtual string description() const = 0;

    virtual std::optional<double> optimum_value() const { return optimum_value_; }

    virtual std::optional<vd> optimum_position() const { return optimum_position_; }

    std::tuple<uint32_t, vd, vd, std::function<double(const vd &)>> get_info() const {
        return std::make_tuple(n_dimensions_, lowerbound_, upperbound_,
                               [this](const vd &x) { return evaluate(std::span<const double>(x)); });
    }

  protected:
    std::optional<double> optimum_value_ = std::nullopt;
    std::optional<vd> optimum_position_ = std::nullopt;
};

#define DECLARE_BENCHMARK_FUNCTION(ClassName)                                                                \
    class ClassName : public BenchmarkFunctionBase {                                                         \
      public:                                                                                                \
        ClassName();                                                                                         \
        double evaluate(std::span<const double> x) const override;                                           \
        string name() const override;                                                                        \
        string description() const override;                                                                 \
        std::unique_ptr<ProblemBase> clone() const override;                                                 \
    }

DECLARE_BENCHMARK_FUNCTION(SphereFunction);
DECLARE_BENCHMARK_FUNCTION(RosenbrockFunction);
DECLARE_BENCHMARK_FUNCTION(RastriginFunction);
DECLARE_BENCHMARK_FUNCTION(GoldsteinPriceFunction);

/**
 * @brief Shifted Schwefel function
 */
DECLARE_BENCHMARK_FUNCTION(SchwefelFunction);
DECLARE_BENCHMARK_FUNCTION(Schwefel222Function);

/**
 * @brief Eason's Function. Global minimum f(x)=-1 at (pi,pi)
 */
DECLARE_BENCHMARK_FUNCTION(EasonFunction);
DECLARE_BENCHMARK_FUNCTION(MichalewiczFunction);
DECLARE_BENCHMARK_FUNCTION(HyperEllipsoidFunction);
DECLARE_BENCHMARK_FUNCTION(RotatedHyperEllipsoidFunction);
DECLARE_BENCHMARK_FUNCTION(AckleyFunction);
DECLARE_BENCHMARK_FUNCTION(GriewankFunction);
DECLARE_BENCHMARK_FUNCTION(BraninFunction);
DECLARE_BENCHMARK_FUNCTION(SixHumpCamelFunction);
DECLARE_BENCHMARK_FUNCTION(BukinN6Function);
DECLARE_BENCHMARK_FUNCTION(CrossInTrayFunction);
DECLARE_BENCHMARK_FUNCTION(DropWaveFunction);
DECLARE_BENCHMARK_FUNCTION(EggholderFunction);
DECLARE_BENCHMARK_FUNCTION(GramacyLeeFunction);
DECLARE_BENCHMARK_FUNCTION(HolderTableFunction);
DECLARE_BENCHMARK_FUNCTION(LangermannFunction);
DECLARE_BENCHMARK_FUNCTION(LevyFunction);
DECLARE_BENCHMARK_FUNCTION(LevyN13Function);
DECLARE_BENCHMARK_FUNCTION(SchaefferN2Function);
DECLARE_BENCHMARK_FUNCTION(SchaefferN4Function);
DECLARE_BENCHMARK_FUNCTION(ShubertFunction);
DECLARE_BENCHMARK_FUNCTION(BohachevskyFunction);
DECLARE_BENCHMARK_FUNCTION(Perm0DBetaFunction);
DECLARE_BENCHMARK_FUNCTION(SumDifferentPowersFunction);
DECLARE_BENCHMARK_FUNCTION(SumSquaresFunction);
DECLARE_BENCHMARK_FUNCTION(TridFunction);
DECLARE_BENCHMARK_FUNCTION(BoothFunction);
DECLARE_BENCHMARK_FUNCTION(MatyasFunction);
DECLARE_BENCHMARK_FUNCTION(McCormickFunction);
DECLARE_BENCHMARK_FUNCTION(PowerSumFunction);
DECLARE_BENCHMARK_FUNCTION(ZakharovFunction);
DECLARE_BENCHMARK_FUNCTION(ThreeHumpCamelFunction);
DECLARE_BENCHMARK_FUNCTION(DixonPriceFunction);
DECLARE_BENCHMARK_FUNCTION(DeJongN5Function);
DECLARE_BENCHMARK_FUNCTION(BealeFunction);
DECLARE_BENCHMARK_FUNCTION(ColvilleFunction);
DECLARE_BENCHMARK_FUNCTION(ForresterFunction);
DECLARE_BENCHMARK_FUNCTION(Hartmann3DFunction);
DECLARE_BENCHMARK_FUNCTION(Hartmann4DFunction);
DECLARE_BENCHMARK_FUNCTION(Hartmann6DFunction);
DECLARE_BENCHMARK_FUNCTION(PermDBetaFunction);
DECLARE_BENCHMARK_FUNCTION(ShekelFunction);
DECLARE_BENCHMARK_FUNCTION(PowellFunction);
DECLARE_BENCHMARK_FUNCTION(StyblinskiTangFunction);

#undef DECLARE_BENCHMARK_FUNCTION

#endif // BENCHMARK_FUNCTIONS_H
