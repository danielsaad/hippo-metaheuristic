#ifndef BBOB_FUNCTION_HPP
#define BBOB_FUNCTION_HPP

#include "benchmark/benchmark_functions.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace bbob {

struct BbobInstanceData {
    int function_id = 1;
    uint32_t dimension = 2;
    uint32_t instance = 1;
    double f_opt = 0.0;
    std::vector<double> x_opt;
    std::vector<double> rot1;
    std::vector<double> rot2;
    std::vector<double> linear_map;
    std::vector<double> sign_vec;

    // Weierstrass (f16)
    double weierstrass_f0 = 0.0;
    std::vector<double> weierstrass_ak;
    std::vector<double> weierstrass_bk;

    // Gallagher (f21, f22)
    std::size_t gallagher_peaks = 0;
    std::vector<double> gallagher_peak_values;
    std::vector<double> gallagher_x_local;
    std::vector<double> gallagher_arr_scales;
};

} // namespace bbob

class BbobFunction : public BenchmarkFunctionBase {
  public:
    BbobFunction(int function_id, uint32_t dimension, uint32_t instance = 1);

    double evaluate(std::span<const double> x) const override;

    std::string name() const override;

    std::string description() const override;

    std::optional<double> optimum_value() const override;

    std::optional<vd> optimum_position() const override;

    std::unique_ptr<ProblemBase> clone() const override;

  private:
    explicit BbobFunction(std::shared_ptr<const bbob::BbobInstanceData> data);

    std::shared_ptr<const bbob::BbobInstanceData> data_;
};

#endif // BBOB_FUNCTION_HPP
