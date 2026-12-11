#ifndef CEC2022_FUNCTION_HPP
#define CEC2022_FUNCTION_HPP

#include "benchmark/benchmark_functions.hpp"
#include "benchmark/cec/cec_data_loader.hpp"

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>

class Cec2022Function : public BenchmarkFunctionBase {
  public:
    Cec2022Function(int function_id, uint32_t dimension, std::string_view data_dir = {});

    double evaluate(std::span<const double> x) const override;

    std::string name() const override;

    std::string description() const override;

    std::optional<double> optimum_value() const override;

    std::optional<vd> optimum_position() const override;

    std::unique_ptr<ProblemBase> clone() const override;

  private:
    Cec2022Function(int function_id, uint32_t dimension, std::shared_ptr<const cec::CecTransformData> data);

    int function_id_;
    std::shared_ptr<const cec::CecTransformData> data_;
};

#endif // CEC2022_FUNCTION_HPP
