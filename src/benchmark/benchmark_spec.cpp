#include "benchmark/benchmark_spec.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <format>
#include <stdexcept>
#include <utility>

namespace {

constexpr int CLASSIC_MIN_ID = 1;
constexpr int CLASSIC_MAX_ID = 49;
constexpr int CEC2017_MIN_ID = 1;
constexpr int CEC2017_MAX_ID = 30;
constexpr int CEC2022_MIN_ID = 1;
constexpr int CEC2022_MAX_ID = 12;
constexpr int BBOB_MIN_ID = 1;
constexpr int BBOB_MAX_ID = 24;

std::string to_lower_ascii(std::string_view input) {
    std::string result;
    result.reserve(input.size());
    for (const char ch : input) {
        result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return result;
}

int parse_positive_int(std::string_view text, std::string_view full_spec) {
    if (text.empty()) {
        throw std::invalid_argument(std::format("Invalid benchmark specification '{}'", full_spec));
    }
    int value = 0;
    const char *begin = text.data();
    const char *end = begin + text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} or ptr != end or value <= 0) {
        throw std::invalid_argument(std::format("Invalid function ID in benchmark spec '{}'", full_spec));
    }
    return value;
}

int parse_prefixed_function_id(std::string_view token, std::string_view full_spec) {
    if (not token.empty() and (token.front() == 'f' or token.front() == 'F')) {
        token.remove_prefix(1);
    }
    return parse_positive_int(token, full_spec);
}

BenchmarkSuite parse_suite_prefix(std::string_view prefix, std::string_view full_spec) {
    if (prefix == "classic") {
        return BenchmarkSuite::Classic;
    }
    if (prefix == "cec2017") {
        return BenchmarkSuite::Cec2017;
    }
    if (prefix == "cec2022") {
        return BenchmarkSuite::Cec2022;
    }
    if (prefix == "bbob" or prefix == "coco") {
        return BenchmarkSuite::Bbob;
    }
    throw std::invalid_argument(std::format("Unknown benchmark suite '{}' in '{}'. Expected classic, "
                                            "cec2017, cec2022, or bbob.",
                                            prefix, full_spec));
}

void validate_cec2017_spec(const BenchmarkSpec &spec) {
    if (spec.function_id < CEC2017_MIN_ID or spec.function_id > CEC2017_MAX_ID) {
        throw std::invalid_argument(std::format("CEC 2017 function ID must be in [{}, {}], got {}",
                                                CEC2017_MIN_ID, CEC2017_MAX_ID, spec.function_id));
    }
    const uint32_t dim = spec.dimension.value_or(BenchmarkSpec::DEFAULT_SUITE_DIMENSION);
    if (not is_valid_cec2017_dimension(spec.function_id, dim)) {
        throw std::invalid_argument(
            std::format("CEC 2017 F{} does not support dimension {}. Standard dimensions are 10, 30, 50, "
                        "100 (D=2 for F1-F10, F21-F28; D=20 for F1-F10, F20-F28).",
                        spec.function_id, dim));
    }
}

void validate_cec2022_spec(const BenchmarkSpec &spec) {
    if (spec.function_id < CEC2022_MIN_ID or spec.function_id > CEC2022_MAX_ID) {
        throw std::invalid_argument(std::format("CEC 2022 function ID must be in [{}, {}], got {}",
                                                CEC2022_MIN_ID, CEC2022_MAX_ID, spec.function_id));
    }
    const uint32_t dim = spec.dimension.value_or(BenchmarkSpec::DEFAULT_SUITE_DIMENSION);
    if (not is_valid_cec2022_dimension(spec.function_id, dim)) {
        throw std::invalid_argument(
            std::format("CEC 2022 F{} does not support dimension {}. Supported dimensions are 10, 20 "
                        "(and D=2 for non-hybrid F1-F5, F9-F12).",
                        spec.function_id, dim));
    }
}

void validate_bbob_spec(const BenchmarkSpec &spec) {
    if (spec.function_id < BBOB_MIN_ID or spec.function_id > BBOB_MAX_ID) {
        throw std::invalid_argument(std::format("BBOB function ID must be in [{}, {}], got {}", BBOB_MIN_ID,
                                                BBOB_MAX_ID, spec.function_id));
    }
    const uint32_t dim = spec.dimension.value_or(BenchmarkSpec::DEFAULT_SUITE_DIMENSION);
    if (dim < 2) {
        throw std::invalid_argument(std::format("BBOB requires dimension >= 2, got {}", dim));
    }
    if (spec.instance == 0) {
        throw std::invalid_argument("BBOB instance must be >= 1");
    }
}

void validate_parsed_spec(BenchmarkSpec &parsed) {
    if (parsed.suite == BenchmarkSuite::Classic) {
        if (parsed.function_id < CLASSIC_MIN_ID or parsed.function_id > CLASSIC_MAX_ID) {
            throw std::invalid_argument(std::format("Classic function ID must be in [{}, {}], got {}",
                                                    CLASSIC_MIN_ID, CLASSIC_MAX_ID, parsed.function_id));
        }
        return;
    }
    if (not parsed.dimension.has_value()) {
        parsed.dimension = BenchmarkSpec::DEFAULT_SUITE_DIMENSION;
    }
    if (parsed.suite == BenchmarkSuite::Cec2017) {
        validate_cec2017_spec(parsed);
    } else if (parsed.suite == BenchmarkSuite::Cec2022) {
        validate_cec2022_spec(parsed);
    } else {
        validate_bbob_spec(parsed);
    }
}

} // namespace

bool is_valid_cec2017_dimension(int function_id, uint32_t dimension) noexcept {
    if (function_id < CEC2017_MIN_ID or function_id > CEC2017_MAX_ID) {
        return false;
    }
    if (dimension == 10 or dimension == 30 or dimension == 50 or dimension == 100) {
        return true;
    }
    if (dimension == 2) {
        return (function_id >= 1 and function_id <= 10) or (function_id >= 21 and function_id <= 28);
    }
    if (dimension == 20) {
        return (function_id >= 1 and function_id <= 10) or (function_id >= 20 and function_id <= 28);
    }
    return false;
}

bool is_valid_cec2022_dimension(int function_id, uint32_t dimension) noexcept {
    if (function_id < CEC2022_MIN_ID or function_id > CEC2022_MAX_ID) {
        return false;
    }
    if (dimension == 10 or dimension == 20) {
        return true;
    }
    if (dimension == 2) {
        return function_id < 6 or function_id > 8;
    }
    return false;
}

std::string_view suite_name(BenchmarkSuite suite) noexcept {
    switch (suite) {
    case BenchmarkSuite::Classic:
        return "classic";
    case BenchmarkSuite::Cec2017:
        return "cec2017";
    case BenchmarkSuite::Cec2022:
        return "cec2022";
    case BenchmarkSuite::Bbob:
        return "bbob";
    }
    return "unknown";
}

BenchmarkSpec parse_benchmark_spec(std::string_view spec, std::optional<uint32_t> dimension,
                                   uint32_t instance, std::string data_dir) {
    if (spec.empty()) {
        throw std::invalid_argument("Benchmark specification cannot be empty");
    }

    BenchmarkSpec parsed;
    parsed.dimension = dimension;
    parsed.instance = instance;
    parsed.data_dir = std::move(data_dir);

    const std::string lower = to_lower_ascii(spec);
    const std::size_t colon = lower.find(':');
    if (colon == std::string::npos) {
        parsed.suite = BenchmarkSuite::Classic;
        parsed.function_id = parse_positive_int(lower, spec);
    } else {
        const std::string_view prefix(lower.data(), colon);
        const std::string_view id_part(lower.data() + colon + 1, lower.size() - colon - 1);
        parsed.suite = parse_suite_prefix(prefix, spec);
        parsed.function_id = parsed.suite == BenchmarkSuite::Classic
                                 ? parse_positive_int(id_part, spec)
                                 : parse_prefixed_function_id(id_part, spec);
    }

    validate_parsed_spec(parsed);
    return parsed;
}

std::string format_benchmark_spec(const BenchmarkSpec &spec) {
    if (spec.suite == BenchmarkSuite::Classic) {
        return std::format("classic:{}", spec.function_id);
    }
    const uint32_t dim = spec.dimension.value_or(BenchmarkSpec::DEFAULT_SUITE_DIMENSION);
    if (spec.suite == BenchmarkSuite::Bbob) {
        return std::format("bbob:f{} (D={}, instance={})", spec.function_id, dim, spec.instance);
    }
    return std::format("{}:f{} (D={})", suite_name(spec.suite), spec.function_id, dim);
}
