#ifndef BENCHMARK_SPEC_HPP
#define BENCHMARK_SPEC_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

enum class BenchmarkSuite : uint8_t {
    Classic = 0,
    Cec2017 = 1,
    Cec2022 = 2,
    Bbob = 3,
};

struct BenchmarkSpec {
    static constexpr uint32_t DEFAULT_SUITE_DIMENSION = 10;
    static constexpr uint32_t DEFAULT_INSTANCE = 1;

    BenchmarkSuite suite = BenchmarkSuite::Classic;
    int function_id = 1;
    std::optional<uint32_t> dimension = std::nullopt;
    uint32_t instance = DEFAULT_INSTANCE;
    std::string data_dir;
};

BenchmarkSpec parse_benchmark_spec(std::string_view spec, std::optional<uint32_t> dimension = std::nullopt,
                                   uint32_t instance = BenchmarkSpec::DEFAULT_INSTANCE,
                                   std::string data_dir = {});

std::string format_benchmark_spec(const BenchmarkSpec &spec);

std::string_view suite_name(BenchmarkSuite suite) noexcept;

bool is_valid_cec2017_dimension(int function_id, uint32_t dimension) noexcept;

bool is_valid_cec2022_dimension(int function_id, uint32_t dimension) noexcept;

#endif // BENCHMARK_SPEC_HPP
