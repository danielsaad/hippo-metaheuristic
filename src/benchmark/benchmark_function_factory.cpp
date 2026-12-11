#include "benchmark/benchmark_function_factory.hpp"
#include "benchmark/bbob/bbob_function.hpp"
#include "benchmark/benchmark_functions.hpp"
#include "benchmark/cec/cec2017_function.hpp"
#include "benchmark/cec/cec2022_function.hpp"
#include "core/logging.hpp"

#include <format>
#include <memory>
#include <stdexcept>

std::unique_ptr<BenchmarkFunctionBase> BenchmarkFunctionFactory::create(int type) {
    switch (type) {
    case SPHERE:
        return std::make_unique<SphereFunction>();
    case ROSENBROCK:
        return std::make_unique<RosenbrockFunction>();
    case RASTRIGIN:
        return std::make_unique<RastriginFunction>();
    case GOLDSTEIN_PRICE:
        return std::make_unique<GoldsteinPriceFunction>();
    case SCHWEFEL:
        return std::make_unique<SchwefelFunction>();
    case SCHWEFEL_222:
        return std::make_unique<Schwefel222Function>();
    case EASON:
        return std::make_unique<EasonFunction>();
    case MICHALEWICZ:
        return std::make_unique<MichalewiczFunction>();
    case HYPER_ELLIPSOID:
        return std::make_unique<HyperEllipsoidFunction>();
    case ROTATED_HYPER_ELLIPSOID:
        return std::make_unique<RotatedHyperEllipsoidFunction>();
    case ACKLEY:
        return std::make_unique<AckleyFunction>();
    case GRIEWANK:
        return std::make_unique<GriewankFunction>();
    case BRANIN:
        return std::make_unique<BraninFunction>();
    case SIX_HUMP_CAMEL:
        return std::make_unique<SixHumpCamelFunction>();
    case BUKIN_N6:
        return std::make_unique<BukinN6Function>();
    case CROSS_IN_TRAY:
        return std::make_unique<CrossInTrayFunction>();
    case DROP_WAVE:
        return std::make_unique<DropWaveFunction>();
    case EGGHOLDER:
        return std::make_unique<EggholderFunction>();
    case GRAMACY_LEE:
        return std::make_unique<GramacyLeeFunction>();
    case HOLDER_TABLE:
        return std::make_unique<HolderTableFunction>();
    case LANGERMANN:
        return std::make_unique<LangermannFunction>();
    case LEVY:
        return std::make_unique<LevyFunction>();
    case LEVY_N13:
        return std::make_unique<LevyN13Function>();
    case SCHAEFFER_N2:
        return std::make_unique<SchaefferN2Function>();
    case SCHAEFFER_N4:
        return std::make_unique<SchaefferN4Function>();
    case SHUBERT:
        return std::make_unique<ShubertFunction>();
    case BOHACHEVSKY:
        return std::make_unique<BohachevskyFunction>();
    case PERM_0DB:
        return std::make_unique<Perm0DBetaFunction>();
    case SUM_DIFFERENT_POWERS:
        return std::make_unique<SumDifferentPowersFunction>();
    case SUM_SQUARES:
        return std::make_unique<SumSquaresFunction>();
    case TRID:
        return std::make_unique<TridFunction>();
    case BOOTH:
        return std::make_unique<BoothFunction>();
    case MATYAS:
        return std::make_unique<MatyasFunction>();
    case MCCORMICK:
        return std::make_unique<McCormickFunction>();
    case POWER_SUM:
        return std::make_unique<PowerSumFunction>();
    case ZAKHAROV:
        return std::make_unique<ZakharovFunction>();
    case THREE_HUMP_CAMEL:
        return std::make_unique<ThreeHumpCamelFunction>();
    case DIXON_PRICE:
        return std::make_unique<DixonPriceFunction>();
    case DE_JONG_N5:
        return std::make_unique<DeJongN5Function>();
    case BEALE:
        return std::make_unique<BealeFunction>();
    case COLVILLE:
        return std::make_unique<ColvilleFunction>();
    case FORRESTER_2008:
        return std::make_unique<ForresterFunction>();
    case HARTMANN_3D:
        return std::make_unique<Hartmann3DFunction>();
    case HARTMANN_4D:
        return std::make_unique<Hartmann4DFunction>();
    case HARTMANN_6D:
        return std::make_unique<Hartmann6DFunction>();
    case PERM_DB:
        return std::make_unique<PermDBetaFunction>();
    case SHEKEL:
        return std::make_unique<ShekelFunction>();
    case POWELL:
        return std::make_unique<PowellFunction>();
    case STYBLINSKI_TANG:
        return std::make_unique<StyblinskiTangFunction>();
    default:
        return nullptr;
    }
}

std::unique_ptr<BenchmarkFunctionBase> BenchmarkFunctionFactory::create(const BenchmarkSpec &spec) {
    switch (spec.suite) {
    case BenchmarkSuite::Classic: {
        auto fn = create(spec.function_id);
        if (fn == nullptr) {
            throw std::invalid_argument(std::format("Invalid classic function ID: {}", spec.function_id));
        }
        if (spec.dimension.has_value() and *spec.dimension != fn->n_dimensions()) {
            throw std::invalid_argument(std::format(
                "Classic function '{}' has fixed dimension {}, cannot override with --dimension {}",
                fn->name(), fn->n_dimensions(), *spec.dimension));
        }
        return fn;
    }
    case BenchmarkSuite::Cec2017: {
        const uint32_t dim = spec.dimension.value_or(BenchmarkSpec::DEFAULT_SUITE_DIMENSION);
        if (spec.function_id == 2) {
            logging::warn("CEC 2017 F2 (Shifted and Rotated Sum of Different Power) was officially excluded "
                          "by the competition organizers due to numerical instability in higher dimensions.");
        }
        return std::make_unique<Cec2017Function>(spec.function_id, dim, spec.data_dir);
    }
    case BenchmarkSuite::Cec2022: {
        const uint32_t dim = spec.dimension.value_or(BenchmarkSpec::DEFAULT_SUITE_DIMENSION);
        return std::make_unique<Cec2022Function>(spec.function_id, dim, spec.data_dir);
    }
    case BenchmarkSuite::Bbob: {
        const uint32_t dim = spec.dimension.value_or(BenchmarkSpec::DEFAULT_SUITE_DIMENSION);
        return std::make_unique<BbobFunction>(spec.function_id, dim, spec.instance);
    }
    }
    return nullptr;
}
